"""Build pinned SDL3 + Dear ImGui and run a headless renderer smoke."""
import os
from pathlib import Path
import subprocess
import sys
ROOT=Path(__file__).resolve().parents[1]
BUILD=ROOT/"build"/"gui"
def run(args, cwd=ROOT, env=None, timeout=1800):
    print("+"," ".join(map(str,args)),flush=True)
    subprocess.run(args,cwd=cwd,env=env,check=True,timeout=timeout)
def main():
    if sys.platform!="win32":
        raise SystemExit("Knife 13 currently gates Windows x64; macOS gates follow separately.")
    run([sys.executable,str(ROOT/"scripts"/"bootstrap.py"),"sdl"])
    run([sys.executable,str(ROOT/"scripts"/"bootstrap.py"),"imgui"])
    run(["cmake","-S",str(ROOT),"-B",str(BUILD),"-DSDL_SHARED=OFF","-DSDL_STATIC=ON",
         "-DSDL_TEST_LIBRARY=OFF","-DSDL_TESTS=OFF","-DSDL_EXAMPLES=OFF","-DSDL_INSTALL=OFF",
         "-DSDL_AUDIO=OFF"])
    run(["cmake","--build",str(BUILD),"--config","Release","--parallel"],timeout=2400)
    env=os.environ.copy()
    env["SDL_VIDEODRIVER"]="dummy"
    env["SDL_RENDER_DRIVER"]="software"
    exe=BUILD/"Release"/"audio_studio.exe"
    run([str(exe),"--self-test"],env=env,timeout=60)
if __name__=="__main__":
    main()
