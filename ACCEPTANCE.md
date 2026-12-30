# Commissioning acceptance

All gates remain open until qualified on the actual TX-01 hardware. Mechanical v0.14 approval and digital geometry screening do not close physical gates. Record revision, date, method, observations, artifacts and limitations for each gate.

| Gate | Acceptance evidence |
|---|---|
| G01 Procurement | Exact device SKU/MTM, CPU variant, approved adapter and BIOS access; delivered cost reconciled. |
| G02 Mechanical | Calibrated rail/port measurements; repeat-fit coupons; tray support, independent UPS load path, measured connector clearance, ventilation, structural/thermal dwell and stable assembly. |
| G03 Compute | SMART/NVMe and memory checks, verified drive inventory, 24-hour representative recovery workload, temperature, resource headroom and throttling results. |
| G04 Electrical | Measured watts and VA, supervised power loss and graceful shutdown, mains return, target ≥10 min UPS runtime under actual load. |
| G05 Access | Authenticated access, verified AMT (if fitted), independently powered private management path with OS unavailable; no exposed management ports. |
| G06 Instrumentation | Calibrated readings, fault injection for sensor/host/network loss, stale-data tests, reboot and independent power behavior. |
| G07 Service restore | Verified independent backup and disposable restore with primary host unavailable; representative user operation and persisted state; document missing state and time-to-service. |
| G08 Release | Operator-reviewed rollback, scope checks, public-safe evidence, no duplicate service effects. |

The ≥10-minute UPS objective is a target, not a measured result. Validate the complete load and manufacturer limits. A successful ping, process start or heartbeat alone is insufficient evidence of service recovery.
