# ==============================================================================
# ユニットテスト
# ==============================================================================
# 音を決めているロジック (Effect / Generator / Advanced/Curve) を、JUCE を
# 読み込まずにそのままコンパイルして検証する。
#
# これらの層が JUCE から使っているのは juce::MathConstants だけなので、
# tests/shim/JuceHeader.h をインクルードパスの先頭に置いて差し替える。
# テスト対象のソースは出荷されるものと同一ファイルを指す。
#
# 4 プラグインはソースを丸ごと複製しているため、機能が最も多い 2686V を
# 代表としてテストし、複製先とのズレは別途 drift テストで検出する。

set(TEST_TARGET_SOURCE_ROOT "${CMAKE_SOURCE_DIR}/2686V/Source")

# 12 本で共有するコード。プラグインの Source から移したもの。
set(SHARED_SOURCE_ROOT "${CMAKE_SOURCE_DIR}/Shared")

# ------------------------------------------------------------------------------
# テストは既定のビルド (ALL_BUILD) へ含めない
# ------------------------------------------------------------------------------
# 12 本ぶんの画面のテストまであるので、出荷物を作るだけのときに全部を組むと
# 待たされる。テストは AllTests に集め、組むかどうかはビルドのプリセットで
# 選ぶ (CMakePresets.json)。
#
#   *-debug          本体とテスト
#   *-release        本体だけ
#   *-release-tests  本体とテスト
#
# 構成 (Debug / Release) で ALL_BUILD へ入れるかを変えられるのは Ninja
# Multi-Config だけで、Visual Studio はできない。そのためプリセットで分ける。
add_custom_target(AllTests)

function(cy_register_test target)
    add_dependencies(AllTests ${target})

    set_target_properties(${target} PROPERTIES EXCLUDE_FROM_ALL TRUE)

    # JUCE のアプリの形で作ったもの (IoTests) は、アイコンの小さな
    # ライブラリを別に持つ。これも外す。
    if(TARGET ${target}_rc_lib)
        set_target_properties(${target}_rc_lib PROPERTIES EXCLUDE_FROM_ALL TRUE)
    endif()
endfunction()

# ---- テスト対象 (出荷されるソースそのもの) ----
set(UNDER_TEST_SOURCES
    "${SHARED_SOURCE_ROOT}/Advanced/Curve/AdvancedCurve.cpp"

    "${SHARED_SOURCE_ROOT}/Effect/Envelope/Amp/Adsr/EnvAmpAdsr.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Envelope/Amp/FmRgAdddr/EnvFmRgAdddr.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Envelope/Amp/FmRgAdssr/EnvFmRgAdssr.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Envelope/Amp/OplAdsr/EnvOplAdsr.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Envelope/Amp/Opzx7Adddr/EnvOpzx7Adddr.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Envelope/Amp/SsgHw/EnvSsgHw.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Envelope/Amp/SsgSw256/EnvSsgSw256.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Envelope/Pitch/Adsr/EnvPirchAdsr.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Envelope/Pitch/SsgHw/EnvSsgHw.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Envelope/Pitch/SsgSw256/EnvSsgSw256.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Envelope/Step/EnvStep.cpp"

    "${SHARED_SOURCE_ROOT}/Effect/KeyScale/Ma7/KSMa7.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/KeyScale/Opl/KSOpl.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/KeyScale/Opn/KSOpn.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/KeyScale/Opp/KSOpp.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/KeyScale/Ops/KSOps.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/KeyScale/Opz/KSOpz.cpp"

    "${SHARED_SOURCE_ROOT}/Effect/Detune/Opl/DetuneOpl.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Detune/Opm/DetuneOpm.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Detune/Opn/DetuneOpn.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Detune/Opzx7/DetuneOpzx7.cpp"

    "${SHARED_SOURCE_ROOT}/Effect/Feedback/Feedback.cpp"

    "${SHARED_SOURCE_ROOT}/Effect/Lfo/N88/LfoN88.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Lfo/Opna/LfoOpna.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Lfo/Opm/LfoOpm.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Lfo/Opzx7/LfoOpzx7Unit.cpp"
    "${SHARED_SOURCE_ROOT}/Generator/Noise/Lfsr/GenNoiseLfsr.cpp"

    "${SHARED_SOURCE_ROOT}/Core/Fm/FmOperator.cpp"
    "${SHARED_SOURCE_ROOT}/Core/Fm/FmSsgWave.cpp"
    "${SHARED_SOURCE_ROOT}/Generator/Noise/Ssg/GenNoiseSsg.cpp"
    "${SHARED_SOURCE_ROOT}/Synth/Opzx7/Operator/SynthOpzx7Op.cpp"
    "${SHARED_SOURCE_ROOT}/Effect/Lfo/Opzx7/LfoOpzx7.cpp"
    "${SHARED_SOURCE_ROOT}/Generator/Fm/Fix/FmFix.cpp"
    "${SHARED_SOURCE_ROOT}/Gui/Components/WavePreview/WavePreviewSource.cpp"

    "${SHARED_SOURCE_ROOT}/Core/Synth/SynthHelpers.cpp"
    "${SHARED_SOURCE_ROOT}/Generator/Pcm/Helper/GenPcmHelper.cpp"
    "${SHARED_SOURCE_ROOT}/Generator/Pcm/Helper/GenPcmNoiseReducer.cpp"
    "${SHARED_SOURCE_ROOT}/Generator/Pcm/Adpcm/GenAdpcm.cpp"
    "${SHARED_SOURCE_ROOT}/Generator/Pcm/Arcade/GenArcadeAdpcm.cpp"
    "${SHARED_SOURCE_ROOT}/Generator/Pcm/Brr/GenBrr.cpp"
    "${SHARED_SOURCE_ROOT}/Generator/Pcm/Dpcm/GenDpcm.cpp"
    "${SHARED_SOURCE_ROOT}/Generator/Pcm/Ima/GenIma.cpp"
    "${SHARED_SOURCE_ROOT}/Generator/Pcm/Vag/GenVag.cpp"
)

# ---- テストコード ----
file(GLOB TEST_CASE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cases/*.cpp")

add_executable(RetroSynthsTests
    "${CMAKE_CURRENT_SOURCE_DIR}/TestMain.cpp"
    ${TEST_CASE_SOURCES}
    ${UNDER_TEST_SOURCES}
)

target_include_directories(RetroSynthsTests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/shim"     # JuceHeader.h の差し替え。必ず先頭。
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${TEST_TARGET_SOURCE_ROOT}"
    "${CMAKE_SOURCE_DIR}"                  # 共有コード ("Shared/...")
    "${CMAKE_SOURCE_DIR}/external/doctest"
)

target_compile_definitions(RetroSynthsTests PRIVATE
    TEST_SOURCE_ROOT="${CMAKE_SOURCE_DIR}"

    # doctest は既定で <tuple> などを取り込まず namespace std へ前方宣言を置く。
    # 標準では禁じられている書き方で、MSVC が C5285 で警告する。
    # doctest 側が用意しているこのスイッチを立てると本物の標準ヘッダを
    # 読むようになり、前方宣言そのものが消える。
    DOCTEST_CONFIG_USE_STD_HEADERS
)

target_compile_features(RetroSynthsTests PRIVATE cxx_std_20)

cy_register_test(RetroSynthsTests)

if(MSVC)
    target_compile_options(RetroSynthsTests PRIVATE /utf-8 /FS)
endif()

# ------------------------------------------------------------------------------
# CTest への登録
# ------------------------------------------------------------------------------
# doctest_discover_tests を使うと TEST_CASE が 1 件ずつ CTest に並ぶので、
# Visual Studio のテストエクスプローラーでも個別に実行・結果確認ができる。
#
# ただしこの仕組みは、並べる中身を知るために「組んだ実行ファイルをその場で
# 走らせる」。別の CPU 向けに組んでいるときは走らせられず、そこで組み立て
# 全体が止まってしまう。走らせられるときだけ登録する。
#
# ARM64 の Windows は x64 のものも動かせるので、そちらが親なら何でも走る。
# x64 の親から ARM64 を組んだときだけが、走らせられない組み合わせになる。
set(CY_TESTS_RUNNABLE ON)

# 別の OS 向けに組むときは CMake が教えてくれる。Linux の載せ替えは
# こちらで拾える。
if(CMAKE_CROSSCOMPILING)
    set(CY_TESTS_RUNNABLE OFF)
endif()

# Visual Studio で CPU だけを変えるときは、同じ OS のままなので上では
# 拾えない。綴りはプリセットに書いたものがそのまま入る (arm64 とも
# ARM64 とも来る) ので、大文字にそろえてから比べる。
string(TOUPPER "${CMAKE_VS_PLATFORM_NAME}" CY_TARGET_PLATFORM)
string(TOUPPER "${CMAKE_HOST_SYSTEM_PROCESSOR}" CY_HOST_PLATFORM)

if(CY_TARGET_PLATFORM AND NOT CY_HOST_PLATFORM STREQUAL "ARM64")
    if(CY_TARGET_PLATFORM MATCHES "^ARM")
        set(CY_TESTS_RUNNABLE OFF)
    endif()
endif()

if(CY_TESTS_RUNNABLE)
    list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/external/doctest/scripts/cmake")
    include(doctest)

    doctest_discover_tests(RetroSynthsTests)
else()
    message(STATUS
        "テストは組むが CTest へは登録しない: "
        "${CMAKE_VS_PLATFORM_NAME} 向けの実行ファイルを "
        "${CMAKE_HOST_SYSTEM_PROCESSOR} のこの機械では走らせられないため")
endif()

# ==============================================================================
# パラメータファイルの読み書き
# ==============================================================================
# ParamFile は juce::var と yaml-cpp の上に載っているため、上のテストのように
# JUCE を差し替えられない。別の実行ファイルにして本物の JUCE を読み込む。
#
# 見ているのは主に、JSON と YAML のどちらで書いても同じ値へ戻ることと、
# 数に見える文字列が数として読み戻されないこと。
#
# 保存した相対パスの基準がずれたファイルを名前で探し直す口 (IoMovedFile.h) も
# ここで見る。ファイルを置いて探すだけなので、同じ実行ファイルに相乗りさせる。
juce_add_console_app(IoTests PRODUCT_NAME "IoTests")

juce_generate_juce_header(IoTests)

target_sources(IoTests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/io/ParamFileTests.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/io/MovedFileTests.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/io/PathRootTests.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/io/StepTableTests.cpp"
    "${SHARED_SOURCE_ROOT}/Core/Io/ParamFile.cpp"
    "${SHARED_SOURCE_ROOT}/Core/Gui/GuiI18n.cpp"
)

target_include_directories(IoTests PRIVATE
    "${TEST_TARGET_SOURCE_ROOT}"
    "${CMAKE_SOURCE_DIR}"                  # 共有コード ("Shared/...")
    "${CMAKE_SOURCE_DIR}/external/doctest"
)

target_link_libraries(IoTests PRIVATE
    yaml-cpp::yaml-cpp
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
)

target_compile_definitions(IoTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    DOCTEST_CONFIG_USE_STD_HEADERS
)

target_compile_features(IoTests PRIVATE cxx_std_20)

cy_register_test(IoTests)

if(MSVC)
    target_compile_options(IoTests PRIVATE /utf-8 /FS)
endif()

if(CY_TESTS_RUNNABLE)
    doctest_discover_tests(IoTests)
endif()

# ==============================================================================
# 画面 (13 本すべて)
# ==============================================================================
# 本物のプロセッサと画面を立ち上げて、部品の止め方などを確かめる。
#
# プラグインの本体 (共有コードの静的ライブラリ) をそのまま結びつける。
# JUCE がプラグインの各形式 (VST3 / Standalone) を組むときと同じく、
# 本体の取り込み先と定義を写して、同じ JuceHeader.h を読ませる。
#
# 本ごとに 1 つずつ作る (GuiTests_2686V など)。本へ展開したときの取りこぼし
# を拾うため。どの区分も持つ 2686V でだけ「区分が見つからない」を失敗にする。
set(CY_GUI_TEST_PLUGINS 2686V 2686VLight 26V 2686VOrigin OPZX7S OP24V 2686VFX OPNV OPLV OPMV WTV PCMV PULSEV)

foreach(CY_PLUGIN IN LISTS CY_GUI_TEST_PLUGINS)
    if(NOT TARGET ${CY_PLUGIN})
        continue()
    endif()

    set(CY_GUI_TEST GuiTests_${CY_PLUGIN})

    add_executable(${CY_GUI_TEST}
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/GuiTestMain.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/EnableRulesTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/PlayingLampTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/ParamEditTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/EditSectionTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/N88DisplayTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/SsgValueTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/StepSnapTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/SliderNudgeTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/PresetStateTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/ParamModLayoutTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/GroupFoldTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/HoverTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/AlgMatrixDialogTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/AlgFbFileTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/FileLabelTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/EditMarkTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/ColourDialogTest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/ColourReloadTest.cpp"
    )

    target_include_directories(${CY_GUI_TEST} PRIVATE
        $<TARGET_PROPERTY:${CY_PLUGIN},INCLUDE_DIRECTORIES>
        "${CMAKE_SOURCE_DIR}/${CY_PLUGIN}/Source"
        "${CMAKE_SOURCE_DIR}/external/doctest"
    )

    target_compile_definitions(${CY_GUI_TEST} PRIVATE
        $<TARGET_PROPERTY:${CY_PLUGIN},COMPILE_DEFINITIONS>
        DOCTEST_CONFIG_USE_STD_HEADERS
    )

    if(CY_PLUGIN STREQUAL "2686V")
        target_compile_definitions(${CY_GUI_TEST} PRIVATE GUI_TEST_REQUIRE_ALL)
    endif()

    # OP24V にしかない機能 (声を CPU スレッドで分けて鳴らす・GPU で鳴らす・メイングループの OP 図)
    if(CY_PLUGIN STREQUAL "OP24V")
        target_sources(${CY_GUI_TEST} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/Op24ThreadsTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/Op24FileTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/Op24GpuTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/Op24MainGroupTest.cpp")
    endif()

    # オペレーター単位のステレオ化。OPZX7 か OP24 を持つ本だけ
    if(CY_PLUGIN MATCHES "^(2686V|2686VLight|OPZX7S|OP24V)$")
        target_sources(${CY_GUI_TEST} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/gui/OpStereoTest.cpp")
    endif()

    # GPU で鳴らしている途中で失敗したとき。エンジンは OPZX7 と OP24 に 1 つずつある
    if(CY_PLUGIN STREQUAL "OP24V" OR CY_PLUGIN STREQUAL "OPZX7S")
        target_sources(${CY_GUI_TEST} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/gui/GpuFailureTest.cpp")
    endif()

    # 2686VFX にしかない機能 (変調を動かす鍵盤の割り当て、出力の LEVEL と全体のバイパス)
    if(CY_PLUGIN STREQUAL "2686VFX")
        target_sources(${CY_GUI_TEST} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/FxKeyAssignTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/FxOutputTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/FxPcmNoiseReductionTest.cpp")
        target_compile_definitions(${CY_GUI_TEST} PRIVATE GUI_TEST_IS_FX)
    endif()

    # 音源のチャンネルを持つ本だけ (2686VFX は音を作らない)
    if(NOT CY_PLUGIN STREQUAL "2686VFX")
        target_sources(${CY_GUI_TEST} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/ChannelQualityTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/VoicePitchTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/TapSeqVoiceTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/TapSeqLayoutTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/PatternTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/ShowHideTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/SlotClickTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/PcmOneSecGuiTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/PcmToneFitVoiceTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/ParamModTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/InitRedrawTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/StageWaveTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/AttackLevelGuiTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/Wave3DTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/MidiFileTest.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/gui/NameLabelTest.cpp")
    endif()

    # SETTINGS の「声を CPU スレッドで分けて鳴らす」。OP24V は OP24 の負荷の画面で分け方を持つので
    # Op24ThreadsTest で見る
    if(NOT CY_PLUGIN STREQUAL "2686VFX" AND NOT CY_PLUGIN STREQUAL "OP24V")
        target_sources(${CY_GUI_TEST} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/gui/VoiceThreadsTest.cpp")
    endif()

    target_link_libraries(${CY_GUI_TEST} PRIVATE ${CY_PLUGIN})

    target_compile_features(${CY_GUI_TEST} PRIVATE cxx_std_20)

    cy_register_test(${CY_GUI_TEST})

    if(MSVC)
        target_compile_options(${CY_GUI_TEST} PRIVATE /utf-8 /FS)
    endif()

    if(CY_TESTS_RUNNABLE)
        doctest_discover_tests(${CY_GUI_TEST})
    endif()
endforeach()

# ------------------------------------------------------------------------------
# 音を作る処理の重さを測る (4.5.0)
# ------------------------------------------------------------------------------
# テストではないので AllTests へは入れず、既定のビルドからも外す。測るときだけ
# Release で組む。
#
#   cmake --build out/b --config Release --target SynthBench_OPZX7S
set(CY_BENCH_PLUGINS OPZX7S)

foreach(CY_PLUGIN IN LISTS CY_BENCH_PLUGINS)
    if(NOT TARGET ${CY_PLUGIN})
        continue()
    endif()

    set(CY_BENCH SynthBench_${CY_PLUGIN})

    add_executable(${CY_BENCH}
        "${CMAKE_CURRENT_SOURCE_DIR}/bench/SynthBench.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/bench/BenchProfiler.cpp")

    target_include_directories(${CY_BENCH} PRIVATE
        $<TARGET_PROPERTY:${CY_PLUGIN},INCLUDE_DIRECTORIES>
        "${CMAKE_SOURCE_DIR}/${CY_PLUGIN}/Source"
    )

    target_compile_definitions(${CY_BENCH} PRIVATE
        $<TARGET_PROPERTY:${CY_PLUGIN},COMPILE_DEFINITIONS>
    )

    target_link_libraries(${CY_BENCH} PRIVATE ${CY_PLUGIN})
    target_compile_features(${CY_BENCH} PRIVATE cxx_std_20)

    set_target_properties(${CY_BENCH} PROPERTIES EXCLUDE_FROM_ALL TRUE)

    if(MSVC)
        target_compile_options(${CY_BENCH} PRIVATE /utf-8 /FS)
    endif()
endforeach()
