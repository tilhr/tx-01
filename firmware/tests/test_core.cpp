#include "../core/producer.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace tx01;
static unsigned checks = 0;
#define CHECK(expression) do { ++checks; if (!(expression)) { std::cerr \
    << __FILE__ << ':' << __LINE__ << ": " #expression "\n"; std::exit(EXIT_FAILURE); } } while (false)

static constexpr Config conf{"air-test", "link-test", 100, 120, 20};
static AuthenticatedContext auth(Role role, std::string_view boot = "boot-a",
                               bool recovery = false) {
    return {true, {role, role == Role::Air ? "air-test" : "link-test"},
            boot, true, true, recovery};
}
static Sample sample(Role role, Metric metric, std::uint64_t seq, std::uint64_t uptime,
                     std::optional<double> value, std::string_view boot = "boot-a") {
    return {role, role == Role::Air ? "air-test" : "link-test", boot,
            "test-0.2", seq, uptime, {}, metric, unit_for(metric),
            value ? Validity::Valid : Validity::Fault, value};
}
static Result accept(Receiver& r, Sample s, std::uint64_t at, bool recovery = false) {
    return r.ingest(s, 128, auth(s.role, s.boot, recovery), at);
}
static void boot(Receiver& r, Role role, std::uint64_t at = 0,
                 std::string_view name = "boot-a") {
    CHECK(r.begin_session(auth(role, name), at) == Result::Accepted);
}

int main() {
    {
        Receiver r(conf);
        CHECK(r.configured());
        CHECK(r.view(Metric::InletC, 0).state == State::Unknown);
        CHECK(!r.view(Metric::InletC, 0).current);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 1, 0, 22), 0) == Result::WrongSession);
        boot(r, Role::Air);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 1, 1, 22), 10) == Result::Accepted);
        auto v = r.view(Metric::InletC, 109);
        CHECK(v.state == State::Valid && v.current == 22 && v.observation_age_ms == 99);
        v = r.view(Metric::InletC, 110);
        CHECK(v.state == State::Stale && !v.current && v.last_valid == 22 && v.last_valid_age_ms == 100);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 2, 2, 23), 110) == Result::Accepted);
        CHECK(r.view(Metric::InletC, 110).current == 23);
    }
    {
        Receiver r(conf);
        auto a = auth(Role::Air);
        a.verified = false;
        CHECK(r.begin_session(a, 0) == Result::NotAuthenticated);
        a = auth(Role::Air);
        a.fresh_session = false;
        CHECK(r.begin_session(a, 0) == Result::NotAuthenticated);
        a = auth(Role::Air);
        a.identity.node = "other";
        CHECK(r.begin_session(a, 0) == Result::BadIdentity);
        boot(r, Role::Air);
        auto s = sample(Role::Air, Metric::InletC, 0, 0, 0);
        a = auth(Role::Air);
        a.verified = false;
        CHECK(r.ingest(s, 128, a, 1) == Result::NotAuthenticated);
        a = auth(Role::Air);
        a.fresh_observation = false;
        CHECK(r.ingest(s, 128, a, 1) == Result::NotFresh);
        a = auth(Role::Link);
        CHECK(r.ingest(s, 128, a, 1) == Result::BadIdentity);
        a = auth(Role::Air);
        CHECK(r.ingest(s, 513, a, 1) == Result::BadFrame);
        CHECK(r.ingest(s, 0, a, 1) == Result::BadFrame);
        s.node = "forged";
        CHECK(r.ingest(s, 128, a, 1) == Result::BadIdentity);
        CHECK(r.view(Metric::InletC, 1).state == State::Unknown);
        s.node = "air-test";
        s.firmware = "";
        CHECK(r.ingest(s, 128, a, 1) == Result::BadFrame);
        s.firmware = "test-0.2";
        s.unit = "F";
        CHECK(r.ingest(s, 128, a, 1) == Result::BadFrame);
        s.unit = "C";
        s.boot = "wrong";
        CHECK(r.ingest(s, 128, a, 1) == Result::WrongSession);
        s.boot = "boot-a";
        CHECK(r.ingest(s, 128, a, 1) == Result::Accepted); // legitimate zero
        CHECK(r.view(Metric::InletC, 1).current == 0);
        s.metric = Metric::OutletC;           // same sequence cannot refresh other metric
        CHECK(r.ingest(s, 128, a, 50) == Result::Replay);
        CHECK(r.view(Metric::OutletC, 50).state == State::Unknown);
        CHECK(r.view(Metric::InletC, 101).state == State::Stale);
    }
    {
        Receiver r(conf);
        boot(r, Role::Air);
        CHECK(accept(r, sample(Role::Air, Metric::InletRH, 1, 1, -1), 1) == Result::BadFrame);
        CHECK(accept(r, sample(Role::Air, Metric::InletRH, 1, 1, 101), 1) == Result::BadFrame);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 1, 1, 126), 1) == Result::BadFrame);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 1, 1, std::numeric_limits<double>::quiet_NaN()), 1) == Result::BadFrame);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 1, 1, std::numeric_limits<double>::infinity()), 1) == Result::BadFrame);
        auto s = sample(Role::Air, Metric::InletC, 1, 1, 22);
        s.validity = Validity::Fault;
        CHECK(accept(r, s, 1) == Result::BadFrame);
        s.validity = Validity::Valid; s.value.reset();
        CHECK(accept(r, s, 1) == Result::BadFrame);
        CHECK(accept(r, sample(Role::Air, Metric::Reachable, 1, 1, 1), 1) == Result::WrongRole);
        CHECK(accept(r, sample(Role::Air, Metric::DeltaC, 1, 1, 3), 1) == Result::WrongRole);
        CHECK(accept(r, sample(Role::Air, Metric::InletRH, 1, 5, 100), 1) == Result::Accepted);
        CHECK(accept(r, sample(Role::Air, Metric::InletRH, 2, 4, 50), 2) == Result::UptimeRegression);
        CHECK(r.view(Metric::InletRH, 2).current == 100);
        CHECK(r.view(Metric::InletC, 2).state == State::Unknown);
    }
    {
        Receiver r(conf);
        boot(r, Role::Air);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 1, 1, 22), 1) == Result::Accepted);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 2, 2, {}), 2) == Result::Accepted);
        auto v = r.view(Metric::InletC, 3);
        CHECK(v.state == State::Fault && !v.current && v.last_valid == 22);
        CHECK(r.view(Metric::InletC, 103).state == State::Fault);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 3, 3, 24), 104) == Result::RecoveryRequired);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 3, 3, 24), 104, true) == Result::Accepted);
        CHECK(r.view(Metric::InletC, 104).current == 24);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 4, 4, {}), 105) == Result::Accepted);
        boot(r, Role::Air, 106, "boot-b");
        CHECK(r.view(Metric::InletC, 106).state == State::Unknown);
        CHECK(!r.view(Metric::InletC, 106).last_valid);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 0, 0, 24, "boot-b"), 107) == Result::RecoveryRequired);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 0, 0, 24, "boot-b"), 107, true) == Result::Accepted);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 5, 5, 25), 108) == Result::WrongSession);
        CHECK(r.begin_session(auth(Role::Air, "boot-b"), 109) == Result::Replay);
        CHECK(r.view(Metric::InletC, 109).current == 24);
    }
    {
        Receiver r(conf);
        boot(r, Role::Air);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 1, 5, 22), 1) == Result::Accepted);
        CHECK(r.view(Metric::DeltaC, 1).state == State::Unknown);
        CHECK(accept(r, sample(Role::Air, Metric::OutletC, 2, 5, 29), 2) == Result::Accepted);
        CHECK(r.view(Metric::DeltaC, 2).current == 7);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 3, 6, 23), 3) == Result::Accepted);
        CHECK(r.view(Metric::DeltaC, 3).state == State::Unknown); // not paired
        CHECK(accept(r, sample(Role::Air, Metric::OutletC, 4, 6, 28), 24) == Result::Accepted);
        CHECK(r.view(Metric::DeltaC, 24).state == State::Unknown); // receipt gap too wide
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 5, 7, 25), 25) == Result::Accepted);
        CHECK(accept(r, sample(Role::Air, Metric::OutletC, 6, 7, 25), 45) == Result::Accepted);
        CHECK(r.view(Metric::DeltaC, 45).current == 0); // boundary inclusive
        CHECK(r.view(Metric::DeltaC, 125).state == State::Stale);
        CHECK(accept(r, sample(Role::Air, Metric::OutletC, 7, 8, {}), 126) == Result::Accepted);
        CHECK(r.view(Metric::DeltaC, 126).state == State::Fault);
    }
    {
        Receiver r(conf);
        boot(r, Role::Link);
        CHECK(accept(r, sample(Role::Link, Metric::RoundTripMs, 1, 1, 0), 1) == Result::DependencyUnavailable);
        CHECK(accept(r, sample(Role::Link, Metric::Reachable, 1, 1, .5), 1) == Result::BadFrame);
        CHECK(accept(r, sample(Role::Link, Metric::Reachable, 1, 1, 0), 1) == Result::Accepted);
        CHECK(r.view(Metric::Reachable, 1).state == State::Valid);
        CHECK(r.view(Metric::Reachable, 1).current == 0); // valid unreachable, not healthy
        CHECK(accept(r, sample(Role::Link, Metric::RoundTripMs, 2, 1, 12), 2) == Result::DependencyUnavailable);
        CHECK(accept(r, sample(Role::Link, Metric::Reachable, 2, 2, 1), 2) == Result::Accepted);
        CHECK(accept(r, sample(Role::Link, Metric::RoundTripMs, 3, 3, 12), 3) == Result::DependencyUnavailable);
        CHECK(accept(r, sample(Role::Link, Metric::RoundTripMs, 3, 2, 12), 3) == Result::Accepted);
        CHECK(r.view(Metric::RoundTripMs, 3).current == 12);
        CHECK(accept(r, sample(Role::Link, Metric::Reachable, 4, 4, 0), 4) == Result::Accepted);
        CHECK(r.view(Metric::RoundTripMs, 4).state == State::Unknown);
        CHECK(!r.view(Metric::RoundTripMs, 4).current);
        CHECK(r.view(Metric::RoundTripMs, 4).last_valid == 12);
        CHECK(r.view(Metric::Reachable, 124).state == State::Stale);
    }
    {
        Receiver r(conf);
        boot(r, Role::Air);
        boot(r, Role::Link);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 1, 1, 25), 1) == Result::Accepted);
        CHECK(accept(r, sample(Role::Link, Metric::Reachable, 1, 1, 1), 2) == Result::Accepted);
        boot(r, Role::Link, 3, "boot-b");
        CHECK(r.view(Metric::InletC, 3).current == 25); // roles independent
        CHECK(r.view(Metric::Reachable, 3).state == State::Unknown);
        CHECK(r.view(Metric::InletC, 102).state == State::Stale);
        CHECK(r.view(Metric::InletC, 101).state == State::Fault); // local clock rollback
        CHECK(r.view(Metric::InletC, 103).reason == Reason::ClockFault);
        CHECK(accept(r, sample(Role::Air, Metric::InletC, 2, 2, 25), 103) == Result::ClockFault);
    }
    {
        Receiver bad({"same", "same", 100, 120, 20});
        CHECK(!bad.configured());
        CHECK(bad.begin_session(auth(Role::Air), 0) == Result::NotConfigured);
        CHECK(bad.view(Metric::InletC, 0).state == State::Unknown);
        Receiver bad_ttl({"a", "b", 0, 120, 20});
        CHECK(!bad_ttl.configured());
        BoundedToken<4> token;
        CHECK(!token.assign("too-long") && token.len == 0);
        CHECK(token.assign("1234") && token.view() == "1234");
    }
    {
        Receiver r(conf);
        boot(r, Role::Air);
        auto s = sample(Role::Air, Metric::InletC, 1, 0, 20);
        s.utc_ms = std::numeric_limits<std::uint64_t>::max();
        CHECK(accept(r, s, 1) == Result::Accepted);
        CHECK(r.view(Metric::InletC, 101).state == State::Stale); // UTC cannot keep sample fresh
    }

    {
        Producer p(Role::Air, "air-test", "boot-a", "test-0.2");
        Receiver r(conf);
        boot(r, Role::Air);
        auto b = p.air_cycle({true, 20, 50}, {true, 25, 55}, 10);
        CHECK(b && b->count == 4);
        for (std::size_t i = 0; i < b->count; ++i) {
            CHECK(b->samples[i].sequence == i && b->samples[i].uptime_ms == 10);
            CHECK(accept(r, b->samples[i], i+1) == Result::Accepted);
        }
        CHECK(r.view(Metric::InletRH, 4).current == 50);
        CHECK(r.view(Metric::OutletRH, 4).current == 55);
        CHECK(r.view(Metric::DeltaC, 4).current == 5);
        CHECK(!p.air_cycle({true,20,50}, {true,25,55}, 9)); // clock rollback
        CHECK(!p.link_cycle({ProbeOutcome::Reachable, 5}, 11)); // wrong role
        b = p.air_cycle({false, 22, 50}, {true, {}, 101}, 11);
        CHECK(b && b->count == 4 && b->samples[0].sequence == 4);
        for (std::size_t i = 0; i < b->count; ++i) {
            CHECK(b->samples[i].validity == Validity::Fault && !b->samples[i].value);
            CHECK(accept(r, b->samples[i], i+5) == Result::Accepted);
        }
        CHECK(r.view(Metric::DeltaC, 8).state == State::Fault);
    }
    {
        Producer p(Role::Link, "link-test", "boot-a", "test-0.2");
        Receiver r(conf);
        boot(r, Role::Link);
        auto b = p.link_cycle({ProbeOutcome::Reachable, 8}, 1);
        CHECK(b && b->count == 2);
        CHECK(accept(r, b->samples[0], 1) == Result::Accepted);
        CHECK(accept(r, b->samples[1], 2) == Result::Accepted);
        CHECK(r.view(Metric::RoundTripMs, 2).current == 8);
        b = p.link_cycle({ProbeOutcome::Unreachable, {}}, 2);
        CHECK(b && b->count == 1 && b->samples[0].value == 0);
        CHECK(accept(r, b->samples[0], 3) == Result::Accepted);
        CHECK(r.view(Metric::Reachable, 3).current == 0);
        CHECK(!r.view(Metric::RoundTripMs, 3).current);
        b = p.link_cycle({ProbeOutcome::Fault, {}}, 3);
        CHECK(b && b->samples[0].validity == Validity::Fault && !b->samples[0].value);
        CHECK(accept(r, b->samples[0], 4) == Result::Accepted);
        CHECK(r.view(Metric::Reachable, 4).state == State::Fault);
        b = p.link_cycle({ProbeOutcome::Unreachable, 6}, 4);
        CHECK(b && b->samples[0].validity == Validity::Fault); // contradictory fields
        Producer bad(Role::Link, "", "boot-a", "test-0.2");
        CHECK(!bad.link_cycle({ProbeOutcome::Reachable, 8}, 1));
    }

    std::cout << "TX-01 telemetry core: " << checks << " assertions passed\n";
}
