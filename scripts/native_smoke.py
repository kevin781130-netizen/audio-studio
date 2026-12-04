"""Build the pinned upstream Windows SDK and run real upstream engine tests."""
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
SDK = ROOT / "third_party" / "amplitude"
TESTS = (
    "can_load_sound_banks",
    "engine_can_fire_and_reset_event_by_name",
    "can_play_sound_using_name",
    "queued_play_does_not_run_after_deinitialize_unloads_banks",
    "fallbacks_to_null_driver_when_empty_driver_config",
)

def run(args, cwd, timeout):
    print("+", *map(str, args), flush=True)
    subprocess.run(args, cwd=cwd, timeout=timeout, check=True)

def main():
    if sys.platform != "win32":
        raise SystemExit("Knife 09 supports Windows x64 only; macOS gates are separate.")
    xmake = shutil.which("xmake")
    if not xmake:
        raise SystemExit("XMake 3.0+ required on PATH (CI uses 3.1.3).")
    run([xmake, "--version"], ROOT, 30)
    run([sys.executable, str(ROOT / "scripts" / "bootstrap.py"), "amplitude"], ROOT, 300)
    lock = json.loads((ROOT / "dependencies.lock.json").read_text(encoding="utf-8"))
    expected = next(d["commit"] for d in lock["dependencies"] if d["name"] == "amplitude")
    actual = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=SDK, text=True).strip()
    if actual != expected:
        raise RuntimeError("SDK HEAD does not match lock")
    run([xmake, "f", "-y", "-p", "windows", "-a", "x64", "-m", "debug",
         "--unit_tests=y", "--build_samples=n", "--build_tools=y", "--build_assets=y"], SDK, 1200)
    run([xmake, "b", "-y", "amplitude_tests"], SDK, 2400)
    runner = SDK / "build" / "windows" / "x64" / "debug" / "static" / "amplitude_tests.exe"
    if not runner.is_file():
        raise RuntimeError(f"Native test executable not found: {runner}")
    for name in TESTS:
        result = subprocess.run([str(runner), "-g", "core_engine", "--test=" + name, "-v"],
                                cwd=SDK / "build", capture_output=True, text=True,
                                errors="replace", timeout=120)
        print(result.stdout, flush=True)
        print(result.stderr, file=sys.stderr, flush=True)
        result.check_returncode()
        # The pinned runner prints an explicit summary. Never accept zero matched tests.
        if not all(re.search(pattern, result.stdout, re.MULTILINE) for pattern in
                   (r"^Total:\s+1\s*$", r"^Passed:\s+1\s*$", r"^Failed:\s+0\s*$")):
            raise RuntimeError(f"Unexpected test result for {name}")
    print(f"NATIVE_ENGINE_SMOKE_PASS: {len(TESTS)}/{len(TESTS)} (null driver; not hardware audio)")

if __name__ == "__main__":
    main()
