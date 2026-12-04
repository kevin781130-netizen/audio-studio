# Audio Studio

Independent game-audio authoring tool built around the Amplitude SDK.

## Bootstrap and build the GUI
Requires Git, Python 3 and CMake. Run from any directory:

    python scripts/gui_smoke.py

The script checks out pinned Dear ImGui and SDL3 sources, builds a static SDL3 video-only library and the native desktop GUI, then runs a headless renderer smoke test. On Windows, launch build/gui/Release/audio_studio.exe after building.

## Architecture
- core/adapter/: single-owner Amplitude SDK lifecycle, bank/event and mixer/RTPC API.
- apps/studio/: Dear ImGui + SDL3 desktop authoring shell.
- integrations/godot/: planned independent GDExtension.
- integrations/vera/: planned Agent control interface.

The current GUI is a functional dockable desktop shell. Its mixer and RTPC widgets are local preview state only; native Adapter connection and project serialization are not implemented yet. SDL audio is disabled, so Amplitude remains the only intended audio engine.

Direct dependencies are immutable commits in dependencies.lock.json. Third-party code retains its upstream license. Own code: MIT; see THIRD_PARTY_NOTICES.md.
