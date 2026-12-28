"""CastleGuard Android 工具发现与一次性 SDK 准备。只修改当前进程环境。"""
import os
import re
import shutil
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENGINE = ROOT / "engine/axmol"
WORK = ROOT / "build/android"
NDK_REV = "28.2.13676358"
BUILD_TOOLS = "36.0.0"
CMAKE_REV = "3.31.6"
TARGET = 36
MIN_API = 23
HOST = {"darwin": "darwin-x86_64", "win32": "windows-x86_64", "linux": "linux-x86_64"}
EXE = ".exe" if os.name == "nt" else ""


def note(message):
    print(f"[AndroidBuild] {message}", flush=True)


def run(*args, cwd=ROOT):
    subprocess.run([str(a) for a in args], cwd=cwd, check=True)


def setting(name, default):
    return Path(os.environ.get(name) or default).expanduser().resolve()


def sdk_path():
    defaults = {
        "darwin": Path.home() / "Library/Android/sdk",
        "win32": setting("LOCALAPPDATA", Path.home() / "AppData/Local") / "Android/Sdk",
        "linux": Path.home() / "Android/Sdk",
    }
    return setting("ANDROID_HOME", os.environ.get("ANDROID_SDK_ROOT") or defaults[sys.platform])


def java_home():
    candidates = [os.environ.get("JAVA_HOME"),
                  "/Applications/Android Studio.app/Contents/jbr/Contents/Home",
                  setting("ProgramFiles", "C:/Program Files") / "Android/Android Studio/jbr",
                  "/opt/android-studio/jbr"]
    javac = shutil.which("javac")
    if javac:
        candidates.append(Path(javac).resolve().parents[1])
    for home in candidates:
        if home and all((Path(home) / "bin" / (t + EXE)).is_file()
                        for t in ("javac", "java", "keytool", "jar")):
            if sys.platform == "darwin" and Path(home) == Path("/usr"):
                continue  # macOS 的 /usr/bin/javac 也可能只是安装提示程序。
            version = subprocess.check_output([Path(home) / "bin" / ("javac" + EXE), "-version"],
                                              stderr=subprocess.STDOUT)
            match = re.search(rb"javac (\d+)", version)
            if match and int(match[1]) >= 17:
                return Path(home).resolve()
    raise RuntimeError("请安装 Android Studio，或将 JAVA_HOME 指向 JDK 17/21。")


def ndk_path(sdk):
    for root in (os.environ.get("ANDROID_NDK_HOME"), sdk / "ndk" / NDK_REV,
                 ROOT / "engine/android/ndk" / NDK_REV):
        if root:
            props = Path(root) / "source.properties"
            if props.is_file() and f"Pkg.Revision = {NDK_REV}" in props.read_text().splitlines():
                return props.parent.resolve()
    return None


def android_platform(sdk):
    for name in (f"android-{TARGET}", f"android-{TARGET}.1"):
        root = sdk / "platforms" / name
        if all((root / p).is_file() for p in ("android.jar", "framework.aidl")):
            return root
    return None


def missing_packages(sdk):
    missing = []
    if not android_platform(sdk):
        missing.append(f"platforms;android-{TARGET}")
    tools = sdk / "build-tools" / BUILD_TOOLS
    files = ["aapt2" + EXE, "aapt" + EXE, "aidl" + EXE, "zipalign" + EXE,
             "lib/d8.jar", "lib/apksigner.jar", "core-lambda-stubs.jar"]
    if not all((tools / p).is_file() for p in files):
        missing.append("build-tools;" + BUILD_TOOLS)
    if not ndk_path(sdk):
        missing.append("ndk;" + NDK_REV)
    if not (shutil.which("cmake") and shutil.which("ninja") and cmake_supported()):
        missing.append("cmake;" + CMAKE_REV)
    return missing


def cmake_supported():
    version = subprocess.check_output(["cmake", "--version"])
    match = re.search(rb"cmake version (\d+)\.(\d+)", version)
    return match and tuple(map(int, match.groups())) >= (3, 22)


def install(sdk, packages):
    name = "sdkmanager.bat" if os.name == "nt" else "sdkmanager"
    manager = sdk / "cmdline-tools/latest/bin" / name
    if not manager.is_file():
        manager = shutil.which(name)
    if not manager:
        raise RuntimeError("请在 Android Studio 的 SDK Manager 安装 Android SDK Command-line Tools (latest)。")
    note("安装缺少的组件 " + ", ".join(packages))
    run(manager, f"--sdk_root={sdk}", *packages)


@dataclass(frozen=True)
class Tools:
    platform: Path
    build: Path
    ndk: Path
    llvm: Path

    def sdk(self, name):
        return self.build / (name + EXE)

    def strip(self, source, target):
        run(self.llvm / "bin" / ("llvm-strip" + EXE), "--strip-unneeded", source, "-o", target)

    def signer(self, *args):
        run("java", "-jar", self.build / "lib/apksigner.jar", *args)


def prepare(setup=False):
    if sys.platform not in HOST:
        raise RuntimeError(f"当前系统缺少 NDK 主机配置 {sys.platform}")
    sdk, jdk = sdk_path(), java_home()
    external = ENGINE / "tools/external"
    shader = external / "axslcc" / ("axslcc" + EXE)
    if not (ENGINE / "core/axmol.cpp").is_file() or not shader.is_file():
        raise RuntimeError("请先按项目启动指南准备 engine/axmol v2.11.5 和 axslcc。")
    os.environ.update(AX_ROOT=str(ENGINE), JAVA_HOME=str(jdk), ANDROID_HOME=str(sdk))
    paths = [jdk / "bin", sdk / "cmake" / CMAKE_REV / "bin", external / "powershell",
             external / "axslcc", os.environ["PATH"]]
    os.environ["PATH"] = os.pathsep.join(map(str, paths))
    note(f"Android SDK {sdk}，JDK {jdk}")
    missing = missing_packages(sdk)
    if setup and missing:
        install(sdk, missing)
        missing = missing_packages(sdk)
    if missing:
        raise RuntimeError("缺少 " + ", ".join(missing) + "，请先运行 build.py --setup。")
    ndk = ndk_path(sdk)
    llvm = ndk / "toolchains/llvm/prebuilt" / HOST[sys.platform]
    if not (llvm / "bin" / ("llvm-strip" + EXE)).is_file():
        raise RuntimeError(f"NDK 与当前系统不匹配，找不到 {llvm} 下的 llvm-strip。")
    note(f"NDK {ndk}，CMake {shutil.which('cmake')}，Ninja {shutil.which('ninja')}")
    return Tools(android_platform(sdk), sdk / "build-tools" / BUILD_TOOLS, ndk, llvm)
