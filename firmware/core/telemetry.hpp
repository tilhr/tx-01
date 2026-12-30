#ifndef TX01_TELEMETRY_HPP
#define TX01_TELEMETRY_HPP

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace tx01 {

// A dependency-free reference state machine. The platform adapter, not the
// wire message, supplies authenticated identity, session admission and time.
enum class Role { Air, Link };
enum class Metric {
    InletC, OutletC, InletRH, OutletRH, Reachable, RoundTripMs, DeltaC, Count
};
enum class State { Unknown, Valid, Stale, Fault };
enum class Validity { Valid, Fault };
enum class Result {
    Accepted, NotConfigured, NotAuthenticated, BadIdentity, BadFrame,
    WrongRole, WrongSession, Replay, NotFresh, UptimeRegression, RecoveryRequired,
    DependencyUnavailable, ClockFault
};
enum class Reason {
    NoObservation, Fresh, Expired, ExplicitFault, ClockFault, DependencyUnavailable
};

struct SourceIdentity {
    Role role;
    std::string_view node;
};

struct Sample {
    Role role;
    std::string_view node;
    std::string_view boot;
    std::string_view firmware;
    std::uint64_t sequence;
    std::uint64_t uptime_ms;
    std::optional<std::uint64_t> utc_ms;   // diagnostic metadata only
    Metric metric;
    std::string_view unit;
    Validity validity;
    std::optional<double> value;
};

// This must be supplied by the transport verifier, never decoded from wire.
// Admission requires a freshly authenticated, non-replayed boot/session.
// A trusted OS or TLS/MAC adapter must implement this before deployment.
struct AuthenticatedContext {
    bool verified;
    SourceIdentity identity;
    std::string_view boot;
    bool fresh_session;
    bool fresh_observation;   // bounded, authenticated collection/exchange
    bool recovery_checked;
};

struct Observation {
    State state = State::Unknown;
    Reason reason = Reason::NoObservation;
    std::optional<double> current;
    std::optional<double> last_valid;     // diagnostics; never present as current
    std::optional<std::uint64_t> last_valid_age_ms;
    std::optional<std::uint64_t> observation_age_ms;
};

struct Config {
    std::string_view air_node;
    std::string_view link_node;
    std::uint64_t air_ttl_ms = 90000;
    std::uint64_t link_ttl_ms = 90000;
    std::uint64_t air_pair_max_receipt_gap_ms = 2000;
};

inline constexpr std::size_t max_frame_bytes = 512;
inline constexpr std::size_t max_id_bytes = 48;
inline constexpr std::size_t max_firmware_bytes = 32;
inline constexpr std::uint64_t max_ttl_ms = 300000;

inline bool token_ok(std::string_view text, std::size_t bound) {
    if (text.empty() || text.size() > bound) return false;
    for (const char ch : text) {
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
              (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' ||
              ch == '.' || ch == '+')) return false;
    }
    return true;
}

inline bool role_ok(Role role) { return role == Role::Air || role == Role::Link; }
inline bool metric_ok(Metric metric) {
    switch (metric) {
        case Metric::InletC: case Metric::OutletC: case Metric::InletRH:
        case Metric::OutletRH: case Metric::Reachable: case Metric::RoundTripMs:
        case Metric::DeltaC: return true;
        default: return false;
    }
}
inline bool role_owns(Role role, Metric metric) {
    if (role == Role::Air)
        return metric == Metric::InletC || metric == Metric::OutletC ||
               metric == Metric::InletRH || metric == Metric::OutletRH;
    if (role == Role::Link)
        return metric == Metric::Reachable || metric == Metric::RoundTripMs;
    return false;
}
inline std::string_view unit_for(Metric metric) {
    switch (metric) {
        case Metric::InletC: case Metric::OutletC: case Metric::DeltaC: return "C";
        case Metric::InletRH: case Metric::OutletRH: return "%RH";
        case Metric::Reachable: return "bool";
        case Metric::RoundTripMs: return "ms";
        default: return {};
    }
}
inline bool value_ok(Metric metric, double value) {
    if (!std::isfinite(value)) return false;
    switch (metric) {
        case Metric::InletC: case Metric::OutletC:
            return value >= -40 && value <= 125;
        case Metric::InletRH: case Metric::OutletRH:
            return value >= 0 && value <= 100;
        case Metric::Reachable: return value == 0 || value == 1;
        case Metric::RoundTripMs: return value >= 0 && value <= 60000;
        default: return false;
    }
}

template<std::size_t N> struct BoundedToken {
    std::array<char, N> storage{};
    std::size_t len = 0;
    bool assign(std::string_view input) {
        if (input.size() > N) return false;
        for (std::size_t i = 0; i < input.size(); ++i) storage[i] = input[i];
        len = input.size();
        return true;
    }
    std::string_view view() const { return {storage.data(), len}; }
};

class Receiver {
    struct Session {
        BoundedToken<max_id_bytes> boot;
        bool active = false;
        std::optional<std::uint64_t> seq;
        std::uint64_t uptime = 0;
    };
    struct Record {
        bool seen = false;
        State state = State::Unknown;
        std::uint64_t received_at = 0;
        std::uint64_t source_uptime = 0;
        std::uint64_t seq = 0;
        bool has_fault = false;
        std::optional<double> value;
        std::optional<double> last_valid;
        std::uint64_t last_valid_at = 0;
    };

    std::array<Session, 2> sessions_{};
    std::array<Record, static_cast<std::size_t>(Metric::Count)> records_{};
    BoundedToken<max_id_bytes> air_node_{}, link_node_{};
    std::uint64_t air_ttl_, link_ttl_, pair_gap_;
    bool configured_;
    std::optional<std::uint64_t> last_now_;
    bool clock_fault_ = false;

    static std::size_t idx(Role role) { return role == Role::Air ? 0 : 1; }
    static std::size_t idx(Metric metric) { return static_cast<std::size_t>(metric); }
    static Role owner(Metric metric) {
        return metric == Metric::Reachable || metric == Metric::RoundTripMs
            ? Role::Link : Role::Air;
    }

    bool observe_clock(std::uint64_t now) {
        if (clock_fault_) return false;
        if (last_now_ && now < *last_now_) {
            clock_fault_ = true;  // no revival of expired health on clock rollback
            return false;
        }
        last_now_ = now;
        return true;
    }
    bool matches(SourceIdentity id) const {
        return role_ok(id.role) && id.node == (id.role == Role::Air
                ? air_node_.view() : link_node_.view());
    }
    std::uint64_t ttl(Metric metric) const {
        return owner(metric) == Role::Air ? air_ttl_ : link_ttl_;
    }
    Observation raw_view(Metric metric, std::uint64_t now) const {
        const auto& r = records_[idx(metric)];
        if (!r.seen) return {};
        Observation result;
        result.last_valid = r.last_valid;
        if (r.last_valid) result.last_valid_age_ms = now - r.last_valid_at;
        result.observation_age_ms = now - r.received_at;
        if (r.state == State::Fault) {
            result.state = State::Fault;
            result.reason = Reason::ExplicitFault;
        } else if (*result.observation_age_ms >= ttl(metric)) {
            result.state = State::Stale;
            result.reason = Reason::Expired;
        } else {
            result.state = State::Valid;
            result.reason = Reason::Fresh;
            result.current = r.value;
        }
        return result;
    }
    Observation delta(std::uint64_t now) const {
        auto in = raw_view(Metric::InletC, now);
        auto out = raw_view(Metric::OutletC, now);
        const auto& ri = records_[idx(Metric::InletC)];
        const auto& ro = records_[idx(Metric::OutletC)];
        // An explicit sensor fault dominates absence/expiry of its peer.
        if (in.state == State::Fault || out.state == State::Fault)
            return {State::Fault, Reason::ExplicitFault, {}, {}, {}, {}};
        if (in.state == State::Stale || out.state == State::Stale)
            return {State::Stale, Reason::Expired, {}, {}, {}, {}};
        if (in.state != State::Valid || out.state != State::Valid ||
            ri.source_uptime != ro.source_uptime)
            return {State::Unknown, Reason::DependencyUnavailable, {}, {}, {}, {}};
        const auto gap = ri.received_at > ro.received_at
                         ? ri.received_at - ro.received_at
                         : ro.received_at - ri.received_at;
        if (gap > pair_gap_) return {State::Unknown, Reason::DependencyUnavailable, {}, {}, {}, {}};
        auto age = *in.observation_age_ms > *out.observation_age_ms
                   ? *in.observation_age_ms : *out.observation_age_ms;
        return {State::Valid, Reason::Fresh, *out.current - *in.current, {}, {}, age};
    }

public:
    explicit Receiver(Config config)
        : air_ttl_(config.air_ttl_ms), link_ttl_(config.link_ttl_ms),
          pair_gap_(config.air_pair_max_receipt_gap_ms),
          configured_(token_ok(config.air_node, max_id_bytes) &&
              token_ok(config.link_node, max_id_bytes) &&
              config.air_node != config.link_node &&
              air_ttl_ > 0 && air_ttl_ <= max_ttl_ms &&
              link_ttl_ > 0 && link_ttl_ <= max_ttl_ms &&
              pair_gap_ > 0 && pair_gap_ < air_ttl_) {
        if (configured_) {
            air_node_.assign(config.air_node);
            link_node_.assign(config.link_node);
        }
    }
    bool configured() const { return configured_; }

    Result begin_session(const AuthenticatedContext& ctx, std::uint64_t receipt_ms) {
        if (!configured_) return Result::NotConfigured;
        if (!observe_clock(receipt_ms)) return Result::ClockFault;
        if (!ctx.verified || !ctx.fresh_session) return Result::NotAuthenticated;
        if (!matches(ctx.identity)) return Result::BadIdentity;
        if (!token_ok(ctx.boot, max_id_bytes)) return Result::BadFrame;
        auto& session = sessions_[idx(ctx.identity.role)];
        if (session.active && session.boot.view() == ctx.boot) return Result::Replay;
        // Prior boot IDs must not be re-admitted by the transport adapter.
        // Never admit a boot based solely on a different identifier in a sample.
        session = {};
        session.active = true;
        session.boot.assign(ctx.boot);
        for (std::size_t i = 0; i < idx(Metric::Count); ++i) {
            const auto m = static_cast<Metric>(i);
            if (owner(m) == ctx.identity.role) {
                const auto pending_recovery = records_[i].has_fault;
                records_[i] = {};
                records_[i].has_fault = pending_recovery;
            }
        }
        return Result::Accepted;
    }

    Result ingest(const Sample& s, std::size_t actual_frame_bytes,
                  const AuthenticatedContext& ctx, std::uint64_t receipt_ms) {
        if (!configured_) return Result::NotConfigured;
        if (!observe_clock(receipt_ms)) return Result::ClockFault;
        if (!ctx.verified) return Result::NotAuthenticated;
        if (!ctx.fresh_observation) return Result::NotFresh;
        if (!role_ok(s.role) || !matches(ctx.identity) || ctx.identity.role != s.role ||
            ctx.identity.node != s.node) return Result::BadIdentity;
        if (actual_frame_bytes == 0 || actual_frame_bytes > max_frame_bytes ||
            !token_ok(s.node, max_id_bytes) || !token_ok(s.boot, max_id_bytes) ||
            !token_ok(s.firmware, max_firmware_bytes) || !metric_ok(s.metric) ||
            s.unit != unit_for(s.metric)) return Result::BadFrame;
        if (!role_owns(s.role, s.metric)) return Result::WrongRole;
        if ((s.validity == Validity::Valid && (!s.value || !value_ok(s.metric, *s.value))) ||
            (s.validity == Validity::Fault && s.value) ||
            (s.validity != Validity::Valid && s.validity != Validity::Fault))
            return Result::BadFrame;
        auto& session = sessions_[idx(s.role)];
        if (!session.active || ctx.boot != session.boot.view() ||
            s.boot != session.boot.view()) return Result::WrongSession;
        if (session.seq && s.sequence <= *session.seq) return Result::Replay;
        if (session.seq && s.uptime_ms < session.uptime) return Result::UptimeRegression;
        auto& r = records_[idx(s.metric)];
        if (s.validity == Validity::Valid && r.has_fault && !ctx.recovery_checked)
            return Result::RecoveryRequired;
        if (s.validity == Validity::Valid && s.metric == Metric::RoundTripMs) {
            const auto reach = raw_view(Metric::Reachable, receipt_ms);
            if (reach.state != State::Valid || reach.current != std::optional<double>{1} ||
                s.uptime_ms != records_[idx(Metric::Reachable)].source_uptime)
                return Result::DependencyUnavailable;
        }
        session.seq = s.sequence;
        session.uptime = s.uptime_ms;
        r.seen = true;
        r.received_at = receipt_ms;
        r.source_uptime = s.uptime_ms;
        r.seq = s.sequence;
        r.state = s.validity == Validity::Valid ? State::Valid : State::Fault;
        r.value = s.value;
        r.has_fault = s.validity == Validity::Fault;
        if (s.validity == Validity::Valid) {
            r.last_valid = s.value;
            r.last_valid_at = receipt_ms;
        }
        return Result::Accepted;
    }

    Observation view(Metric metric, std::uint64_t receipt_ms) {
        if (!configured_ || !metric_ok(metric)) return {};
        if (!observe_clock(receipt_ms))
            return {State::Fault, Reason::ClockFault, {}, {}, {}, {}};
        if (metric == Metric::DeltaC) return delta(receipt_ms);
        auto result = raw_view(metric, receipt_ms);
        if (metric == Metric::RoundTripMs && result.state == State::Valid) {
            auto reach = raw_view(Metric::Reachable, receipt_ms);
            const auto& rr = records_[idx(Metric::RoundTripMs)];
            const auto& status = records_[idx(Metric::Reachable)];
            if (reach.state != State::Valid || reach.current != std::optional<double>{1} ||
                rr.seq <= status.seq) {
                result.current.reset();
                result.state = State::Unknown;
                result.reason = Reason::DependencyUnavailable;
            }
        }
        return result;
    }
};
} // namespace tx01
#endif
