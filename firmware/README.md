# TX-01 instrument core | v0.2.0 candidate

**Status: host-executed reference prototype, not flashable firmware.** This is a
small portable C++17 implementation of the proposed read-only instrument
contract in [TELEMETRY.md](../TELEMETRY.md). It models the shared logic for the
AIR and LINK instrument producers and the NOC receiver. It does not configure
hardware, network access, device credentials, a display, recovery power control
or calibration. No deployed endpoint, live sensor reading or measured hardware
result is included. G06 physical qualification remains open.

## What is implemented

- AIR collection: separate inlet/outlet temperature and RH, sensor integrity
  failures emitted explicitly as null-valued FAULTs. Four bounded observations
  per collection cycle share the capture uptime. Derived outlet-minus-inlet
  temperature difference is available only when both accepted samples are fresh,
  from the same boot/capture uptime and within the configured receipt-gap bound;
  this is a **raw temperature difference**, not a calibrated measurement.
- LINK collection: read-only probe outcome explicitly distinguishes a verified
  reachable response, a completed negative reachability check and an untrustworthy
  probe. A failed probe configuration/authentication is FAULT, not a negative
  result. A valid unreachable result is a real observed false, not UNKNOWN.
  Success latency attaches only to the corresponding successful status sample;
  unavailable RTT is not silently zero. No raised reset/power authority.
- NOC receiver: per-role authorized identity, admitted boot identifier, monotonic
  sequence/uptime and local receipt-based age; authentication and freshness
  supplied by a *trusted external verifier*. Fixed-size source/token/metric
  storage, bounded payload policy, no unbounded queue or dependencies.
- Session reboot invalidates that role's prior observations and restarts its
  sequence namespace; other role remains independent. Prior sensor-fault
  recovery latch survives a source reboot during the receiver's lifetime.
  Explicit faults require confirmed recovery before accepting VALID again.
- State rendering:

| State | Current value | Meaning |
|---|---|---|
| UNKNOWN | None | No accepted observation or missing/inconsistent dependency |
| VALID | Present, possibly zero/false | Fresh, accepted value; not necessarily healthy |
| STALE | None | Accepted observation aged to its deadline |
| FAULT | None | Explicit device-reported failure or latched local clock regression |

Last-valid value and age are optional diagnostic fields only; they must never
drive a green/healthy indicator. A legitimate zero temperature, zero raw delta
or false reachability is not missing. Rejected frames do not refresh deadlines.
Source UTC is retained as an input field for the eventual transport/provenance
adapter and does not determine freshness. Local monotonic regression latches a
receiver clock fault; a controlled receiver restart and a new admission sequence
are required, never clock correction followed by automatically restoring status.

## Run the portable host tests

From the repository root, with a C++17 compiler:

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror firmware/tests/test_core.cpp -o /tmp/tx01-test
/tmp/tx01-test
```

Expected: `TX-01 telemetry core: 150 assertions passed`.

Additional optional ASan/UBSan check:

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer firmware/tests/test_core.cpp -o /tmp/tx01-test-san
ASAN_OPTIONS=detect_leaks=0 /tmp/tx01-test-san
```

Executed synthetic host checks: GNU C++ 14.2.0, strict warning flags, 150
assertions passed. AddressSanitizer and UndefinedBehaviorSanitizer also passed
with leak detection disabled because LeakSanitizer could not run in the
restricted tracing environment. Assertions are local tests, not independent
external validation, board qualification or proof of authentication security.

## Wire and trust contract for the adapter

No wire codec or cryptographic protocol is implemented here. Choose a single
authenticated transport and review it before integrating devices. The public
schema maps exact metric/unit pairs:

| Source | Metric | Unit | Valid range/type |
|---|---|---|---|
| AIR | InletC, OutletC | C | Finite numeric -40 to 125 |
| AIR | InletRH, OutletRH | %RH | Finite numeric 0 through 100 |
| LINK | Reachable | bool | Exactly 0 or 1, distinct from null |
| LINK | RoundTripMs | ms | Finite numeric 0 through 60000, paired with successful check |
| NOC derived | DeltaC | C | OutletC minus InletC (never accepted from wire) |

Numeric limits are prototype data guards, **not operating limits** or accuracy
claims. Each frame carries role, node, boot, firmware, sequence, source uptime
(ms), optional UTC (ms), metric, unit, validity and optional value. Sequence is
unsigned 64-bit, scoped to a boot and strictly increasing across *all metrics*
from that node; a delayed lower-sequence frame is dropped, not reordered.
Collection can start at sequence 0. Source uptime is monotonic within a session.

The sender builds at most four observations/cycle and should serialize each
immediately, before destroying or moving its Producer. The transport must:

1. Reject oversized frames (512 bytes max) **before** parsing, then strictly
   decode fields, reject duplicates, unknown fields, wrong types, truncated
   or overflowed integers and invalid UTF-8/token bytes. Do not convert null
   into numbers. Check actual encoded frame length, not a sender's claimed size.
2. Bind authorized node identity, declared role and boot ID to per-device
   transport credentials. Verify peer authentication and authorize the read-only
   message purpose. Never forward a wire-supplied flag as
   `AuthenticatedContext.verified` or any other trusted context flag.
3. Admit new boot sessions only through a fresh, authenticated challenge or
   equivalent replay-resistant mechanism with an unpredictable boot/session
   identity; do not infer a new session from a sample alone. Reject old-session
   re-admission even after a receiver reboot. The core rejects current boot
   re-admission and mismatched/duplicate sample sequences; the external verifier
   remains responsible for prior-session replay prevention.
4. Tie each accepted observation to fresh collection or a bounded authenticated
   exchange (e.g. receiver challenge, bounded request deadline, authenticated
   response matched to the active challenge). No replay of delayed buffered
   samples as freshly collected measurements. Set `fresh_observation` only after
   this validation. Drop obsolete/out-of-order samples; use bounded retries with
   jitter and a fixed buffer or immediate drop rather than unbounded queues.
5. Supply local stable monotonic receipt time, not time from the frame. Proposed
   hardware targets: AIR 10–30 s, LINK 15–30 s; prototype default TTL 90 s for
   each, AIR paired receipt gap 2 s. These must be evaluated under measured
   network/sensor behavior rather than assumed.
6. After an explicit fault, prove the relevant channel recovered (for example
   sensor integrity and successful fresh read, or valid authenticated probe
   after fixing configuration), then set `recovery_checked` for that observation.
   This is not a device's untrusted self-attestation or a generic reset flag.
7. Never embed credentials, private service hostnames, endpoints or deployment
   details in this public source. Provision keys separately, restrict endpoint
   reachability and permissions; do not expose management services publicly.
   No control API, reset command, write-capability or unattended power operation.

## ESP32-S3 integration checklist (not implemented)

| Role | Board plan | Next porting work |
|---|---|---|
| AIR | ESP32-S3 N16R8 carrier, separate SHT31 inlet/exhaust channels | Verify exact board/pinout and 3.3 V/I2C compatibility, choose distinct sensor addresses or bus mux, verify pull-ups and cable routing; implement bounded I2C reads with CRC/integrity checking; pass optional measured values to Producer. |
| LINK | ESP32-S3 N16R8 carrier | Verify Wi-Fi/network reachability independent of host; implement a bounded read-only authenticated service check; distinguish response failure from auth/config fault; collect latency only for success; pass observation to Producer. |
| NOC | Waveshare ESP32-S3 Touch LCD 2.8 | Confirm precise LCD/touch controller, pinout, toolchain and board documentation; instantiate Receiver with provisioned AIR/LINK IDs; feed verified decoded frames and local monotonic time; render four states, ages and values independently of host. |

Map the monotonic clock to the selected ESP32-S3 SDK's wide monotonic source,
convert once to milliseconds and explicitly test reset/wrap behavior. Verify
compiler C++17 support, board-specific toolchain and flash/PSRAM configuration,
power stability and pin conflicts before building/flashing. No guessed GPIO,
I2C address, LCD controller, board definition or flash parameters are included.

The NOC card is not a substitute for the separate Pi 5 desktop NOC. All three
instruments should remain powered by the independent UPS-backed USB charger.
The network path also needs to remain available with the host off; power the
required AP/router/switch/ONT appropriately and qualify the actual load.

## Acceptance work remaining for G06

| Case to execute on actual hardware | Required evidence |
|---|---|
| P1 cold boot and repeated restart | UNKNOWN until authenticated observed data; no old boot data after restart |
| P2 sensor disconnected / corrupt CRC | Explicit FAULT, current null, last-valid visibly diagnostic; fresh verified recovery required |
| P3 sensor calibration and placement | Compare each probe to appropriate reference; measured paired temperature/RH error and raw vs calibrated delta |
| P4 LINK service unreachable | Valid false reachability distinct from auth/config fault; no claimed RTT |
| P5 network isolated or stale; duplicate/delayed/wrong-session frames | No false healthy state; transition by measured deadline; rejection logs; no replay admission |
| P6 Lenovo unavailable while UPS powers instruments and network | Both local and independently reachable observations; record actual supply and network path |
| P7 loss of mains then restore | Runtime and current observations on measured, safe, supervised UPS load; no automatic power action by instrument layer |
| P8 long run and resource limits | CPU/memory/queue bounds, watchdog, time source and UI state consistency; no silent process/network failure |

Record method, firmware source revision, board SKU, driver versions, actual
observations, timing, calibration, verification artifacts and limitations. Do not
describe these as passed based on the host test suite.
