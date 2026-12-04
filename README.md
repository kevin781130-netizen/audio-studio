# Audio Studio

Independent game-audio middleware and authoring tool. First milestone: reproducible Amplitude SDK build and native smoke test. No audio runtime or editor is implemented yet.

## Bootstrap

Requires Git and Python 3. Run from any directory:

```sh
python scripts/bootstrap.py amplitude
```

Use `python scripts/bootstrap.py --help` for other locked dependencies. On macOS use `python3` if required. Sources are checked out under ignored `third_party/` paths at exact commits; no upstream build scripts run. Transitive dependencies and submodules require separate audit before native builds.

## Architecture

- `core/adapter/`: thin C++20 adapter, sole native runtime owner.
- `apps/studio/`: Dear ImGui + SDL3 (window/input/render only).
- `integrations/godot/`: independent GDExtension; no Godot fork.
- `integrations/vera/`: deferred Agent control surface.
- `tests/`: native smoke tests and regression gates.

These directories are planned, not implemented. See [architecture](docs/ARCHITECTURE.md) and [dependency lock](dependencies.lock.json).

Targets: Windows x64, macOS Intel 12.6.2 and Apple Silicon. Compatibility is unverified until actual builds and runtime tests pass. Web runtime and plugin hosting are out of MVP scope.

Own code: MIT. External dependencies retain their original licenses; see THIRD_PARTY_NOTICES.md.
