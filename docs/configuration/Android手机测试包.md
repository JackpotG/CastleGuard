# Android 手机测试包

日常开发继续用 macOS 或 Windows 桌面版。想在手机上检查触控、画面比例、音效或性能时，单独生成一个可安装的 APK。这个任务不会更改 Windows F5、macOS 启动、WASM 或微信的构建配置。

## 打包

在仓库根目录执行。Windows 把下列命令中的 `python3` 换成 `python`。新电脑先做下一节的一次性准备。

| 想测试的内容 | VS Code「终端 → 运行任务」 | 命令 |
|---|---|---|
| 当前分支最新提交，不带本地改动 | CastleGuard: Android APK（最新提交） | `python3 tools/android/build.py` |
| 刚改过的游戏，含已保存且未提交的文件 | CastleGuard: Android APK（当前工作区） | `python3 tools/android/build.py --worktree` |
| 指定的本地提交，例如 `fbdf424` | 用终端执行 | `python3 tools/android/build.py --ref fbdf424` |

成功后查看终端最后一行的绝对路径。提交包放在 `build/packages/<短提交号>/`，工作区包的目录和文件名另带 `-worktree`。两者都使用游戏工程中的现成资源，修改圣弓原稿后先按原有流程导出图页。

把 APK 传到 Android 手机上点击安装，也可以用已授权的 USB 调试设备运行 `adb install -r "APK完整路径"`。首次进入闯关主城，按新手提示点第 1 关。已有远征时沿用游戏的续玩规则。手机系统首次展示的全屏操作提示可以点确认关闭。

## 每台开发机准备一次

1. 按[项目启动指南](项目启动指南.md)准备 Git、Python 3.9 以上、仓库中的 Axmol v2.11.5 和引擎工具 `axslcc`。已能构建桌面版的开发机沿用现有环境。
2. 安装 Android Studio，打开 SDK Manager，在 SDK Tools 中勾选 Android SDK Command-line Tools (latest)。需要 USB 安装时也勾选 Android SDK Platform-Tools。直接传 APK 到手机不需要模拟器或 USB 调试。
3. 运行 `python3 tools/android/build.py --setup`。脚本检查设备端需要的工具，只在缺少组件时调用 `sdkmanager`。首次安装时阅读并按提示确认许可。用 `python3 tools/android/build.py --check` 可只检查环境。
4. 选择上面的任一打包入口。首次编译耗时较长，后续复用 `build/android/` 下的两套 ARM 编译缓存。内存紧张时可加 `-j 4`。日志统一以 `[AndroidBuild]` 标记构建阶段。

| 依赖 | 定位方式 |
|---|---|
| JDK | `JAVA_HOME`、Android Studio 自带的 JBR，或 PATH 中的 JDK。推荐 JDK 21，最低 17 |
| Android SDK | `ANDROID_HOME`、`ANDROID_SDK_ROOT`、macOS 的 `~/Library/Android/sdk` 或 Windows 的 `%LOCALAPPDATA%\Android\Sdk`。非默认位置可一次性配置用户环境变量 |
| SDK 组件 | Platform 36（已有 36.1 也可）、Build-Tools 36.0.0、NDK r28c（28.2.13676358） |
| NDK | 依次检查 `ANDROID_NDK_HOME`、SDK 的 `ndk/28.2.13676358`、仓库内不入库的 `engine/android/ndk/28.2.13676358` |
| CMake 和 Ninja | 可使用系统工具。找不到合适版本时 `--setup` 通过 SDK Manager 安装 CMake 3.31.6 及自带的 Ninja |

## 更新安装和存档

测试包名为 `dev.stark.castleguard.blind`。首次打包自动生成测试签名，保存在本机 `.castleguard/android/signing/`。清理 `build/android/` 不会删除签名。安装包使用打包时的 UTC 年月日和小时作为版本号，方便来回验证不同提交。

- 同一台电脑打包会复用原签名。需要多台电脑轮流给同一台手机更新时，在可信设备间安全转移同一套测试签名，将 `CG_ANDROID_SIGNING_DIR` 指向含 `qa.p12` 和 `secret` 的受限目录。密钥别名为 `campaign`。请勿将这两个文件提交到 Git 或随 APK 分发。
- 遇到 `INSTALL_FAILED_UPDATE_INCOMPATIBLE`，先核对新旧包的签名。更换签名后卸载旧包会清除该应用的本地存档。遇到降级提示，检查电脑时间或重新打包。
- 若移动了整个仓库或更换 NDK 路径导致 CMake 缓存仍指向旧位置，可先移走 `build/android/` 再重建。无需重新安装 SDK 或生成签名。

## 构建边界与验证

脚本从 `code/axmol/CastleGuard` 提取游戏源码和资源到构建副本，用 CMake 和 NDK 编译 `arm64-v8a` 与 `armeabi-v7a`。采用 Release，关闭开发者工具和图集实验，保留 OpenAL 音效。离线试玩用 Android SDK 直接构建 Java 入口和资源，临时副本中关闭未使用的 Axmol 视频模块，省去 Gradle 的视频依赖下载。没有改动引擎源码、桌面工程或 Android Studio 的 Gradle 模板。

APK 最低 API 23，目标 API 36。构建检查两个架构的着色器、打包资源、签名和 APK 对齐，验证通过才替换输出。该测试签名只用于手机试玩。商店发布、AAB 和生产签名另行处理。

- 自动检查命令为 `python3 -m unittest discover -s tools/android -v`。
- 2026-12-28 在 macOS 用游戏提交 `fbdf424` 验证了双架构打包、增量复用、Android 16 ARM64 模拟器安装、重启和进入第 1 关。Windows 主机打包、32 位设备与 Android 真机未验证。
