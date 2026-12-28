"""从提交或工作区生成可直接安装的 CastleGuard 闯关测试包。"""
import argparse
import datetime as dt
import io
import json
import os
import shutil
import subprocess
import sys
import tempfile
import zipfile
from contextlib import contextmanager
from pathlib import Path

from apk import package
from toolchain import ENGINE, MIN_API, ROOT, WORK, note, prepare, run

GAME = Path("code/axmol/CastleGuard")
SOURCE = WORK / "project"
INPUTS = (".axproj", "CMakeLists.txt", "cmake", "Source", "Content", "proj.android/app/jni",
          "proj.android/app/res", "proj.android/app/src", "proj.android/app/AndroidManifest.xml")
ABIS = ("arm64-v8a", "armeabi-v7a")
LOADER = "proj.android/app/src/dev/axmol/lib/SharedLoader.java"


@contextmanager
def exclusive_build():
    # 两个 VS Code 任务共享增量缓存，不能交叉改写源码副本。退出进程即可释放锁。
    WORK.mkdir(parents=True, exist_ok=True)
    with (WORK / "build.lock").open("a+b") as lock:
        try:
            if os.name == "nt":
                import msvcrt
                msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                import fcntl
                fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError as error:
            raise RuntimeError("Android 构建目录正被使用，请等当前任务完成。") from error
        yield


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT)


def snapshot(commit, worktree):
    if worktree:
        files = git("ls-files", "-z", "--cached", "--others", "--exclude-standard", "--",
                    *((GAME / p).as_posix() for p in INPUTS))
        for name in files.split(b"\0"):
            if name:
                path = Path(name.decode("utf-8"))
                if (ROOT / path).is_file():
                    yield path.relative_to(GAME).as_posix(), (ROOT / path).read_bytes()
    else:
        tree = f"{commit}:{GAME.as_posix()}"
        with zipfile.ZipFile(io.BytesIO(git("archive", "--format=zip", tree, "--", *INPUTS))) as archive:
            for item in archive.infolist():
                if not item.is_dir():
                    yield item.filename, archive.read(item)


def sync_source(files, destination):
    # 仅同步构建副本。保留未改文件时间戳和 CMake 生成的 SharedLoader.java。
    destination.mkdir(parents=True, exist_ok=True)
    keep = {LOADER}
    for name, data in files:
        if name == LOADER:
            continue
        path = destination / name
        if not path.resolve().is_relative_to(destination.resolve()):
            raise RuntimeError(f"无效的工程路径 {name}")
        keep.add(name)
        if not path.is_file() or path.read_bytes() != data:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
    for path in destination.rglob("*"):
        if path.is_file() and path.relative_to(destination).as_posix() not in keep:
            path.unlink()


def native(tools, abi, jobs):
    build = WORK / abi
    options = [
        "-G", "Ninja", "-S", str(SOURCE), "-B", str(build),
        "-DCMAKE_TOOLCHAIN_FILE=" + (tools.ndk / "build/cmake/android.toolchain.cmake").as_posix(),
        "-DCMAKE_POLICY_VERSION_MINIMUM=3.5", "-DCMAKE_BUILD_TYPE=Release",
        "-DANDROID_ABI=" + abi, f"-DANDROID_PLATFORM=android-{MIN_API}", "-DANDROID_ARM_NEON=TRUE",
        "-DANDROID_STL=c++_shared", "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON",
        "-DANDROID_USE_LEGACY_TOOLCHAIN_FILE=OFF", "-DLIBTYPE=SHARED",
        "-D_AX_ANDROID_PROJECT_DIR=" + build.as_posix(),
        "-DAX_EXT_HINT=OFF", "-DAX_ENABLE_EXT_GUI=ON", "-DAX_ENABLE_EXT_IMGUI=OFF",
        "-DAX_ENABLE_CONSOLE=OFF", "-DAX_ENABLE_3D_PHYSICS=OFF", "-DAX_ENABLE_NAVMESH=OFF",
        "-DAX_ENABLE_MEDIA=OFF", "-DCG_DEBUG_TOOLS=OFF", "-DCG_ATLAS_EXPERIMENT=OFF",
        "-DCG_CAMPAIGN_FIRST_CLEAR_LOOT=OFF",
    ]
    stamp = build / "configure.json"
    settings = json.dumps([shutil.which("cmake"), shutil.which("ninja"), str(ENGINE), *options])
    if (not (build / "build.ninja").is_file() or not stamp.is_file()
            or stamp.read_text() != settings
            or not (SOURCE / LOADER).is_file()):
        note(f"配置 {abi}")
        run("cmake", *options)
        stamp.write_text(settings)
    note(f"编译 {abi}")
    run("cmake", "--build", build, "--target", "CastleGuard", "--parallel", jobs)
    return build


def build(args, tools):
    commit = git("rev-parse", "--verify", "--end-of-options", args.ref + "^{commit}").decode().strip()
    name = commit[:7] + ("-worktree" if args.worktree else "")
    output = ROOT / "build/packages" / name / f"CastleGuard-Android-{name}.apk"
    # 试玩时会从工作区切回历史提交。按打包时间编号，避免被设备判成降级。
    timestamp = dt.datetime.now(dt.timezone.utc)
    note(f"输入 {commit}" + (" 和当前未提交的游戏文件" if args.worktree else "，忽略工作区改动"))
    sync_source(snapshot(commit, args.worktree), SOURCE)
    builds = {abi: native(tools, abi, args.jobs) for abi in ABIS}
    with tempfile.TemporaryDirectory(dir=WORK) as temp:
        package(tools, SOURCE, builds, timestamp, Path(temp), output)
    note(f"打包完成 {output}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--setup", action="store_true", help="通过 sdkmanager 补齐缺少的 Android 组件后退出")
    mode.add_argument("--check", action="store_true", help="只检查构建工具，不下载或编译")
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--ref", default="HEAD", help="要打包的 Git 提交，默认 HEAD")
    source.add_argument("--worktree", action="store_true", help="包含工作区内尚未提交的游戏源码和资源")
    parser.add_argument("-j", "--jobs", type=int, default=min(os.cpu_count() or 4, 10))
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("并行数必须大于零")
    tools = prepare(args.setup)
    if not (args.check or args.setup):
        with exclusive_build():
            build(args, tools)


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, subprocess.CalledProcessError, zipfile.BadZipFile) as error:
        sys.exit(f"[AndroidBuild] 失败，{error}")
