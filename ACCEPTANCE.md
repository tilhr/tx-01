# Commissioning acceptance

All gates remain open until qualified on the actual TX-01 hardware. Record revision, date, method, observations, artifacts and limitations for each gate.

| Gate | Acceptance evidence |
|---|---|
| G01 Procurement | Exact device SKU and accessories; delivered cost reconciled. |
| G02 Mechanical | Calibrated rail/port measurements; gauge fit; tray support, independent UPS base, ventilation and stable assembly. |
| G03 Compute | SMART/NVMe and memory checks, 24-hour representative workload, temperature and throttling results. |
| G04 Electrical | Measured watts and VA, supervised power loss and graceful shutdown, mains return, target ≥10 min UPS runtime under actual load. |
| G05 Access | Authenticated access, maintenance and independently verified recovery paths; no exposed management ports. |
| G06 Instrumentation | Calibrated readings, fault injection for sensor/host/network loss, stale-data tests, reboot and independent power behavior. |
| G07 Service restore | Disposable restore of representative service and a verified user operation; document missing state and time-to-service. |
| G08 Release | Operator-reviewed rollback, scope checks, public-safe evidence, no duplicate service effects. |

The ≥10-minute UPS objective is a target, not a measured result. Validate the complete load and manufacturer limits. A successful ping, process start or heartbeat alone is insufficient evidence of service recovery.
