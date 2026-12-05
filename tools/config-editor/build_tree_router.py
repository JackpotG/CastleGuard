"""Build the game's shared connection router for the browser; keep generated code outside Git."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import threading

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / 'code/axmol/CastleGuard/Source'
ROUTER = SOURCE / 'UI'
LOCK = threading.Lock()


def compiler_command():
    configured = os.environ.get('CG_EMXX')
    if configured:
        compiler = shutil.which(configured) or configured
    else:
        compiler_path = ROOT / 'engine/axmol/tools/external/emsdk/upstream/emscripten/em++'
        if os.name == 'nt':
            compiler_path = compiler_path.with_suffix('.py')
        compiler = str(compiler_path)

    if not Path(compiler).is_file():
        raise RuntimeError(f'Emscripten compiler not found at {compiler}. Install emsdk 3.1.73 first.')
    if compiler.lower().endswith('.py'):
        return [sys.executable, '-E', compiler]
    return [compiler]


def run_compiler(arguments):
    try:
        subprocess.run([*compiler_command(), *arguments], check=True, capture_output=True,
                       encoding='utf-8', errors='replace', timeout=120)
    except subprocess.CalledProcessError as error:
        detail = (error.stderr or error.stdout or str(error)).strip()
        raise RuntimeError(f'Emscripten router build failed: {detail}') from error


def runtime_path():
    sources = [ROUTER / name for name in ['TreeConnectionRouter.h', 'TreeConnectionRouter.cpp', 'TreeConnectionRouterWeb.cpp']]
    flags = ['-std=c++17', '-O2', '-sMODULARIZE=1', '-sEXPORT_NAME=createTreeConnectionRouter',
             '-sSINGLE_FILE=1', '-sFILESYSTEM=0', '-sALLOW_MEMORY_GROWTH=1', '-sENVIRONMENT=web,node',
             '-sEXPORTED_FUNCTIONS=_treeRoute,_malloc,_free']
    digest = hashlib.sha256((' '.join(flags)).encode() + b''.join(p.read_bytes() for p in sources)).hexdigest()[:20]
    target = ROOT / 'tmp/config-editor' / f'tree-router-v2-{digest}.js'
    with LOCK:
        if not target.exists():
            target.parent.mkdir(parents=True, exist_ok=True)
            with tempfile.TemporaryDirectory(prefix='cg-tree-router-', dir=target.parent) as directory:
                output = Path(directory) / 'runtime.js'
                run_compiler([str(sources[1]), str(sources[2]), '-I', str(SOURCE), *flags, '-o', str(output)])
                # A fresh file inherits the cache directory's permissions on Windows.
                staged = target.parent / f'{Path(directory).name}.js'
                try:
                    shutil.copyfile(output, staged)
                    os.replace(staged, target)
                finally:
                    staged.unlink(missing_ok=True)
    return target


if __name__ == '__main__':
    print(runtime_path())
