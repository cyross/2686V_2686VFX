# ==============================================================================
# マニュアル用の道具
# ==============================================================================
# 出荷するものではない。マニュアルに載せる一覧を作り直すときだけ動かす。

# ------------------------------------------------------------------------------
# 道具は既定のビルド (ALL_BUILD) へ含めない
# ------------------------------------------------------------------------------
# この 3 つは、プラグインのソースと共有コードをもう一度まるごとコンパイルする
# (JUCE の組み方がコンソールアプリで、プラグインとは違うため)。出荷物を作る
# だけのときには要らないのに、Release で 4 分ほど掛かる。
#
# テストと同じく AllTools に集め、要るときだけ名指しで組む。
#
#   cmake --build <build> --config Release --target AllTools
add_custom_target(AllTools)

function(cy_register_tool target)
    add_dependencies(AllTools ${target})

    set_target_properties(${target} PROPERTIES EXCLUDE_FROM_ALL TRUE)

    # JUCE のアプリの形で作ったものは、アイコンの小さなライブラリを別に持つ
    if(TARGET ${target}_rc_lib)
        set_target_properties(${target}_rc_lib PROPERTIES EXCLUDE_FROM_ALL TRUE)
    endif()
endfunction()

# ------------------------------------------------------------------------------
# パラメータの一覧を書き出す
# ------------------------------------------------------------------------------
# 2686V はすべての音源を含むので、これ 1 つで全チャンネルぶんが採れる。
# プロセッサを作って、登録されているものをそのまま吐き出す。
#
# プラグインとは JUCE の組み方 (コンソールアプリ) が違うので、共有コード
# (Shared/) もつながずに、ここで一緒にコンパイルする。
file(GLOB_RECURSE PARAM_DUMP_SHARED_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/Shared/*.cpp"
)
juce_add_console_app(ParamDump PRODUCT_NAME "ParamDump")

juce_generate_juce_header(ParamDump)

file(GLOB_RECURSE PARAM_DUMP_PLUGIN_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/2686V/Source/*.cpp"
)

target_sources(ParamDump PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/ParamDump/ParamDump.cpp"
    ${PARAM_DUMP_PLUGIN_SOURCES}
    ${PARAM_DUMP_SHARED_SOURCES}
)

target_include_directories(ParamDump PRIVATE
    "${CMAKE_SOURCE_DIR}/2686V/Source"
    "${CMAKE_SOURCE_DIR}"                  # 共有コード ("Shared/...")
)

target_link_libraries(ParamDump PRIVATE
    AppIconForAbout_2686V
    VstLogoForAbout_2686V
    yaml-cpp::yaml-cpp
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
)

target_compile_definitions(ParamDump PRIVATE
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_CAMERA=0
    JUCE_USE_CDREADER=0
    JUCE_USE_CDBURNER=0

    # 名前と版は出力にそのまま載せる
    CY_HAS_CURVE=1

    CY_PLUGIN_GROUP="Multi"
    JucePlugin_Name="2686V"
    JucePlugin_VersionString="${PROJECT_VERSION}"
)

target_compile_features(ParamDump PRIVATE cxx_std_20)

if(MSVC)
    target_compile_options(ParamDump PRIVATE /utf-8 /FS /bigobj)
endif()

cy_register_tool(ParamDump)

# ------------------------------------------------------------------------------
# 2686VFX のパラメータの一覧を書き出す
# ------------------------------------------------------------------------------
# 書き出す中身はプラグインに依らず、プロセッサの型名も同じなので、
# 見に行くソースを差し替えた 2 つ目の的を立てるだけでよい。
juce_add_console_app(ParamDumpFx PRODUCT_NAME "ParamDumpFx")

juce_generate_juce_header(ParamDumpFx)

file(GLOB_RECURSE PARAM_DUMP_FX_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/2686VFX/Source/*.cpp"
)

target_sources(ParamDumpFx PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/ParamDump/ParamDump.cpp"
    ${PARAM_DUMP_FX_SOURCES}
    ${PARAM_DUMP_SHARED_SOURCES}
)

target_include_directories(ParamDumpFx PRIVATE
    "${CMAKE_SOURCE_DIR}/2686VFX/Source"
    "${CMAKE_SOURCE_DIR}"                  # 共有コード ("Shared/...")
)

target_link_libraries(ParamDumpFx PRIVATE
    AppIconForAbout_2686VFX
    VstLogoForAbout_2686VFX
    yaml-cpp::yaml-cpp
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
)

target_compile_definitions(ParamDumpFx PRIVATE
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_CAMERA=0
    JUCE_USE_CDREADER=0
    JUCE_USE_CDBURNER=0

    CY_HAS_CURVE=0

    CY_PLUGIN_GROUP="Fx"
    JucePlugin_Name="2686VFX"
    JucePlugin_VersionString="${PROJECT_VERSION}"
)

target_compile_features(ParamDumpFx PRIVATE cxx_std_20)

if(MSVC)
    target_compile_options(ParamDumpFx PRIVATE /utf-8 /FS /bigobj)
endif()

cy_register_tool(ParamDumpFx)

# ------------------------------------------------------------------------------
# OP24V のパラメータの一覧を書き出す
# ------------------------------------------------------------------------------
# 書き出す中身はプラグインに依らず、プロセッサの型名も同じなので、
# 見に行くソースを差し替えた的をもう 1 つ立てるだけでよい。OP24 は 2686V に無い音源なので、
# OP24V から採る。
juce_add_console_app(ParamDumpOp24 PRODUCT_NAME "ParamDumpOp24")

juce_generate_juce_header(ParamDumpOp24)

file(GLOB_RECURSE PARAM_DUMP_OP24_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/OP24V/Source/*.cpp"
)

target_sources(ParamDumpOp24 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/ParamDump/ParamDump.cpp"
    ${PARAM_DUMP_OP24_SOURCES}
    ${PARAM_DUMP_SHARED_SOURCES}
)

target_include_directories(ParamDumpOp24 PRIVATE
    "${CMAKE_SOURCE_DIR}/OP24V/Source"
    "${CMAKE_SOURCE_DIR}"                  # 共有コード ("Shared/...")
)

target_link_libraries(ParamDumpOp24 PRIVATE
    AppIconForAbout_OP24V
    VstLogoForAbout_OP24V
    yaml-cpp::yaml-cpp
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
)

target_compile_definitions(ParamDumpOp24 PRIVATE
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_CAMERA=0
    JUCE_USE_CDREADER=0
    JUCE_USE_CDBURNER=0

    CY_HAS_CURVE=1

    CY_PLUGIN_GROUP="Modern"
    JucePlugin_Name="OP24V"
    JucePlugin_VersionString="${PROJECT_VERSION}"
)

target_compile_features(ParamDumpOp24 PRIVATE cxx_std_20)

if(MSVC)
    target_compile_options(ParamDumpOp24 PRIVATE /utf-8 /FS /bigobj)
endif()

cy_register_tool(ParamDumpOp24)

# ------------------------------------------------------------------------------
# マニュアルに貼るスクリーンショットを撮る
# ------------------------------------------------------------------------------
# 本物のプロセッサと画面を立ち上げ、部品の木をたどって PNG を書き出す。
# 画面のテスト (tests/gui) と同じく、プラグインの本体 (静的ライブラリ) を
# そのままつなぐので、プラグインごとに 1 つ作る (Screenshots_2686V など)。
# まとめて組んで回すのは tools/screenshots.py (スキル /screenshots から呼ぶ)。
#
# 全部ではなく名指しで組む。AllTools には入れない (13 本ぶんで重いため)。
set(CY_SCREENSHOT_PLUGINS 2686V 2686VLight 2686VOrigin 26V OPZX7S OP24V 2686VFX OPNV OPLV OPMV WTV PCMV PULSEV)

add_custom_target(AllScreenshots)

foreach(CY_PLUGIN IN LISTS CY_SCREENSHOT_PLUGINS)
    if(NOT TARGET ${CY_PLUGIN})
        continue()
    endif()

    set(CY_SHOT Screenshots_${CY_PLUGIN})

    add_executable(${CY_SHOT} "${CMAKE_CURRENT_SOURCE_DIR}/Screenshots/Screenshots.cpp")

    # 長いパスへ書けるようにする (ディレクトリを深く掘るため)
    if(WIN32)
        target_sources(${CY_SHOT} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Screenshots/LongPath.manifest")
    endif()

    target_include_directories(${CY_SHOT} PRIVATE
        $<TARGET_PROPERTY:${CY_PLUGIN},INCLUDE_DIRECTORIES>
        "${CMAKE_SOURCE_DIR}/${CY_PLUGIN}/Source"
        "${CMAKE_SOURCE_DIR}/tests/gui"        # EditorTestAccess.h (画面の中を触る口)
    )

    target_compile_definitions(${CY_SHOT} PRIVATE
        $<TARGET_PROPERTY:${CY_PLUGIN},COMPILE_DEFINITIONS>
    )

    target_link_libraries(${CY_SHOT} PRIVATE ${CY_PLUGIN})

    target_compile_features(${CY_SHOT} PRIVATE cxx_std_20)

    set_target_properties(${CY_SHOT} PROPERTIES EXCLUDE_FROM_ALL TRUE)

    add_dependencies(AllScreenshots ${CY_SHOT})

    if(MSVC)
        target_compile_options(${CY_SHOT} PRIVATE /utf-8 /FS)
    endif()
endforeach()
