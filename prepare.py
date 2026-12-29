"""Fetch the pinned SumatraPDF tree and restore the ShuPDF build inputs."""
import gzip
from pathlib import Path
import subprocess
import sys

base = "938a3f406d4a78fe511a22a01c44710d3bc2795f"
root = Path(__file__).resolve().parent
source = root / "source"


def git(*args):
    return subprocess.check_output(["git", "-C", str(source), *args], text=True).strip()


if not source.exists():
    source.mkdir()
    git("init")
    git("remote", "add", "origin", "https://github.com/sumatrapdfreader/sumatrapdf.git")
if not (source / ".git").exists():
    raise SystemExit("Expected a Git checkout in source/")
if not git("rev-list", "-1", "--all") and not git("status", "--porcelain"):
    git("fetch", "--depth=1", "origin", base)
    git("checkout", "--detach", base)
if git("rev-parse", "HEAD") != base:
    raise SystemExit("Expected SumatraPDF at " + base)

catalog = source / ".work" / "translations.txt"
data = gzip.decompress((root / "translations.txt.gz").read_bytes())
if catalog.exists() and catalog.read_bytes() != data:
    raise SystemExit("Existing translation catalog differs. Use a clean checkout.")
subprocess.run([sys.executable, str(root / "apply.py"), str(source)], check=True)
catalog.parent.mkdir(exist_ok=True)
catalog.write_bytes(data)
subprocess.run([sys.executable, str(root / "pack-cn.py")], check=True)
print("ShuPDF 1.0.5-preview8 source ready")
