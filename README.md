# TX-01

**Recovery-first edge infrastructure · Barndoor Labs**

A compact 10-inch lab rack designed to restore essential services while an unavailable primary host is recovered. Independent instruments observe environmental conditions and service reachability without depending on the host for power.

| Mechanical design | Software | Commissioning |
|:--|:--|:--|
| **v0.14** · approved design baseline | **v0.2.0** · unreleased prototype | **G01–G08 open** |

> Design approval is not production qualification. The rack is not yet fabricated, commissioned or load-rated. Neither firmware nor recovery performance is demonstrated on the target hardware.

![TX-01 v0.14 four industrial design directions](docs/tx01-v014-styles.jpg)

*CAD-derived studio visualization with unqualified hardware mockups, not photographs or live sensor readings. The [original concept](TX-01-concept.jpg) remains archived.*

## Architecture

| Subsystem | Planning baseline |
|:--|:--|
| Compute | Lenovo ThinkCentre M90q Gen 3 Tiny · i5-12500T (35 W processor base power) · 16 GB DDR5 initially / 32 GB target · 512 GB NVMe |
| Rack | Nominal 10-inch equipment interface · 6U above independent power bay · modular printed structure and interchangeable exterior panels |
| Power | [CyberPower CP685AVRG](https://www.cyberpowersystems.com/product/ups/avr/cp685avrg/) · 685 VA / 390 W rated · separate, independently supported removable base |
| Network | Five-port gigabit Ethernet switch |
| Instruments | Three ESP32-S3 nodes: NOC, AIR, LINK, separately USB-powered from UPS |
| Environmental sensing | Two SHT31 temperature / RH probes |
| Desktop companion | Existing Raspberry Pi 5 touchscreen NOC; separate from rack |
| Planning budget | **$662.92 USD** · $300 compute allowance and $114.95 UPS manufacturer MSRP; not a delivered quote |

## Four design directions

All four exterior styles share the same mechanical interface. Each has three different tier-specific side-panel designs, rather than repeating one panel across the entire enclosure.

| Direction | Design character |
|:--|:--|
| **Exoskeleton** | Exposed graphite trusses and green corner accents |
| **Monolith** | Rounded graphite enclosure and staggered horizontal vents |
| **Terminal 84** | Cream and olive instrument styling, orange brow and vertical vent arrays |
| **Vector** | Navy enclosure, swept diagonal ribs and amber lower rim |

The v0.14 baseline retains a continuous lower power-bay grille and a single full-depth side-cover piece per tier. No separate power hatch is included. The UPS sits flat below the 6U equipment rack on a separate support; the UPS enclosure carries no rack load.

See the [v0.14 mechanical design record](docs/MECHANICAL_BASELINE.md) for CAD envelopes, geometry checks and fabrication limitations. Native CAD and printable parts remain withheld pending physical qualification and release review.

## Recovery-first compute

The preferred platform is the M90q Gen 3 Tiny with the i5-12500T (6 cores / 12 threads). Target a complete refurbished unit at $300–350 including an approved power adapter. The 65 W i5-12500 is a conditional alternate only after cooling, power and UPS runtime qualification. Exact machine type, BIOS access and AMT capability remain unverified.

Prioritize Ubuntu Server, essential containerized workloads, independently verified remote recovery, encrypted backups and a disposable restore. Start with 16 GB RAM, target 32 GB after sizing, and retain a second NVMe slot where supported. Additional storage does not replace independent backups.

## Independent instruments

A host-based dashboard can disappear at precisely the moment it is needed. TX-01 separates observation from compute and proposes fail-closed reporting: missing, invalid or stale observations must never appear healthy.

| Instrument | Responsibility |
|:--|:--|
| NOC | Compact touchscreen service-health display |
| AIR | Inlet/exhaust temperature, humidity and sensor-fault reporting |
| LINK | Authenticated read-only reachability and latency |
| Host | Containerized workloads and independently qualified service telemetry |

The [telemetry contract](TELEMETRY.md) specifies observation validity and freshness. The [firmware prototype](firmware/README.md) is host-tested portable logic only; ESP32 target integration, transport authentication, rendering and commissioning remain open.

## Qualification roadmap

- [x] Recovery compute architecture and preferred hardware class selected.
- [x] Four mechanical design directions and v0.14 design baseline approved.
- [x] CAD geometry screening and commissioning criteria recorded.
- [ ] G01: Confirm exact equipment, delivered costs and management capability.
- [ ] G02: Measure hardware interfaces and print fit coupons; qualify structure, service access and ventilation.
- [ ] G03–G04: Measure workload, temperature, power and UPS runtime.
- [ ] G05–G06: Verify remote access, ESP32 firmware and fault injection.
- [ ] G07: Demonstrate a disposable restore with primary host unavailable.
- [ ] G08: Review reproducible evidence, limitations and rollback before release.

## Engineering documents

| Reference | Purpose |
|:--|:--|
| [Mechanical baseline](docs/MECHANICAL_BASELINE.md) | Approved v0.14 design and geometry boundaries |
| [BOM](BOM.csv) | Planning allowances and equipment |
| [Physical qualification](docs/PHYSICAL_QUALIFICATION.md) | Procurement, fit, power and commissioning procedure |
| [Acceptance gates](ACCEPTANCE.md) | Evidence required for G01–G08 |
| [Release controls](release/RELEASE-GATES.md) | Public artifact and claim boundaries |
| [Archived design packet](TX-01-public-design.pdf) | Immutable v0.1.0 reference |
| [Changelog](CHANGELOG.md) | Version history |

No custom mains wiring, unsupported UPS orientation, or load-bearing reliance on the UPS enclosure. Confirm manufacturer-approved mounting, ventilation, fasteners, stability and actual temperatures before unattended operation. This project is not a certification or production availability claim.

[Barndoor Labs](https://barndoorlabs.dev/about/) · Copyright © 2026 Tyler R. Public design documentation; no open-source or hardware license has been selected yet.
