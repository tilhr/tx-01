# TX-01

**A compact, instrumented edge-infrastructure rack.**

![TX-01 selected industrial design concept](TX-01-concept.jpg)

*Design visualization only. Screen values are illustrative, not measurements. The UPS must sit on its own independently supported base; the render does not establish clearances, structural capacity or manufacturer dimensions.*

**Status:** v0.1.0 published design preview · v0.2.0 unreleased software prototype · not fabricated or commissioned

TX-01 is a recovery-first edge node intended to restore and host essential Barndoor services when the primary host is unavailable. It pairs a low-power compute node with independent environmental and service-health instruments. It is a Barndoor Labs project focused on reproducible engineering: the hardware and software must be testable separately, and operational claims must follow evidence rather than appearance.

## Design at a glance

| Subsystem | Planning baseline |
|---|---|
| Compute | Lenovo ThinkCentre M90q Gen 3 Tiny, Core i5-12500T (35 W base power), 16 GB DDR5 initially / 32 GB target, 512 GB NVMe, vPro Enterprise / AMT subject to exact-unit verification |
| Rack | Nominal 10-inch, 6U modular frame; split-print fabrication |
| Power | APC BE600M1, nominal 600 VA / 330 W; external UPS |
| Network | Five-port gigabit Ethernet switch |
| Instruments | Three ESP32-S3 nodes: NOC, AIR, LINK |
| Environmental sensing | Two SHT31 temperature / RH probes |
| Desktop companion | Existing Raspberry Pi 5 touchscreen NOC, separate from rack |
| Planning budget | $631.97 USD; not a current quote or purchase |

## Recovery-first compute decision

The preferred platform is the M90q Gen 3 Tiny with a 35 W i5-12500T (6 cores / 12 threads). Target a complete refurbished unit at $300–350 including an approved power adapter; retain the $300 BOM allowance as a planning baseline. The 65 W i5-12500 variant is an alternate only if cooling, power and UPS runtime are qualified. The exact machine type, BIOS access and AMT capability remain unverified. A dedicated GPU is outside this recovery node’s scope.

Prioritize Ubuntu Server, containerized essential services, independently verified remote recovery, encrypted backups and a disposable restore before any live service cutover. Start with 16 GB RAM, target 32 GB after sizing, and preserve a second NVMe slot for additional storage where supported. Additional storage is not a substitute for an independent backup. See the [physical qualification plan](docs/PHYSICAL_QUALIFICATION.md) for procurement and acceptance details.

The original [engineering packet](TX-01-public-design.pdf) and concept image remain the archived v0.1.0 design reference; this README and the current planning documents capture subsequent decisions.

## Why independent instrumentation?

A host-based dashboard can disappear at precisely the moment it is needed. TX-01 proposes UPS-backed, separately powered microcontrollers to report temperature, humidity and service reachability independently of the main compute node. A missing or stale observation must never be presented as healthy.

- **NOC:** compact touchscreen status surface.
- **AIR:** inlet and exhaust sensing, temperature differential and sensor-fault reporting.
- **LINK:** authenticated, read-only reachability observations and latency.
- **Host:** containerized workloads and service telemetry, independently qualified.

See the [engineering packet](TX-01-public-design.pdf), [BOM](BOM.csv), [instrument contract](TELEMETRY.md), and [acceptance plan](ACCEPTANCE.md).

## Fabrication and software

The 6U layout is a design envelope, not production CAD. Exact rail, tray, board, connector and airflow measurements are required before final print geometry is released. No firmware binaries are published yet. The candidate adds host-tested, portable telemetry logic; board-specific integration, transport authentication, rendering and commissioning are not demonstrated. See [firmware prototype](firmware/README.md), [physical qualification plan](docs/PHYSICAL_QUALIFICATION.md), and [release controls](release/RELEASE-GATES.md).

## Roadmap

- [x] Hardware class and rack concept selected.
- [x] Initial parts budget and system architecture documented.
- [x] Public-safe design preview and commissioning criteria prepared.
- [ ] Confirm equipment, interface dimensions and delivered cost.
- [ ] Release original printable modules and validate fit.
- [ ] Implement and qualify three instrument firmware roles.
- [ ] Measure host power, temperature, UPS runtime and recovery behavior.
- [ ] Publish reproducible measurements with limitations and versioned evidence.

## Safety and scope

No custom mains wiring or load-bearing reliance on UPS enclosures. Use manufacturer-approved adapters and independently supported trays; validate temperature, ventilation, mechanical loads and unattended behavior before operation. This preview is not an electrical certification, structural certification, or production availability claim.

Related project: [Barndoor Labs](https://barndoorlabs.dev/about/).

Copyright © 2026 Tyler R. Public design documentation; no open-source or hardware license has been selected yet.
