"""Windows native adapter smoke test; transient build-only overlay, no SDK source patches."""
import subprocess
import sys
from pathlib import Path
import shutil

ROOT = Path(__file__).resolve().parents[1]
SDK = ROOT / "third_party" / "amplitude"

OVERLAY = '''
-- Audio Studio build-only targets (temporary local overlay)
target("audio_studio_adapter_smoke")
    set_kind("binary")
    set_default(false)
    add_deps("Amplitude::Static", "build_sample_project")
    add_files("../../core/adapter/audio_adapter.cpp", "../../tests/native/adapter_lifecycle.cpp")
    add_includedirs("../../core/adapter")
    set_targetdir("$(builddir)/$(plat)/$(arch)/$(mode)/static")
target_end()
'''

def run(args, cwd, timeout):
    print("+", *map(str, args), flush=True)
    subprocess.run(args, cwd=cwd, check=True, timeout=timeout)

def main():
    if sys.platform != "win32":
        raise SystemExit("Windows x64 gate only")
    xmake = shutil.which("xmake")
    if not xmake:
        raise SystemExit("XMake required")
    run([sys.executable, str(ROOT / "scripts/bootstrap.py"), "amplitude"], ROOT, 300)
    build_file = SDK / "xmake.lua"
    original = build_file.read_bytes()
    try:
        build_file.write_bytes(original + b"\n" + OVERLAY.encode("utf-8"))
        run([xmake, "f", "-y", "-p", "windows", "-a", "x64", "-m", "debug",
             "--unit_tests=n", "--build_samples=n", "--build_tools=n", "--build_assets=y"], SDK, 1200)
        run([xmake, "b", "-y", "audio_studio_adapter_smoke"], SDK, 2400)
        runner = SDK / "build/windows/x64/debug/static/audio_studio_adapter_smoke.exe"
        if not runner.is_file():
            raise RuntimeError("Native adapter executable missing")
        result = subprocess.run([str(runner), str(SDK / "build/samples/assets")],
                                cwd=SDK / "build", timeout=120, capture_output=True,
                                text=True, errors="replace")
        print(result.stdout, flush=True)
        print(result.stderr, file=sys.stderr, flush=True)
        result.check_returncode()
        for marker in ("ADAPTER_LIFECYCLE_PASS (null driver)", "ADAPTER_BANK_EVENT_PASS (null driver)",
                       "ADAPTER_MIXER_RTPC_PASS (null driver)"):
            if marker not in result.stdout.splitlines():
                raise RuntimeError(f"Native adapter pass marker missing: {marker}")
    finally:
        build_file.write_bytes(original)

if __name__ == "__main__":
    main()
