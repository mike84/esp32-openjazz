"""Stage the pinned OpenJazz source without writing to its Git checkout."""
# SPDX-License-Identifier: GPL-2.0-only
from pathlib import Path
import argparse
import shutil
import subprocess

PIN = "a1626f4edd4a7af72c54103021790c56d8ecfced"
URL = "https://github.com/AlisterT/openjazz.git"
deps = Path(__file__).resolve().parent / ".deps"
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--source", type=Path, help="use an existing clean OpenJazz checkout")
args = parser.parse_args()
oj = args.source.resolve() if args.source else deps / "openjazz"
out = deps / "engine"
deps.mkdir(exist_ok=True)
if not args.source and not oj.exists():
    subprocess.run(["git", "init", "-q", oj], check=True)
    subprocess.run(["git", "-C", oj, "remote", "add", "origin", URL], check=True)
if not args.source and subprocess.run(["git", "-C", oj, "rev-parse", "-q", "--verify", "HEAD"],
                                      stdout=subprocess.DEVNULL).returncode:
    subprocess.run(["git", "-C", oj, "fetch", "--depth=1", "origin", PIN], check=True)
    subprocess.run(["git", "-C", oj, "checkout", "--detach", PIN], check=True)
if subprocess.check_output(["git", "-C", oj, "rev-parse", "HEAD"], text=True).strip() != PIN:
    raise SystemExit("Expected OpenJazz " + PIN)
if subprocess.check_output(["git", "-C", oj, "status", "--porcelain", "--", "src", "ext"]):
    raise SystemExit("Use a clean upstream source tree")

for d in ['src','ext/xmp','ext/stb','ext/miniz']:
    shutil.copytree(oj/d,out/d,dirs_exist_ok=True,ignore=shutil.ignore_patterns('*.cpp'))
src=out/'src'
for f in (oj/'src').rglob('*.cpp'):
    rel=f.relative_to(oj/'src')
    if rel.parts[0] in ('jj2','platforms') or rel.as_posix() in [
        'io/controls.cpp','io/sound.cpp','io/network.cpp','io/log.cpp',
        'menu/mainmenu.cpp','menu/gamemenu.cpp','menu/debugmenu.cpp','menu/setupmenu.cpp',
        'game/clientgame.cpp','game/servergame.cpp','debug.cpp']:
        continue
    s=f.read_text(encoding='utf8')
    if f.name=='main.cpp':
        # Retain the upstream global definitions and font/lookup table setup.
        s=s[:s.index('#if !OJ_SDL3')].replace('#include <argparse.h>','')
        original=f.read_text(encoding='utf8')
        s+='\nvoid loadAssets() {\n constexpr float PI = 3.14159265f; File* file; unsigned char* pixels;\n'
        s+=original[original.index('pixels = file->loadRLE(46272)'):original.index('net = new Network();')]
        s=s.replace('pixels = file->loadRLE(46272)', 'file = new File("PANEL.000", PATH_TYPE_GAME);\n pixels = file->loadRLE(46272)')
        s+='\n}\n'
    if f.name=='video.cpp':
        s=s[:s.index('static void showCursor')] + s[s.index('Video::Video'):].lstrip()
        s=s[:s.index('void Video::findResolutions')] + s[s.index('void Video::setPalette'):]
        s=s[:s.index('void Video::setTitle')] + s[s.index('void Video::flip'):]
    if f.name=='file.cpp':
        # VFS doesn't support a process working directory or access() on directories.
        s=s[:s.index('// Check for CWD')] + s[s.index('// Append a directory separator'):]
        s=s[:s.index('// all paths need to be readable')] + s[s.index('if(newPathType == PATH_TYPE_INVALID)'):]
    if f.name=='level.cpp':
        # Start pauses. Reset restarts the standalone firmware.
        s=s[:s.index('int Level::select')] + s[s.index('int Level::loop'):]
        s=s.replace('int ret, x, y;', 'int ret;')
        s=s[:s.index('if (controls.release(C_ESCAPE))')] + '''
    if (controls.release(C_PAUSE)) message = !message;
    menu = false;
    '''+s[s.index('if (!multiplayer) paused = message || menu;'):]
    target=src/rel
    if not target.exists() or target.read_text(encoding='utf8')!=s:
        target.write_text(s,encoding='utf8')
print("Prepared OpenJazz", PIN)
