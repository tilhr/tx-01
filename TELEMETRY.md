# Instrument interface | proposal

The independent instrument layer is intentionally read-only by default. It never grants authority to power-cycle another system merely because a health check is missing.

| Role | Observations | Unqualified |
|---|---|---|
| AIR | Inlet/outlet temperature (°C), relative humidity (%), calibrated delta | Pin assignments, sensor positions, calibration |
| LINK | Authenticated service-reachability status, round-trip time (ms) | Endpoint contract and network-loss characterization |
| NOC | Last valid observation, status, sample age | Screen and service integration |

A sample should include a node identifier, boot identifier, firmware version, sequence number, UTC timestamp if synchronized, monotonic uptime, metric, value, unit and validity. On reboot, sequence numbers are scoped to a new boot identifier. A receiver must bound payload size, authenticate sources, reject invalid values, and derive freshness from local receipt time or a verified clock, not blindly trust device time.

Suggested polling targets: AIR 10–30 seconds and LINK 15–30 seconds. Final stale thresholds require testing. A first boot without measurements is UNKNOWN; missing, invalid and stale values must not be converted to zeros. State transitions:

- UNKNOWN → VALID only after a valid authenticated observation.
- VALID → STALE after its declared deadline.
- VALID/STALE → FAULT on explicit sensor fault.
- STALE/FAULT → VALID after fresh authenticated observation and appropriate recovery checks.

Use bounded queues and backoff; keep management/control authority separate. This document is a proposed interface, not shipped firmware or an observed production result.
