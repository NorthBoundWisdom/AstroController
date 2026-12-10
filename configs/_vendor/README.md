# Vendored FreeCM command validator

This directory at the monorepo root (`configs/_vendor/`) contains the single shared copy of the FreeCM
command-manifest validator and its JSONC stripping helpers. The snapshot is from FreeCM 0.1.156,
commit `52a9a57fbe959cbe57e91b0d1473c82eff0ba2af`.
See `freecm/UPSTREAM.json` for upstream paths, original SHA-256 hashes, and local changes;
`freecm/LICENSE` preserves the upstream MIT notice.

Imports use the private `_vendor.freecm` namespace via root `configs/validate_repo_commands.py` and
`configs/check_boundaries.py`. No FreeCM checkout or installed Python package is needed, and
`devices/` and `packages/` must not keep duplicate `_vendor/freecm/` copies.

SwiftPM targets and application packaging never import FreeCM, and this monorepo does not use FreeCM
dependency locks or downloads.
