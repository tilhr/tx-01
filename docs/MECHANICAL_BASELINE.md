# TX-01 mechanical baseline v0.14

**Approved for design progression on 2026-12-30. Not approved for production fabrication or powered operation.**

Mechanical design revision numbers are separate from the public v0.1.0 design-preview release and unreleased v0.2.0 software candidate.

## Common architecture

| Feature | CAD planning value |
|:--|:--|
| Equipment height | 6U / 266.7 mm, excluding independently supported power bay |
| Rail-hole horizontal spacing | 236.525 mm (CAD datum, verify against equipment) |
| Clear rail aperture | 222.25 mm (CAD datum, verify actual assembly) |
| Common core envelope | 290 W × 316 D × 516 H mm |
| Structural tiers | 204 / 160 / 152 mm (lower / middle / upper) |
| UPS reference envelope | 172.7 W × 279.4 D × 88.9 H mm (flat orientation proposed, not yet approved or measured) |

The nominal 10-inch dimension describes the equipment interface, not the assembled exterior. The enclosure uses three stacked mechanical tiers with full-depth side members and tier-specific side covers. The cosmetic fronts and wraps share common mounting interfaces. Structural joints and cosmetic seams are distinct; the lower power grille retains one visual treatment across its full height, with a widthwise fabrication seam. No separate power hatch pieces.

| Exterior | CAD outer envelope (W × D × H, mm) |
|:--|:--|
| Exoskeleton | 338 × 352.5 × 522.5 |
| Monolith | 338 × 352.5 × 524 |
| Terminal 84 | 338 × 352.5 × 524 |
| Vector | 341 × 352.5 × 524 |

## Power bay

The reference [CyberPower CP685AVRG](https://www.cyberpowersystems.com/product/ups/avr/cp685avrg/) occupies a removable independently supported lower bay below the 6U equipment area. The built-up support and rack load paths must be verified against delivered equipment and fasteners. No rack load may transfer through the UPS case. The cover and ventilation pattern preserve the approved continuous grille; verify access to all cords, outlets and disconnects, heat rejection, connector bend radius and manufacturer mounting requirements.

The CAD spacing from modeled UPS top to the underside of the lower tie is 83.1 mm, based on a 71.1 mm planning plug/cable sweep plus 12 mm reserve. This is a modeled clearance, **not a measured clearance or assurance that any actual plug fits**. Do not shorten the clearance or obstruct ventilation to fit a print.

## Digital checks

The private v0.14 design package contains 70 unique candidate printable models in STEP/STL and generic 3MF forms, including 12 distinct tier-side covers. Earlier common-core geometry was preserved. All 34 retained common-core files matched the prior v0.13 hashes. Twenty selected boundary-representation wrap-pair checks reported zero interference. A nominal print-placement screen using a 4 mm brim reported a minimum 1.671 mm margin; geometric cutter clearance screening reported 3.425 mm minimum. These limited geometric checks do not establish actual printer fit, assembly tolerances, manufacturing quality, load capacity, stability, airflow or material creep. Geometric open-area projections of the lower grille range from 25.97% to 58.72% across the four styles; they are not airflow measurements.

The P1S has a nominal 256 × 256 × 256 mm build volume. Full-depth items exceed one nominal bed axis; they rely on diagonal or tilted print placement, not a front-to-back split. Confirm real machine and slicer limits, brim, support, layer direction and post-processing for every part. Do not use a nominal bounding box as a print approval.

## Fabrication gates

- Measure delivered compute, switch, instrument boards, UPS and plugs; reconcile rail and fastener datums.
- Qualify small clearance and repeat-fit coupons in the intended material before printing large models.
- Validate structural load path, mechanical retention, deflection, thermal dwell and stability with supervised representative loads. Printed plastic parts are candidates, not rated components.
- Measure airflow and temperature with the actual assembled hardware. Open vent area is not cooling performance. Add fans only where testing demonstrates need and qualify their failure behavior.
- Record actual part revision, measured dimensions, slicer profile, observations and uncertainty before accepting fabrication.

![Four CAD-derived exterior previews](tx01-v014-styles.jpg)

The four exterior directions are approved design alternatives, not four qualified products. The studio visualization includes static, generic hardware placeholder geometry. It does not depict real-world performance or certify measured device fit. Printable files remain private pending actual fit, electrical and structural checks. All [acceptance gates](../ACCEPTANCE.md) remain open; follow the [physical qualification procedure](PHYSICAL_QUALIFICATION.md).

The original [v0.1.0 packet](../TX-01-public-design.pdf) remains an archival reference, not a dimensioned record of v0.14.
