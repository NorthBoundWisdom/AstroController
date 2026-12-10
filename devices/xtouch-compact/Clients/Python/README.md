# Surface Control Python client

This device package does not keep its own copy of the Python SDK. The single source lives in the
in-tree shared package at `../../packages/SurfacePlugins/`:

- SDK (standard library only, contracts 1.0–1.5, no profile names or business roles built in):
  `../../packages/SurfacePlugins/clients/python/surface_control/__init__.py`
- unit tests: `../../packages/SurfacePlugins/clients/python/tests/`

When running directly against the monorepo checkout, set
`PYTHONPATH=../../packages/SurfacePlugins/clients/python` and `PYTHONDONTWRITEBYTECODE=1` (or pass
`python3 -B`) so bytecode is not written into the source tree. A delivered package contains the same
SDK as `surface-control-sdk-<version>.zip`, with every file hash recorded in `manifest.json`.

[`examples/surface_roundtrip.py`](examples/surface_roundtrip.py) is a generic consumer that imports
the SDK only from a pinned delivery zip after checking the manifest pin and file hashes. Writes are
explicit and never retried; a lost response is an unknown outcome. A production operator bridge must
continue to reject simulation input.
