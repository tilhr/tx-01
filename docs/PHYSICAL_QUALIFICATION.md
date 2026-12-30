# TX-01 physical qualification plan

Planning procedure for mechanical v0.14 and software v0.2.0. No hardware ordered, measured, fabricated, commissioned, or qualified by this document.

## Procurement decision

| Scenario | Planning total | Constraint |
|---|---:|---|
| Full reference BOM | $662.92 | $162.92 above original $500 ceiling |
| Full BOM with compute and adapter at $137.08 | $500.00 | Exact suitable Lenovo not yet verified |
| Full BOM, existing $28 filament and $20 cables reused | $614.92 | Verify owned inventory before counting savings |
| Staged compute, UPS, network, frame; defer instrumentation | $550.95 | Independent monitoring not installed |
| Staged plus reuse of existing filament | $522.95 | Still above original $500 target |

The staged option defers the LCD, ESP32 boards/carriers, jumpers, sensors and charger ($111.97). Retain the UPS and structural support. No purchases or delivered costs are confirmed. The updated UPS allowance uses its $114.95 manufacturer MSRP; all other allowances are retained. Extra filament, fans, RAM/storage or structural revisions may increase cost. Verify shipping, taxes, condition, genuine adapter, stock, return policy and management/network requirements; the total is not a current offer.

The [Lenovo M90q Gen 3 specification](https://psref.lenovo.com/Product/ThinkCentre/ThinkCentre_M90q_Gen_3) lists vPro Enterprise and non-vPro configurations. Obtain the exact machine type/model and verify i5-12500T, 16 GB, 512 GB NVMe, approved adapter, BIOS administration access, AMT configuration and returns. The model family or CPU alone does not establish AMT. [Intel AMT](https://www.intel.com/content/www/us/en/docs/active-management-technology/developer-guide/2021/getting-started-with-intel-active-management.html) is OS-independent on properly configured, powered/networked hardware; Wake-on-LAN alone is not equivalent.

### Compute selection record

Preferred (approved design selection, not a purchase): M90q Gen 3 Tiny, i5-12500T, 16 GB DDR5, 512 GB NVMe, genuine adapter. The T-series processor has 35 W processor base power; this is not measured system consumption. The 65 W i5-12500 is a conditional alternate only after thermal and UPS load qualification. Target 32 GB RAM when workload sizing justifies it; retain the second NVMe slot for additional storage where supported. No GPU upgrade is required for the recovery mission.

Target complete-unit price: $300–350. With all other allowances unchanged, the full plan is $662.92–712.92 and the staged plan is $550.95–600.95 ($522.95–572.95 if existing filament is verified and reused). RAM/storage upgrades are additional; no purchase or delivery is asserted. Do not sacrifice the UPS or backup validation to meet a nominal price cap. If $500 remains a hard ceiling, reconcile actual delivered costs and existing inventory; staged procurement alone no longer meets the target at these allowances. Do not remove recovery protections.

Recovery priority: Ubuntu Server, essential containerized services, independent management and verified backups before production; experimental compute later. Validate boot after power loss, private out-of-band access, isolated restore with the primary unavailable and a real representative service operation; no production identity or routing is activated before operator review.

## Mechanical interfaces

Manufacturer/planning dimensions, not delivered measurements.

| Interface | Reference | Required measurement |
|---|---|---|
| Lenovo Tiny | 179 × 182.9 × 36.5 mm including feet | Chassis, feet, plugs, ports and airflow |
| TL-SG105 | 100 × 98 × 25 mm for listed revision | Revision, adapter and cable access |
| Classic Waveshare 2.8-inch LCD | 73.06 × 50.54 mm outline; 240 × 320 pixels | Exact revision, opening, standoffs and connectors |
| 6U rack | 266.7 mm vertical equipment span | Actual aperture, assembled hole datum |
| 10-inch nominal width | 254 mm | Not verified rail spacing or hole locations |
| CyberPower CP685AVRG | 172.7 × 279.4 × 88.9 mm in proposed flat orientation | Check actual case, cord/outlets, manufacturer permitted orientation, vents, mass and service envelope |

References: [Lenovo](https://psref.lenovo.com/Product/ThinkCentre/ThinkCentre_M90q_Gen_3), [TP-Link](https://www.tp-link.com/us/business-networking/soho-switch-unmanaged/tl-sg105/), [Waveshare](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.8), [board revisions](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8).

1. Measure actual rail aperture, inside distance, hole centers/pitch, fasteners, useful depth, masses and service clearances. Record datums and uncertainties; no dimensions inferred from render.
2. Verify the full-depth single-piece side covers and longitudinal members using the actual slicer, orientations, adhesion and brim. Maintain tier modularity without a front-to-rear seam. [P1S nominal build volume](https://cdn1.bambulab.com/documentation/quick-start-59b0cefdc0fc4/P1S/English%20version-Quick%20Start%20Guide%20for%20P1S.pdf) is 256 × 256 × 256 mm; 266.7 mm exceeds a nominal print axis and 254 mm leaves just 2 mm nominal margin before slicer constraints.
3. Print non-load-bearing clearance, rail-hole, standoff and display-opening coupons first. Trial per-side allowances 0.20, 0.35 and 0.50 mm; choose from measurements for the actual material and orientation. Record at least three repeat fits, clearance, force and absence of distortion.
4. Only after fit acceptance, finalize the candidate trays and fascias; verify removable service access, strain relief, plug bend radius, antenna clearance and unobstructed airflow.
5. Use independently supported rigid base/fasteners. Supervised stability, retention and representative-load tests require defined deflection limits and inspection after thermal dwell; do not infer load rating from material or infill. UPS enclosure is never a structural rack support.

Record: part ID, model revision, datum, feature, reference mm, measured mm, uncertainty mm, coupon revision, slicer profile, fit, evidence reference, decision. Unknown dimensions remain unknown; model and slicer revisions must accompany any printable release.

## Electrical and sensing

[CyberPower CP685AVRG](https://www.cyberpowersystems.com/product/ups/avr/cp685avrg/) is the v0.14 reference, rated 685 VA / 390 W, with four battery-backed and four surge-only outlets and a HID USB management port. Its manufacturer MSRP is $114.95 (planning input, not seller quote). Confirm permitted flat mounting, adapter access, manufacturer clearances, simulated-sine-wave compatibility with actual supplies, and capacity of the battery-backed sockets before installation. Inventory every adapter and UPS-backed outlet, including AP/router/ONT if needed; use intact grounded manufacturer-approved equipment and no unapproved daisy chaining or custom mains work. Stop if wiring fault is indicated.

- Power NOC, AIR and LINK from independent UPS-backed USB power, never from host. No added lithium battery required.
- Prove independent network path survives host loss; the unmanaged switch does not provide isolation.
- [SHT3x datasheet](https://admin.sensirion.com/media/documents/213E6A3B/63A5A569/Datasheet_SHT3x_DIS.pdf#page=9) supports 0x44/0x45 via ADDR; check actual breakout, voltage, pullups, CRC and short bus guidance. Never float ADDR; use separate bus or suitable mux if identical fixed addresses. Place intake/exhaust probes by measured airflow and calibrate together against reference.
- Linux UPS [NUT usbhid-ups](https://networkupstools.org/docs/man/usbhid-ups.html) remains experimental until actual USB and shutdown behavior are verified.

## Power-loss and restore tests

| Gate | Evidence required |
|---|---|
| Baseline load | Watts and VA at idle, mixed and maximum observed load; documented reserve |
| UPS status | Observed utility, battery and low-battery indications from real hardware |
| Utility interruption | Supervised manufacturer-approved method; verify host, switch, charger and independent network power |
| Runtime | At least 10 minutes under documented representative load, with shutdown reserve; avoid deep discharge |
| Graceful shutdown | Disposable workload clean stop, persistence and OS shutdown |
| Utility return | Return before/during/after approved shutdown simulation; verified ready state, no cycling loop |
| Host absent | Independent instruments indicate outage and retain network visibility |
| Network/probe lost | UNKNOWN/STALE/FAULT where appropriate, no false healthy/zero, no automatic power cycling |
| Remote management | Separate powered private management endpoint; shutdown/wake/reboot/console with host OS unavailable |
| Restore | Preserve backup and digest, copy to disposable target, verify archive path/link inventory, extract isolated; pinned source, test credentials, no duplicate live identity; actual representative user operation and persisted data, measured recovery time |

A host that shut down while UPS output remains energized may need separate verified AMT/wake behavior after utility return. No public AMT, SSH or UPS administration ports. Verify BIOS/firmware, NVMe, memory, cooling and a 24-hour representative disposable workload; Lenovo operating ambient 5–35 °C, use equipment-specific thermal limits. Maintain encrypted independent backups and verified rollback. Production exposure, DNS, credential changes or activation of duplicate identities require separate operator-reviewed cutover.

## Mechanical baseline and release boundary

See the [v0.14 design record](MECHANICAL_BASELINE.md). Verify the printed independent base for the UPS's actual mass, stable load path and access before any powered use. Covers must not block vents, connector access or the ability to disconnect; use optional fans only after measured thermal need and verify their power and failure behavior.

All physical gates remain OPEN. Publish clearly labeled prototype logic, interface and design only. Actual CAD dimensions, print fit, target compilation, sensor calibration, runtime, remote management and isolated recovery must carry observed evidence before qualification.
