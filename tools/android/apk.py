"""用本机 Android SDK 制作和检查离线试玩 APK。"""
import configparser
import os
import secrets
import shutil
import tempfile
import xml.etree.ElementTree as ET
import zipfile
from pathlib import Path

from toolchain import ENGINE, MIN_API, ROOT, TARGET, note, run, setting

ANDROID = ENGINE / "core/platform/android"
NS = "http://schemas.android.com/apk/res/android"
ET.register_namespace("android", NS)
TRIPLES = {"arm64-v8a": "aarch64-linux-android", "armeabi-v7a": "arm-linux-androideabi"}


def manifest(source, timestamp, output):
    profile = configparser.ConfigParser()
    profile.read_string("[app]\n" + (source / ".axproj").read_text(encoding="utf-8"))
    package_id = profile["app"]["package_name"] + ".blind"
    app = ET.parse(source / "proj.android/app/AndroidManifest.xml")
    root = app.getroot()
    lib = ET.parse(ANDROID / "libaxmol/AndroidManifest.xml")
    prefix = "{" + NS + "}"
    root.set("package", package_id)
    root.set(prefix + "versionCode", timestamp.strftime("%Y%m%d%H"))
    root.set(prefix + "versionName", timestamp.strftime("1.0.%Y%m%d.%H%M"))
    application = root.find("application")
    for key in ("allowBackup", "debuggable", "extractNativeLibs"):
        application.set(prefix + key, "false")
    application.extend(lib.find("application"))
    for permission in root.findall("uses-permission"):
        if permission.get(prefix + "name") == "android.permission.INTERNET":
            root.remove(permission)
    root.extend(lib.findall("uses-permission"))
    app.write(output, encoding="utf-8", xml_declaration=True)
    note(f"离线测试包 {package_id}，版本 {root.get(prefix + 'versionName')}")


def java_layer(tools, source, timestamp, tmp):
    app = source / "proj.android/app"
    manifest(source, timestamp, tmp / "AndroidManifest.xml")
    android_jar = tools.platform / "android.jar"
    run(tools.sdk("aapt2"), "compile", "--dir", app / "res", "-o", "res.zip", cwd=tmp)
    run(tools.sdk("aapt2"), "link", "-I", android_jar, "--manifest", "AndroidManifest.xml",
        "-o", "base.apk", "--java", "generated", "--min-sdk-version", MIN_API,
        "--target-sdk-version", TARGET, "res.zip", cwd=tmp)

    # 与 AX_ENABLE_MEDIA=OFF 配套。仅处理临时副本，保留 OpenAL 音效，不引入视频依赖。
    src = tmp / "src"
    shutil.copytree(ANDROID / "java/src", src, ignore=shutil.ignore_patterns(
        "AxmolMediaEngine.java", "MediaCodecVideoRenderer.java"))
    shutil.copytree(app / "src", src, dirs_exist_ok=True)
    engine = src / "dev/axmol/lib/AxmolEngine.java"
    text = engine.read_text(encoding="utf-8")
    init = "AxmolMediaEngine.setContext(activity);"
    if text.count(init) != 1:
        raise RuntimeError("Axmol Android 视频初始化已变化，请检查引擎版本和离线构建适配。")
    engine.write_text(text.replace(init, ""), encoding="utf-8")
    engine.with_name("BuildConfig.java").write_text(
        "package dev.axmol.lib; public final class BuildConfig {public static final boolean DEBUG=false;}\n",
        encoding="utf-8")
    run(tools.sdk("aidl"), "-p" + str(tools.platform / "framework.aidl"), "-Isrc", "-ogenerated",
        "src/com/enhance/gameservice/IGameTuningService.aidl", cwd=tmp)
    jar = ANDROID / "java/libs/com.android.vending.expansion.zipfile.jar"
    sources = sorted(p.relative_to(tmp) for p in tmp.rglob("*.java"))
    run("javac", "-source", "8", "-target", "8", "-encoding", "UTF-8", "-bootclasspath", android_jar,
        "-classpath", os.pathsep.join(map(str, (jar, tools.build / "core-lambda-stubs.jar"))),
        "-d", "classes", *sources, cwd=tmp)
    run("jar", "cf", "compiled.jar", "-C", "classes", ".", cwd=tmp)
    (tmp / "dex").mkdir()
    run("java", "-cp", tools.build / "lib/d8.jar", "com.android.tools.r8.D8", "--release",
        "--min-api", MIN_API, "--lib", android_jar, "--output", "dex", "compiled.jar", jar, cwd=tmp)


def native_files(tools, builds, tmp):
    for abi, build in builds.items():
        target = tmp / "lib" / abi
        target.mkdir(parents=True)
        runtime = tools.llvm / "sysroot/usr/lib" / TRIPLES[abi]
        for lib in (build / "libCastleGuard.so", build / "lib/libopenal.so", runtime / "libc++_shared.so"):
            tools.strip(lib, target / lib.name)
            yield target / lib.name


def assets(content, builds):
    for path in sorted(content.rglob("*")):
        relative = path.relative_to(content)
        if not path.is_file() or any(part.startswith(".") for part in relative.parts):
            continue
        if path.name == "core-waves.json" or path.name.startswith("NotoSansSC") or path.suffix == ".gz":
            continue
        yield "assets/" + relative.as_posix(), path
    shaders = [build / "build/runtime/axslc" for build in builds.values()]
    files = sorted(p.name for p in shaders[0].iterdir() if p.is_file())
    if not files or any(sorted(p.name for p in d.iterdir() if p.is_file()) != files for d in shaders[1:]):
        raise RuntimeError("缺少着色器，或不同架构的着色器清单不一致。")
    for name in files:
        path = shaders[0] / name
        if any(path.read_bytes() != (d / name).read_bytes() for d in shaders[1:]):
            raise RuntimeError(f"各架构的着色器内容不一致 {name}")
        yield "assets/axslc/" + name, path
    yield "assets/notices/axmol.txt", ENGINE / "LICENSE"
    yield "assets/notices/openal.txt", ENGINE / "3rdparty/openal/COPYING"


def signing_dir():
    path = setting("CG_ANDROID_SIGNING_DIR", ROOT / ".castleguard/android/signing")
    if not path.exists() and not os.environ.get("CG_ANDROID_SIGNING_DIR"):
        note("首次生成本机测试签名，请妥善备份，勿提交到仓库。")
        path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=path.parent) as temp:
            staging = Path(temp) / "signing"
            staging.mkdir(mode=0o700)
            (staging / "secret").write_text(secrets.token_hex(24) + "\n", encoding="ascii")
            run("keytool", "-genkeypair", "-alias", "campaign", "-keystore", "qa.p12",
                "-storetype", "PKCS12", "-storepass:file", "secret", "-keyalg", "RSA",
                "-keysize", "2048", "-validity", "3650", "-dname", "CN=CastleGuard Blind Test", cwd=staging)
            for file in staging.iterdir():
                file.chmod(0o600)
            staging.rename(path)
    if not all((path / f).is_file() for f in ("qa.p12", "secret")):
        raise RuntimeError(f"测试签名目录 {path} 缺少 qa.p12 或 secret，请恢复原文件。")
    return path


def verify(tools, apk, files, abis):
    tools.signer("verify", "--verbose", "--print-certs", apk)
    run(tools.sdk("zipalign"), "-c", "-P", 16, 4, apk)
    run(tools.sdk("aapt"), "dump", "badging", apk)
    with zipfile.ZipFile(apk) as z:
        if z.testzip() or len(z.namelist()) != len(set(z.namelist())):
            raise RuntimeError("APK 校验失败，有重复或损坏的条目。")
        for name, path in files:
            if z.read(name) != path.read_bytes():
                raise RuntimeError(f"APK 资源与源文件不一致 {name}")
        for abi in abis:
            blob = z.read(f"lib/{abi}/libCastleGuard.so")
            if b"[DevelopmentMenu] opened" in blob or b"showDevelopmentMenu" in blob:
                raise RuntimeError(f"{abi} 仍包含开发者入口。")


def package(tools, source, builds, timestamp, tmp, output):
    keys = signing_dir()
    java_layer(tools, source, timestamp, tmp)
    files = list(assets(source / "Content", builds))
    files.extend((p.relative_to(tmp).as_posix(), p) for p in native_files(tools, builds, tmp))
    files.extend((p.name, p) for p in (tmp / "dex").glob("*.dex"))
    with zipfile.ZipFile(tmp / "base.apk", "a") as z:
        for name, path in files:
            compress = path.suffix in (".dex", ".json", ".plist") or name.startswith("assets/axslc/")
            z.write(path, name, zipfile.ZIP_DEFLATED if compress else zipfile.ZIP_STORED)
    signed = tmp / "signed.apk"
    run(tools.sdk("zipalign"), "-P", 16, 4, tmp / "base.apk", tmp / "aligned.apk")
    tools.signer("sign", "--ks", keys / "qa.p12", "--ks-key-alias", "campaign",
                 "--ks-pass", "file:" + str(keys / "secret"), "--v4-signing-enabled", "false",
                 "--out", signed, tmp / "aligned.apk")
    verify(tools, signed, files, builds)
    output.parent.mkdir(parents=True, exist_ok=True)
    signed.replace(output)
