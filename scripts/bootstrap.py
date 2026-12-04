"""Checkout one explicitly selected dependency at its verified locked commit."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]

def git(path, *args):
    return subprocess.check_output(["git", "-C", str(path), *args], text=True).strip()

def checkout(dep):
    name, url, sha = dep["name"], dep["repository"], dep["commit"]
    if not re.fullmatch(r"[a-zA-Z0-9_-]+", name) or not re.fullmatch(r"[0-9a-f]{40}", sha):
        raise ValueError("Invalid dependency lock entry")
    parent = ROOT / "third_party"
    parent.mkdir(exist_ok=True)
    target = parent / name
    if target.exists() or target.is_symlink():
        if target.is_symlink() or not (target / ".git").is_dir():
            raise RuntimeError(f"Refusing to modify unexpected path: {target}")
        if git(target, "remote", "get-url", "origin") != url or git(target, "rev-parse", "HEAD") != sha or git(target, "status", "--porcelain"):
            raise RuntimeError(f"Existing checkout differs from lock or is dirty: {target}")
        print(f"{name}: already at {sha}")
        return
    with tempfile.TemporaryDirectory(prefix=f".{name}-", dir=parent) as tmp:
        work = Path(tmp) / "source"
        subprocess.run(["git", "init", str(work)], check=True)
        git(work, "remote", "add", "origin", url)
        git(work, "fetch", "--depth=1", "origin", sha)
        git(work, "checkout", "--detach", sha)
        if git(work, "rev-parse", "HEAD") != sha:
            raise RuntimeError("Checkout does not match dependency lock")
        if target.exists() or target.is_symlink():
            raise RuntimeError(f"Destination appeared during checkout: {target}")
        work.rename(target)
    print(f"{name}: {sha}")

def main():
    lock = json.loads((ROOT / "dependencies.lock.json").read_text(encoding="utf-8"))
    if lock["schema"] != 1:
        raise ValueError("Unsupported lock schema")
    deps = {d["name"]: d for d in lock["dependencies"]}
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dependency", choices=sorted(deps))
    args = parser.parse_args()
    checkout(deps[args.dependency])

if __name__ == "__main__":
    main()
