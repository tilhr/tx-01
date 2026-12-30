# Release controls

The original v0.1.0 design preview remains the immutable reference for the archived image and PDF. This candidate does not represent commissioned hardware.

- All changes go through a normal PR with the repository validation check passing. No direct pushes or force-pushes to main; no required reviewer count that would lock out a solo maintainer.
- The workflow checks the exact tracked-file allowlist, known binary hashes, repository links, BOM arithmetic and v0.1.0 tag target. Its token is read-only; no secrets or deploy jobs are needed. Secret-pattern checks are deliberately limited and do not replace GitHub secret scanning or a human public-exposure review.
- The host-side tests qualify telemetry logic only. ESP32 target compilation, flashing, physical sensor calibration, safe power loss, and independent management need separate evidence.
- Before a new release, review the exact candidate commit and check run, capture the output SHA-256 inventory, identify hardware acceptance results by gate, and preserve existing releases. Publish a prerelease if any physical gate remains open. Never tag a software-only candidate as physically qualified.
- Enable immutable future releases; separately protect published release tags from update/deletion. Keep private recovery archives, credentials, network details and actual incident logs out of this repository.

See [commissioning acceptance](../ACCEPTANCE.md), [telemetry proposal](../TELEMETRY.md), and [public allowlist](public-files.json).
