# /****************************************************************************
# Copyright (c) 2013-2014 cocos2d-x.org
# Copyright (c) 2019-present Axmol Engine contributors (see AUTHORS.md).
#
# https://axmol.dev/
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:

# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.

# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.
# ****************************************************************************/

cmake_minimum_required(VERSION 3.22...4.1)

set(APP_NAME CastleGuard)

project(${APP_NAME})

if(XCODE)
  set(CMAKE_XCODE_GENERATE_TOP_LEVEL_PROJECT_ONLY TRUE)
endif()

set(_is_axmol_embed FALSE)
set(_AX_USE_PREBUILT FALSE)

set(CMAKE_MODULE_PATH
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules
)

# NOTE: The order of the cmake module "include(AXGame...)" statements matters
include(AXGameEngineOptions)
include(AXGameEngineSetup)

# The common cross-platforms source files and header files
file(GLOB_RECURSE GAME_HEADER CONFIGURE_DEPENDS
  Source/*.h Source/*.hpp
)

file(GLOB_RECURSE GAME_SOURCE CONFIGURE_DEPENDS
  Source/*.cpp Source/*.c
)

set(GAME_INC_DIRS
  "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

# 调试内容开关：调试按钮 / ImGui 开发者工具 / 桌面调试键。
# 开发期默认 ON；正式包（提审/发布）构建时传 -DCG_DEBUG_TOOLS=OFF，
# 相关代码经预处理整块剔除，不进二进制（不是隐藏，是不存在）
option(CG_DEBUG_TOOLS "Enable in-game debug tools (buttons, ImGui developer panel)" ON)
if(CG_DEBUG_TOOLS AND MACOSX)
  get_filename_component(CG_PLANNER_PROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
  set_property(SOURCE Source/App/PlannerWorkbench.cpp APPEND PROPERTY COMPILE_DEFINITIONS
    "CG_PLANNER_PROJECT_ROOT=\"${CG_PLANNER_PROJECT_ROOT}\"")
endif()
# 图集烘焙实验（docs/16）：开启后启动画面换成实验场景，不进入游戏。默认关闭。
# 只给这两个源文件注入宏，开关切换时只重编它们。
option(CG_ATLAS_EXPERIMENT "Run the atlas bake experiment instead of the game" OFF)
set_property(SOURCE Source/App/AppDelegate.cpp Source/App/AtlasBakeExperiment.cpp APPEND PROPERTY COMPILE_DEFINITIONS
  "CG_ATLAS_EXPERIMENT=$<BOOL:${CG_ATLAS_EXPERIMENT}>")
option(CG_CAMPAIGN_FIRST_CLEAR_LOOT "Enable the campaign first-clear loot choice" OFF)
set_property(SOURCE Source/Progression/GameData.cpp APPEND PROPERTY COMPILE_DEFINITIONS
  "CG_CAMPAIGN_FIRST_CLEAR_LOOT=$<BOOL:${CG_CAMPAIGN_FIRST_CLEAR_LOOT}>")

set(content_folder
  "${CMAKE_CURRENT_SOURCE_DIR}/Content"
)

# Desktop packaging enumerates resources at configure time. Re-scan when a table is added or removed.
if(APPLE OR WINDOWS)
  file(GLOB cg_config_tables CONFIGURE_DEPENDS "${content_folder}/config/*.json")
endif()
if(APPLE)
  ax_mark_multi_resources(common_content_files RES_TO "Resources" FOLDERS ${content_folder})
elseif(WINDOWS)
  ax_mark_multi_resources(common_content_files RES_TO "Content" FOLDERS ${content_folder})
endif()

# 开发者工具的中文字体（10MB）和核心巡检波次只服务开发期，正式包不打包
if(NOT CG_DEBUG_TOOLS)
  list(FILTER common_content_files EXCLUDE REGEX "NotoSansSC")
  list(FILTER common_content_files EXCLUDE REGEX "core-waves\\.json$")
endif()

include(AXGameSourceSetup)

# mark app complie info and libs info
set(APP_SOURCES
  ${GAME_HEADER}
  ${GAME_SOURCE}
)

if(LINUX OR MACOSX OR WINDOWS)
  option(_AX_TESTS "Enable doctest" OFF)
endif()

if(_AX_TESTS)
  set(TEST_TARGET_NAME "${APP_NAME}_test")

  file(GLOB_RECURSE TEST_HEADER CONFIGURE_DEPENDS
    Tests/*.h Tests/*.hpp
  )
  list(APPEND TEST_HEADER ${GAME_HEADER})

  file(GLOB_RECURSE TEST_SOURCE CONFIGURE_DEPENDS
    Tests/*.cpp Tests/*.c
  )
  list(APPEND TEST_SOURCE ${GAME_SOURCE})

  set(TEST_TARGET_SOURCES
    ${APP_SOURCES}
    ${TEST_HEADER}
    ${TEST_SOURCE}
  )

 set(TEST_INC_DIRS
   "${CMAKE_CURRENT_SOURCE_DIR}/Tests"
   "${CMAKE_CURRENT_SOURCE_DIR}/Source"
 )
endif()

include(AXGameTargetSetup)

# mark app resources, resource will be copy auto after mark
ax_setup_app_config(${APP_NAME})

# 网页端的 Content 由链接器打进 .data。只改题记、配表或图层时也要刷新客户端资源包。
if(EMSCRIPTEN)
  file(GLOB_RECURSE cg_web_assets CONFIGURE_DEPENDS LIST_DIRECTORIES false
    "${content_folder}/config/*.json"
    "${content_folder}/kingdom/*.json" "${content_folder}/kingdom/*.png"
    "${content_folder}/atlas/*.plist" "${content_folder}/atlas/*.png"
    "${content_folder}/audio/*.wav"
    "${content_folder}/audio/*.ogg")
  set_property(TARGET ${APP_NAME} APPEND PROPERTY LINK_DEPENDS ${cg_web_assets})
endif()

if(_AX_TESTS)
  ax_setup_app_config(${TEST_TARGET_NAME} CONSOLE)
endif()

# Add any libraries you need to link to the project after this point

# 调试开关注入预处理宏（option 定义在上方资源段，因为正式包要过滤调参字体资源）
target_compile_definitions(${APP_NAME} PRIVATE CG_DEBUG_TOOLS=$<IF:$<BOOL:${CG_DEBUG_TOOLS}>,1,0>)
if(_AX_TESTS)
  # 规则测试不需要 ImGui 调试层；关闭后测试目标只链接正式玩法代码。
  target_compile_definitions(${TEST_TARGET_NAME} PRIVATE CG_DEBUG_TOOLS=0)
endif()

# Default Platform-specific setup
include(AXGamePlatformSetup)

# Make sure the AXGameFinalSetup is included at the end of this file
include(AXGameFinalSetup)

# The engine only embeds OpenAL for Xcode builds. Ninja must assemble and sign
# the macOS bundle after linking, or dyld cannot start the executable.
if(MACOSX AND CMAKE_GENERATOR MATCHES "Ninja" AND AX_ENABLE_AUDIO AND ALSOFT_OSX_FRAMEWORK)
  function(cg_package_macos_audio target)
    add_custom_command(TARGET ${target} POST_BUILD
      COMMAND "${CMAKE_COMMAND}" -E make_directory
        "$<TARGET_BUNDLE_CONTENT_DIR:${target}>/Frameworks"
      COMMAND "${CMAKE_COMMAND}" -E rm -rf
        "$<TARGET_BUNDLE_CONTENT_DIR:${target}>/Frameworks/soft_oal.framework"
      COMMAND /usr/bin/ditto
        "$<TARGET_BUNDLE_DIR:OpenAL>"
        "$<TARGET_BUNDLE_CONTENT_DIR:${target}>/Frameworks/soft_oal.framework"
      COMMAND /usr/bin/codesign --force --deep --sign -
        "$<TARGET_BUNDLE_DIR:${target}>"
      COMMAND /usr/bin/codesign --verify --deep --strict
        "$<TARGET_BUNDLE_DIR:${target}>"
      COMMENT "Packaging macOS audio framework for ${target}"
      VERBATIM)
  endfunction()

  cg_package_macos_audio(${APP_NAME})
  if(_AX_TESTS)
    cg_package_macos_audio(${TEST_TARGET_NAME})
  endif()
endif()

# Resource-only edits do not relink the executable, so POST_BUILD signing does
# not run. The planner uses this target to seal the bundle after all copies finish.
if(MACOSX)
  add_custom_target(${APP_NAME}_prepare
    COMMAND /usr/bin/codesign --force --deep --sign - "$<TARGET_BUNDLE_DIR:${APP_NAME}>"
    COMMAND /usr/bin/codesign --verify --deep --strict "$<TARGET_BUNDLE_DIR:${APP_NAME}>"
    DEPENDS ${APP_NAME}
    COMMENT "Preparing signed ${APP_NAME} with saved configuration"
    VERBATIM)
endif()
