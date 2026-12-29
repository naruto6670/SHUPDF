"""Apply the complete P1 through ShuPDF 1.0.5-preview8 patch to the matching upstream tree."""
from pathlib import Path
import sys, subprocess, shutil
here=Path(__file__).resolve().parent
root=Path(sys.argv[1]).resolve()
patch=here/'changes.patch'
headers = ['src/ShuDxgi.h', 'src/ShuWheel.h', 'src/shared/ShuPreview.h', 'src/ShuOverlay.h', 'src/ShuTrace.h']
assets = {name:here/Path(name).name for name in headers}
for name in ['ShuTree.ico', 'ShuTree.bgra']:
    assets['src/'+name] = here/'brand'/name
for path,origin in assets.items():
    target = root / path
    if target.exists() and target.read_bytes() != origin.read_bytes():
        raise SystemExit(f'Local {target.name} has changes. No files modified.')
def apply(*args):
    return subprocess.run(['git','apply',*args,str(patch)],cwd=root,capture_output=True)
if apply('--reverse','--check').returncode:
    checked=apply('--check')
    if checked.returncode:
        raise SystemExit(checked.stderr.decode()+'Use a clean checkout of the pinned upstream commit.')
    apply().check_returncode()
for path,origin in assets.items():
    shutil.copyfile(origin, root/path)
