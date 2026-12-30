#ifndef TX01_PRODUCER_HPP
#define TX01_PRODUCER_HPP

#include "telemetry.hpp"
#include <limits>

namespace tx01 {

// Platform adapters obtain sensor readings and carry out bounded read-only
// probes. The core generates explicit observations, not a hardware driver.
struct SensorReading {
    bool integrity_ok;  // e.g. correct channel identity, CRC and I2C transaction
    std::optional<double> temperature_c;
    std::optional<double> relative_humidity;
};

enum class ProbeOutcome {
    Reachable,       // valid authenticated response to the intended check
    Unreachable,     // completed bounded probe with no reachability established
    Fault            // no trustworthy check, e.g. auth/configuration failure
};

struct ProbeReading {
    ProbeOutcome outcome;
    std::optional<double> round_trip_ms;
};

struct Batch {
    std::array<Sample, 4> samples{};
    std::size_t count = 0;
};

class Producer {
    Role role_;
    BoundedToken<max_id_bytes> node_{}, boot_{};
    BoundedToken<max_firmware_bytes> firmware_{};
    bool configured_;
    bool emitted_ = false;
    std::uint64_t next_seq_ = 0;
    std::uint64_t last_uptime_ = 0;

    bool can_emit(Role expected, std::uint64_t uptime, std::size_t count) const {
        return configured_ && role_ == expected &&
            (!emitted_ || uptime >= last_uptime_) &&
            next_seq_ <= std::numeric_limits<std::uint64_t>::max() - count;
    }
    void put(Batch& batch, Metric metric, std::optional<double> value,
             std::uint64_t uptime, std::optional<std::uint64_t> utc) {
        if (value && !value_ok(metric, *value)) value.reset();
        batch.samples[batch.count++] = {role_, node_.view(), boot_.view(),
            firmware_.view(), next_seq_++, uptime, utc, metric, unit_for(metric),
            value ? Validity::Valid : Validity::Fault, value};
    }
    void remember(std::uint64_t uptime) {
        last_uptime_ = uptime;
        emitted_ = true;
    }
public:
    Producer(Role role, std::string_view node, std::string_view boot,
             std::string_view firmware)
        : role_(role), configured_(role_ok(role) && token_ok(node, max_id_bytes) &&
            token_ok(boot, max_id_bytes) && token_ok(firmware, max_firmware_bytes)) {
        if (configured_) {
            node_.assign(node);
            boot_.assign(boot);
            firmware_.assign(firmware);
        }
    }
    // Returned sample string_views reference this producer's storage. Serialize
    // synchronously before destroying/moving producer; don't retain raw Batch
    // in an unbounded transport queue. Time is the local collection-cycle time.
    std::optional<Batch> air_cycle(SensorReading inlet, SensorReading outlet,
                                   std::uint64_t uptime,
                                   std::optional<std::uint64_t> utc = {}) {
        if (!can_emit(Role::Air, uptime, 4)) return {};
        Batch b;
        put(b, Metric::InletC, inlet.integrity_ok ? inlet.temperature_c : std::nullopt, uptime, utc);
        put(b, Metric::InletRH, inlet.integrity_ok ? inlet.relative_humidity : std::nullopt, uptime, utc);
        put(b, Metric::OutletC, outlet.integrity_ok ? outlet.temperature_c : std::nullopt, uptime, utc);
        put(b, Metric::OutletRH, outlet.integrity_ok ? outlet.relative_humidity : std::nullopt, uptime, utc);
        remember(uptime);
        return b;
    }
    std::optional<Batch> link_cycle(ProbeReading probe, std::uint64_t uptime,
                                    std::optional<std::uint64_t> utc = {}) {
        if (!can_emit(Role::Link, uptime, 2)) return {};
        Batch b;
        if (probe.outcome == ProbeOutcome::Reachable) {
            put(b, Metric::Reachable, 1, uptime, utc);
            put(b, Metric::RoundTripMs, probe.round_trip_ms, uptime, utc);
        } else if (probe.outcome == ProbeOutcome::Unreachable && !probe.round_trip_ms) {
            put(b, Metric::Reachable, 0, uptime, utc);
            // Not reached: no successful RTT exists. Don't synthesize zero.
        } else {
            // Contradictory, unknown, authentication/configuration or probe fault.
            put(b, Metric::Reachable, {}, uptime, utc);
        }
        remember(uptime);
        return b;
    }
};

} // namespace tx01
#endif
