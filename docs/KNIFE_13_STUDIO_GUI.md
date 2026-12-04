# Knife 13 — Dear ImGui + SDL3 desktop GUI

Prerequisite: Knife 12 native CI passed all lifecycle, bank/event and mixer/RTPC markers on Windows x64.

## Build
Run: python scripts/gui_smoke.py

The script checks out immutable direct dependency commits from dependencies.lock.json, configures SDL3 as a static video-only dependency, compiles Dear ImGui core plus its SDL3 platform and SDL_Renderer3 backends, then runs a two-frame hidden-window smoke test using SDL's dummy video driver and software renderer. SDL audio is explicitly disabled: Amplitude remains the only intended audio runtime.

## GUI scope
- Dockable project explorer, event list/editor, mixer and inspector.
- Local-only preview controls for bus gain, mute and RTPC.
- Explicit runtime-disconnected status. Buttons do not pretend to trigger native audio.
- No project serialization, bank compilation, waveform rendering, native Adapter bridge or audio output in this knife.

## Status
The source and CI gate are committed, but GUI build/render is not accepted until AUDIO_STUDIO_GUI_SMOKE_PASS appears in the successful workflow. Windows x64 first. macOS 12.6.2 Intel and Apple Silicon require separate native builds and UI verification. SDL3 and ImGui sources are pinned; SDL optional subsystems are disabled to avoid a second audio subsystem.
