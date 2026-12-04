# MVP boundaries

One native audio engine per host process: Amplitude SDK. The adapter owns its lifecycle and exposes event playback, bank loading/unloading, bus controls, RTPC and status. Exact signatures and thread ownership must be confirmed against the pinned SDK before implementation. No independent DSP, mixer, bank compiler or device manager.

Studio uses Dear ImGui docking and SDL3 without initializing SDL audio. Godot uses a thin GDExtension, not an engine fork. Studio and game are separate processes; no implicit shared runtime. Vera integration is deferred until adapter tests pass.

## Acceptance gates

1. Knife 08: repository skeleton, immutable direct dependency source locks and checkout helper. No build success claim.
2. Knife 09: audit pinned SDK build inputs and transitive dependencies; build upstream with its native build system, then test startup/shutdown and event playback. Record actual compiler and platform results.
3. Knife 10–12: adapter, bank/event and mixer/RTPC tests.
4. Knife 13–15: editor, Godot bridge, Vera integration.
5. Knife 16–17: Windows x64, macOS Intel 12.6.2 and macOS arm64 build/runtime and packaging checks; final scope audit.

No moving branch references as build inputs. Direct locks are candidates, not compatibility certifications. Do not add CI matrices or dummy success tests before the first actual native build. Do not require Docker, Homebrew or full Xcode on end-user machines; build toolchain requirements are separate.
