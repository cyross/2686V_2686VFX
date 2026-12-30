#pragma once

#include <JuceHeader.h>

#include "../Pattern/Pattern.h"

#include <functional>
#include <memory>

#include "../../../Core/Io/ParamFile.h"
#include "Shared/Core/Synth/StepTable.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiValues.h"
#include "Shared/Core/Gui/GuiEnvelopeGraph.h"
#include "Shared/Advanced/Curve/AdvancedCurve.h"
#include "../Separator/NormalSeparator.h"
#include "../StepSnap/StepSnap.h"
#include "../SsgSwButtons/SsgSwButtons.h"
#include "../PitchButtons/PitchButtons.h"
#include "../ValueButtons/ValueButtons.h"
#include "../NudgeSlider/NudgeSliderFloat.h"
#include "../StepValues/StepValues.h"
#include "../StepLoops/StepLoops.h"

// ============================================================================
// 256 段のエンベロープの区分 (SSG SW AMP / PITCH ENV[256] など)
// ============================================================================
// 段の R / L は 256 段ぶんあり、パラメータではなくプロセッサの表
// (StepTable) が持つ。つまみは「対象を選ぶもの + 値」の 1 組だけ置き、
// 選んでいない段の値は帯 (GuiStepValues) へまとめて描く。帯は STEPS の
// 段数ぶんだけ並べるので、段を増やすと区分が縦に伸びる。
//
// 頭 (BYPASS / STEPS / KEEP / LOOP / STL / RR / LR / ENDL) はパラメータ。
// 値の対象の 0 は STL (パラメータ)、1 以降が表の L1〜。
//
//   Bypass / Enable
//   TARGET       (PARAM ENV だけ。動かすパラメータ)
//   STEPS
//   KEEP
//   STRICT R     (4.3.0。段もリリースも R 秒を守る)
//   START NOW    (4.3.0。押したときにまだ走っていれば、その時点の値から始める)
//   T SYNC       (4.3.0。RATE の段の 1 刻みをテンポに合わせる)
//   LOOP / LOOP MODE
//     Original Mode : LOOP.TO / LOOP.CNT
//     Rich Mode     : LP.TARGET / START / END / COUNT / ADD・DELETE / 一覧 (4.1.0)
//   R.TARGET / RATE / MODE / DELTA / TICK / TICK NOTE / 帯 (R1〜。RATE の段は D1〜)
//   L.TARGET / LEVEL / (STEPS) / 帯 (STL, L1〜)
//   RR / LR / RR MODE / RR DELTA / RR TICK / RR NOTE   リリース
//
// MODE / DELTA / TICK / TICK NOTE は段ごとの進め方 (4.3.0, StepRate.h)。表に持ち、
// R.TARGET で選んだ段のものを出す。RR の 4 つはリリースのもの (表の releaseStep)。
//   Use Endl / ENDL
//
// 種類ごとに違うところ (見出し・鍵・値の範囲・補正ボタンなど) は Spec で渡す。
class GuiComponentStepEnv : public GuiBase, private juce::Timer {
public:
    struct Spec {
        // Amp   : 音量 (SSG SW AMP ENV[256])
        // Pitch : 音程 (SSG SW PITCH ENV[256])
        // Duty  : 矩形波のデューティ比 % (DUTY RATIO ENV)
        // Peak  : 三角波の頂点 0〜1 (PEAK RATIO ENV)
        // Alg   : チャンネルの ALG (ALG ENV)。常に KEEP。STEPS は持たない
        // Param : 選んだパラメータ (PARAM ENV[256], 4.3.0)。値は指し先のパラメータの 0〜1 で
        //         持ち、画面には指し先のパラメータの書き方で出す
        enum class Kind { Amp, Pitch, Duty, Peak, Alg, Param };

        Kind kind = Kind::Amp;
        juce::String title;

        // 表の鍵とパラメータの頭 (CPK::ssgSwEnv256 など)。表は code + tableKey。
        juce::String tableKey;

        // パラメータの鍵 (code の後ろ)。PARAM ENV は STL / LR / ENDL を持たない (表の値の組にある)
        juce::String steps, keep, loop, loopTo, loopCount, loopMode, stl, lr, rr, endl, endlEnable;

        // STRICT R (4.3.0)。入れると段もリリースも R 秒を守る。空なら置かない
        juce::String strictRate;

        // START NOW / T SYNC (4.3.0)。空なら置かない
        juce::String startNow, tickSync;

        // 値の範囲。整数なら interval を 1 にする
        double rateMin = 0.0, rateMax = 1.0, rateInterval = 0.001;
        double levelMin = 0.0, levelMax = 1.0, levelInterval = 0.001;
        int levelDecimals = 3;

        // 表示の名前
        juce::String startLabel = "STL";
        juce::String levelPrefix = "L";
        juce::String levelLabel = "LEVEL";
        juce::String levelTargetLabel = "L.TARGET";

        // 区分のパラメータファイル
        juce::String fileFormat;            // 印 ("ssgSwEnv256")
        juce::String legacyFileFormat;      // 3.6.3 までの [11] の印 ("ssgSwEnv11")
        juce::String sixStepFileFormat;     // 3.6.3 までの 6 段の印 ("ssgSwEnv")。無ければ空
        juce::String browserKind;
        juce::String extension;

        // ---- PARAM ENV (Kind::Param)
        // TARGET のパラメータの鍵 (code の後ろ) と、並べる名前
        juce::String target;
        juce::StringArray targetLabels;

        // 指し先のパラメータの鍵。code はつまみを束ねている頭 (OPNA_OP0 など)、target は TARGET の値
        std::function<juce::String(const juce::String& code, int target)> targetParamId;

        // 4.2.x までの TL ENV のファイルの印と、チャンネルのファイルでの鍵。
        // 読んだら TARGET を tlTarget にして、値を tlMax で割って 0〜1 にする
        juce::String legacyTlFormat;
        juce::String legacyTlKey;
        int tlTarget = 0;
        float tlMax = 127.0f;
    };

    GuiComponentStepEnv(const GuiContext& context, const Spec& spec);
    ~GuiComponentStepEnv() override { stopTimer(); }

    // 区分の見出し。右クリックの IMPORT / EXPORT をつなぐのに使う
    GuiCategoryLabel& category() { return cat; }

    // 簡易表示モードで丸ごと隠す。見出しごと消え、縦の場所も取らない。
    void setCategoryVisible(bool visible) {
        cat.setHidden(!visible);
        cat.setVisible(visible);
    }

    // 簡易表示モードの一括操作で使う口。「切ってあるか」で答える。
    bool hasBypassSwitch() const { return true; }
    bool isCategoryBypassed() const { return isEnable ? !flag.getToggleState() : flag.getToggleState(); }

    void setCategoryBypassed(bool bypassed) {
        flag.setToggleState(isEnable ? !bypassed : bypassed, juce::sendNotification);
    }

    // 見出しの開閉
    void setCategoryOpen(bool open) { cat.setDetailVisible(open); }

    void setupComponent(juce::Component& parent, const juce::String& code, int& tabOrder, const juce::String& flagKey, const juce::String& flagText, bool isEnable = false);

    // 束縛先を丸ごと差し替える。TARGET で指し先を切り替えるときに使う。
    void rebind(const juce::String& code);
    void layoutComponent(juce::Rectangle<int>& rect);
    void layoutComponentRow(juce::Rectangle<int>& rect);
    void setupGraph(std::function<void()> repaintGraph);

    // 札 (Bypass / Enable) が切り替わったときに呼ぶものを足す
    void watchFlag(std::function<void()> fn) { flag.watchToggle(std::move(fn)); }

    // Curve を持たないプラグインは graph だけを渡す。
    void updateGraph(GuiEnvelopeGraph& graph, CurveCore* p_curveCore = nullptr, bool isCurveMode = false, int posIdx = 0);

    const Spec& getSpec() const { return spec; }

    // PARAM ENV[256] の絵を、つまみを通さずにパラメータと表 (TARGET の組) から描く。
    // 鳴っている位置の縦線も付ける (SETTINGS で入れているとき)。オペレーターの枠は
    // TARGET で選んでいないものも描くので、部品を通さずにここから描く。
    // code はチャンネルかオペレーター・パッドの頭 (OPNA / OPNA_OP0)
    static void drawParamGraph(GuiEnvelopeGraph& graph, const GuiContext& ctx, const Spec& spec, const juce::String& code);
    void setEnabled(bool enabled);

    // 外から止められているか (鳴っていないオペレーターなど)。setEnabled で入る。
    bool outerEnabled = true;

    // 札 (Bypass / Enable) が効いていないあいだは、札のほかをすべて止める。
    void applyActive();

    void importParams();
    void applyParamsFile(const juce::File& file);
    void exportParams();
    void writeParamsFile(const juce::File& file);

    // 3.0.0 より前の、行の並びで書いたファイル ([11] の形)
    void setImportingParams(juce::StringArray& lines, int& index);

    // 3.0.0 より前のチャンネルのファイルは、6 段の行のすぐ後に [11] の行が続く。
    // 両方を読み進め、6 段だけが使われていたら 6 段を、そうでなければ [11] を写す。
    void setImportingParamsWithSixStep(juce::StringArray& lines, int& index);

    // 名前で受け渡す。key の中身が無ければ、3.6.3 までの [11] の鍵
    // (key の "256" を "11" にしたもの) を読み、[256] へ写す。
    void readParams(const Io::ParamReader& reader, const juce::String& key);
    void writeParams(Io::ParamWriter& writer, const juce::String& key);
    juce::String getExportedParams();

private:
    const Spec spec;

    bool isEnable = false;
    juce::Font labelFont = juce::Font(juce::FontOptions(12.0f));

    GuiCategoryLabel cat;
    GuiToggleButton flag; // Bypass or Enable
    NormalSeparator flagSeparator;

    // PARAM ENV の指し先
    GuiComboBox targetBox;
    NormalSeparator targetSeparator;
    GuiSlider steps;
    NormalSeparator stepsSeparator;

    // 段ごとのレベルを斜めに繋がず、その段のあいだ保ち続ける。
    GuiToggleButton keep;
    GuiToggleButton strictRate;
    GuiToggleButton startNow;
    GuiToggleButton tickSync;
    NormalSeparator keepSeparator;
    GuiToggleButton loop;

    // Original Mode (LOOP.TO / LOOP.CNT) か Rich Mode (ループの組) か
    GuiComboBox loopMode;
    GuiSlider loopTo;
    GuiSlider loopCount;

    // Rich Mode のループの組。表に持つ
    GuiComponentStepLoops loops;
    NormalSeparator loopSeparator;

    GuiSlider rateTarget;
    GuiComponentNudgeSliderFloat rate;
    // RATE を動かすボタン。±0.001〜±1.0 と、0.001 / 0.01 / 0.1 / 1.0 を直に置くもの。
    // RATE の下限は 0.001 なので、「0」ではなく「0.001」を置く。
    GuiComponentValueButtons rateNudge;
    // R.TARGET で選んだ段の進め方 (TIME / RATE)・変化量・1 刻みの時間 (秒と音符)
    GuiComboBox rateMode;
    GuiSlider delta;
    GuiComponentValueButtons deltaBtns;
    GuiSlider tick;
    GuiComponentValueButtons tickBtns;
    GuiComboBox tickNote;
    GuiStepValues rateValues;
    NormalSeparator rateSeparator;

    GuiSlider levelTarget;
    GuiComponentNudgeSliderFloat level;

    // 値を少しずつ動かすボタン。Amp は音量の、Pitch は音程の刻み
    GuiComponentSsgSwButtons ampBtns;
    GuiComponentPitchButtons pitchBtns;

    // DUTY RATIO ENV は MODE で選べるデューティ比を直に置き、PARAM ENV は指し先の刻みで動かす
    GuiComponentValueButtons valueBtns;
    GuiStepValues levelValues;

    NormalSeparator releaseSeparator;
    GuiSlider releaseRate;
    GuiSlider releaseLevel;

    // RR / LR を動かすボタン。RR は RATE と、LR は値 (LEVEL など) と同じ並び
    GuiComponentValueButtons releaseRateBtns;
    GuiComponentValueButtons releaseLevelBtns;

    // リリースの進め方 (表の releaseStep)
    GuiComboBox releaseMode;
    GuiSlider releaseDelta;
    GuiSlider releaseTick;
    GuiComboBox releaseTickNote;

    NormalSeparator endLevelSeparator;
    GuiToggleButton endLevelEnable;
    GuiSlider endLevel;

    // LEVEL / LR / ENDL を決まった刻みへ丸める (Amp)。
    // 3 つのつまみへ聞き手を付けるので、つまみより後に置く (先に壊れて外す側になる)。
    // 前に置いていたら、壊すときに先に消えたつまみから聞き手を外しに行って落ちていた。
    GuiComponentStepSnap levelSteps;

    // パターン (4.5.0)。区分の一番下に置く
    GuiComponentPattern patternParts;

    // まとまりを出し入れするボタン (4.5.0)
    GuiShowHideButton switchesToggle;  // KEEP・STRICT R・START NOW・T SYNC
    GuiShowHideButton loopToggle;      // LOOP からループの一覧まで
    GuiShowHideButton rateToggle;      // R.TARGET からレートの一覧まで
    GuiShowHideButton levelToggle;     // L.TARGET からレベルの一覧まで
    GuiShowHideButton rrToggle;        // RR から RR NOTE まで
    GuiShowHideButton endlToggle;      // Use Endl・ENDL

    juce::String paramCode;
    juce::String m_flagKey;

    std::function<void()> repaintGraph;

    // applyLoopValues の入れ子呼び出しを弾くための印
    bool isApplyingLoopValues = false;

    // 表を書き換えているところ。値のつまみの知らせを表へ返さないための印
    bool isLoadingValue = false;

    // 表はパラメータでないので、プリセットの読み込み・初期化・貼り付けで
    // 変わっても知らせが来ない。版を見張って、変わったら映し直す。
    std::uint32_t seenVersion = 0;
    void timerCallback() override;
    void markSeen();

    bool isAmp() const { return spec.kind == Spec::Kind::Amp; }
    bool isPitch() const { return spec.kind == Spec::Kind::Pitch; }
    bool isDuty() const { return spec.kind == Spec::Kind::Duty; }
    bool isPeak() const { return spec.kind == Spec::Kind::Peak; }
    bool isAlg() const { return spec.kind == Spec::Kind::Alg; }
    bool isParam() const { return spec.kind == Spec::Kind::Param; }

    // 値を置く・足すボタン (valueBtns) を使うもの
    bool usesValueButtons() const { return isDuty() || isAlg() || isParam(); }

    // ---- PARAM ENV
    // いま指しているパラメータ。無ければ nullptr
    juce::RangedAudioParameter* targetParam() const;

    // 指し先の 1 刻み (0〜1 の値で)。整数や選択肢は 1 つぶん、実数は 0.001
    double paramInterval = 0.001;

    // 値のつまみ・LR・ENDL・帯を、指し先のパラメータの書き方にする
    void applyTargetDisplay();

    // つまみ 1 つを指し先の書き方にする (束ね直すと元に戻るので、そのたびに掛け直す)
    void applyTargetText(GuiSlider& slider);

    // TL ENV のファイル (4.2.x まで) を読む。TARGET を TL にして値を 0〜1 にする
    void readLegacyTl(const Io::ParamReader& r);

    // LEVEL・LR・ENDL を決まった刻みへ丸める STEPS を持つもの
    // DUTY / PEAK RATIO ENVELOPE にもある (4.3.0。範囲に対する 1/10・1/4・1/5・1/8・1/16)
    bool hasLevelSteps() const { return isAmp() || isDuty() || isPeak(); }

    // KEEP の札を持つもの (ALG ENV は常に KEEP)
    bool hasKeep() const { return spec.keep.isNotEmpty(); }
    bool hasStrictRate() const { return spec.strictRate.isNotEmpty(); }
    bool hasStartNow() const { return spec.startNow.isNotEmpty(); }
    bool hasTickSync() const { return spec.tickSync.isNotEmpty(); }

    // 頭のトグルの並び (KEEP / STRICT R / START NOW / T SYNC) のどれかを持つか
    bool hasHeadToggles() const { return hasKeep() || hasStrictRate() || hasStartNow() || hasTickSync(); }

    // ---- 段の進め方 (4.3.0)
    // 段 (1〜256) かリリース (StepTable::releaseStep) の進め方
    StepRate::Step rateStepAt(int step) const;
    void setRateStepAt(int step, const StepRate::Step& value);

    // R.TARGET の段 (とリリース) の進め方を、つまみへ映す
    void loadRateStep();

    // 進め方のつまみが動いた。release ならリリースのもの
    void onRateStepChanged(bool release);

    // DELTA の範囲 (値の幅) と書き方。PARAM ENV は 0〜1 で、指し先の 1 刻み
    void setDeltaRange();
    std::vector<GuiComponentValueButtons::Entry> deltaButtonEntries() const;
    static std::vector<GuiComponentValueButtons::Entry> tickButtonEntries();
    bool isTickSync() const { return hasTickSync() && tickSync.getToggleState(); }

    // 段の進め方をパラメータファイルへ出し入れする
    void readRateSteps(const Io::ParamReader& r);
    void writeRateSteps(Io::ParamWriter& w) const;

    // 0〜1 の値を少しずつ動かすボタン (ampBtns) を使うもの
    bool usesUnitButtons() const { return spec.kind == Spec::Kind::Amp || spec.kind == Spec::Kind::Peak; }

    StepTable* table() const;
    int stepCount() const { return juce::jlimit(1, StepTable::size, (int)steps.getValue()); }

    bool isRich() const { return loopMode.getSelectedItemIndex() == StepLoop::Rich; }

    // 帯 (R と L) とループの一覧の行数の合計。区分の高さはこれで決まる
    int stripRowCount() const { return rateValues.getRowCount() + levelValues.getRowCount() + (isRich() ? loops.getRowCount() : 0); }

    // 最後に並べたときの帯の行数。0 はまだ並べていない
    int laidOutRows = 0;

    // 最後に並べたときの LOOP MODE。Original と Rich で並ぶつまみが違う
    bool laidOutRich = false;

    // 帯の行数か LOOP MODE が、最後に並べたときと変わっていれば並べ直してもらう
    void relayoutIfNeeded();

    void applyLoopMode();

    void applyLoopValues(bool enabled);
    void applyStepCount();
    void rebindRate();
    void rebindLevel();
    void refreshStepValues();

    // PARAM ENV の値の組 (いまの TARGET の値)。PARAM ENV でなければ -1
    int levelSet() const;

    // 値。slot の 0 は開始の値 (STL)、1〜256 は段、StepTable::setLr / setEndl は LR / ENDL
    // (この 2 つは PARAM ENV だけ)。PARAM ENV は TARGET の組から、ほかは STL がパラメータ、段が表
    float levelAt(int slot) const;
    void setLevelAt(int slot, float value);
    float levelDefault() const;

    // PARAM ENV の LR / ENDL のつまみへ、TARGET の組の値を映す
    void loadSetLevels();

    // LR / ENDL のつまみが動いた。PARAM ENV なら TARGET の組へ書く
    void onSetLevelChanged(GuiSlider& slider, int slot);

    // LR / ENDL へ値を置く (ファイルを読むとき)。PARAM ENV は組へ直に書く
    void putSetLevel(GuiSlider& slider, int slot, float value);
    void onRateChanged();
    void onLevelChanged();
    void changed();

    void setLevelRange();
    std::vector<GuiComponentValueButtons::Entry> valueButtonEntries() const;
    static std::vector<GuiComponentValueButtons::Entry> rateButtonEntries();
    std::vector<GuiComponentValueButtons::Entry> releaseLevelEntries() const;

    // LR にボタンを置くか (ALG ENV は置かない)
    bool hasReleaseLevelButtons() const { return spec.kind != Spec::Kind::Alg; }
    // levelScale は値 (STL・段の L・LR・ENDL) に掛ける数 (TL ENV を読むとき)
    void readValues(const Io::ParamReader& r, float levelScale = 1.0f);
    void readSixStepValues(const Io::ParamReader& r);
    void setImportingSixStepParams(juce::StringArray& lines, int& index);
    bool isActiveIn(const Io::ParamReader& r) const;
    void writeValues(Io::ParamWriter& w);
};
