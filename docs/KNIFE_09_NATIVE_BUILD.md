# Knife 09 — native engine build gate

Source: Amplitude SDK commit 2a832409f2b3830406873a7cb6bb36d5b4bba032.
See its [build file](https://github.com/AmplitudeAudio/sdk/blob/2a832409f2b3830406873a7cb6bb36d5b4bba032/xmake.lua), [desktop runner](https://github.com/AmplitudeAudio/sdk/blob/2a832409f2b3830406873a7cb6bb36d5b4bba032/tests/runners/desktop/xmake.lua) and [fixture](https://github.com/AmplitudeAudio/sdk/blob/2a832409f2b3830406873a7cb6bb36d5b4bba032/tests/common/EngineTestCase.h).

## Static audit

C++20, XMake >= 3.0.0, FlatBuffers compiler (flatc) discoverable at build time, Python for asset generation. Empty .gitmodules. Desktop core package requirements:

| Package | Upstream constraint |
|---|---|
| flatbuffers | ^25.2.10 |
| xsimd | ^13.2.0 |
| miniaudio | ^0.11.22 |
| eigen | ^5.0.0 |
| lz4 | ^1.9.4 |
| dylib | ^3.0.1 |
| cli11 | unconstrained (tools/tests) |
| libmysofa | 1.3.2 (tools/tests) |

Samples are disabled (no SDL2 sample GUI). The upstream unit test option enables tools and sample asset compilation, so it is not a core-only build. These transitive constraints are not immutable source locks. Record resolved package versions and licenses before a production release; no distribution clearance yet. Upstream NOTICE includes additional embedded/derived code requiring review.

## Gate

Run on Windows x64 with Git, Python, XMake and a compatible MSVC toolchain:

    python scripts/native_smoke.py

CI invokes the same script. Build the upstream static runner, then execute exactly one registered case per invocation: bank loading, event fire/cancel, sound play/stop, queued play during shutdown, and null driver fallback. Require successful exit and a nonempty passing summary for each. No mock engine, no altered upstream code. Existing source checkout must be clean at the locked SHA before starting; generated tracked files may prevent a repeated bootstrap, so use a fresh checkout if necessary.

The upstream engine fixture unregisters miniaudio and uses its null driver. Passing these tests is evidence of real native engine execution, not speaker output, measured latency, or physical-device compatibility. Upstream runner builds more tests than this gate executes. Actual Windows device output and macOS Intel 12.6.2 / ARM64 must pass separate gates.

## Status

Implementation of the gate is not itself a successful native build. Local authoring environment lacks XMake and flatc, and GitHub DNS access is unavailable. Consult the workflow result before proceeding with adapter implementation. XMake is version-pinned in CI; hosted runner tools and transitive packages are not yet fully reproducible. No GUI or adapter introduced.
