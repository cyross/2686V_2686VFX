#pragma once

#include <array>
#include <atomic>
#include <deque>
#include <functional>
#include <memory>
#include <vector>

#include <JuceHeader.h>

#include "../GenWave/GenWavePlayer.h"
#include "../GenWave/GenWaveRender.h"
#include "../Loading/GuiLoading.h"
#include "../Wave3D/Wave3DRows.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiContext.h"

// ============================================================================
// パラメータ・波形ファイルのブラウザ
// ============================================================================
// パラメータファイルと波形ファイルを一覧して選ぶための画面。画面のほぼ全体を
// 覆うポップアップとして出し、外を押すと選ばずに閉じる。
//
// 行は juce の部品を並べず、直に描いている。フォルダによっては何百件にも
// なるため、1 行につき部品をいくつも作ると開くだけで重くなる。部品を置いて
// あるのは、文字を打ち込む欄と絞り込み、それにボタンだけ。
//
// 今いるフォルダの中身を出す。フォルダも行として並び、開けば中へ入れる。
// 一番上の「上へ」で親フォルダへ戻る。キーワードを打っている間だけは、
// 下のフォルダまで潜って探す。
//
// 波形プレビューは「生成波形のプレビュー」と同じ見せ方で、作った波形の上を
// 窓が動く。作るのは押したときだけで、作ったものはファイルへ貯めるので、
// 次に開いたときは作り直さない。プレビューの下には、行ごとに一時停止・
// コマ送り・縦の拡大率を置く (GenWavePlayer)。
//
// 4.4.1 から、作り方 (テンポ・小節・キーオン周期・音符長・キー) と見せ方 (生成周期・
// 表示倍率・FPS) を「フォルダ…」の行 (書き出すときは名前の行) の下の 1 行で選ぶ。
// 全フォルダ共通で、設定ファイルへ保存する。SETTINGS で自動生成を入れておくと、
// フォルダを開いたときにプレビューが揃っていなければ全部を作る。
//
// 4.5.0 から、同じ行の「描画」でパラメータファイルの行のプレビューを 2D・ウォーターフォール・
// 3D オシロから選べる (Wave3DRows)。波形ファイル・音声ファイルの止め絵は 2D のまま。
class GuiParamBrowser : public juce::Component, private juce::Timer
{
public:
    // --- 見た目の寸法 ---
    static constexpr int margin = 32;          // 画面の縁から空ける幅
    static constexpr int padding = 12;
    static constexpr int searchRowHeight = 26;
    static constexpr int pathRowHeight = 22;
    static constexpr int headerHeight = 26;

    // 検索の枠と、書き出す名前の札の内側に空ける幅
    static constexpr int frameInset = 5;

    // 行の中のプレビュー。波形の下に再生の操作を 1 段置く。
    static constexpr int rowPad = 4;
    static constexpr int playerGap = 3;

    // 行の高さのうち、波形の枠のほかのぶん (上下の余白と再生の操作)
    static constexpr int rowChrome = rowPad + playerGap + GenWavePlayer::height + rowPad;

    // 行の高さ (4.5.0)。変わるのは波形の枠の高さだけで、字・ボタン・再生の操作・区切り線は
    // 「中」のまま。選択肢は「狭-」「狭」「中」「広」「広+」で、「中」が 4.4 までの高さ
    static constexpr std::array<int, 5> rowHeightChoices{ 18 + rowChrome, 36 + rowChrome, 54 + rowChrome, 90 + rowChrome, 144 + rowChrome };
    static constexpr int rowHeightMedium = rowHeightChoices[2];
    static constexpr int rowHeightMin = rowHeightChoices[0];
    static constexpr int rowHeightMax = 400;
    static constexpr int rowHeightLabelWidth = 64;
    static constexpr int rowHeightBoxWidth = 80;
    static constexpr int rowHeightSliderWidth = 92;

    // ファイル名・フォルダ名の字の大きさ (4.5.0 で 13 から 1.2 倍にした)
    static constexpr float nameFontSize = 13.0f * 1.2f;

    // 今の行の高さと、その中の波形の枠の高さ
    int rowHeight() const { return m_rowHeight; }
    int previewHeight() const { return m_rowHeight - rowChrome; }

    // 行の高さを変える (範囲に丸める)。SETTINGS に残し、並びを描き直す
    void setRowHeight(int height);
    static constexpr int scrollBarWidth = 18;

    static constexpr int labelWidth = 160; // チャンネルラベル (4.5.0)
    static constexpr int categoryWidth = 110;
    static constexpr int formatWidth = 80;
    static constexpr int previewWidth = 220;
    static constexpr int actionWidth = 110;

    static constexpr int filterWidth = 150;
    static constexpr int folderButtonWidth = 110;
    static constexpr int newFolderButtonWidth = 120;
    static constexpr int deleteFolderButtonWidth = 120;
    static constexpr int homeButtonWidth = 120;
    // 「すべて停止」(■ / ▶) と「すべて先頭へ」(<<) は記号のボタン (4.4.1)
    static constexpr int playAllButtonWidth = 40;
    static constexpr int rewindAllButtonWidth = 40;
    static constexpr int bulkButtonWidth = 220;
    static constexpr int deleteButtonWidth = 130;
    static constexpr int saveButtonWidth = 110;
    static constexpr int nameLabelWidth = 64;

    // 名前の欄の右に添える拡張子の字の大きさと、欄とのあいだ
    static constexpr float extensionFontSize = 14.0f;
    static constexpr int extensionGap = 4;
    static constexpr int searchLabelWidth = 64;

    // 「検索」「名前」の見出しの字の大きさ
    static constexpr float labelFontSize = 15.0f;

    // 行の生成ボタンの高さ
    static constexpr int actionButtonHeight = 28;

    static constexpr int frameMs = 33;

    // 検索がこれより長引いたら、並びをローディング画面で覆う。すぐ終わる検索で、
    // 1 文字打つたびに覆いがちらつかないようにするための間
    static constexpr int searchLoadingDelayMs = 150;

    // 作り方・見せ方の行 (4.4.1)
    static constexpr int customRowHeight = 24;
    static constexpr int customItemGap = 4;
    static constexpr int customGroupGap = 14;
    static constexpr int dividerWidth = 2;
    static constexpr int separatorHeight = 2;

    // 横の区切り線の上下に空ける余裕
    static constexpr int separatorPad = 3;
    static constexpr int separatorGap = separatorPad * 2 + separatorHeight;

    // プレビューを持っておく行数。
    //
    // 1 件で 10 秒ぶん (16kHz なら 16 万点) を抱えるので、スクロールした
    // ぶんだけ溜めていくと、数百件のフォルダでメモリを使い切ってしまう。
    // 出した順に並べておき、あふれたものから捨てる。
    static constexpr int previewKeep = 64;

    // 並べ替えの向き。押すたびにこの順で回る。
    enum class Sort { none = 0, ascending = 1, descending = 2 };

    // 並べ替えできる列
    enum class Column { name = 0, category = 1, format = 2, label = 3 };

    // 読むために開くのか、書き出す先を決めるために開くのか
    enum class Mode { open = 0, save = 1 };

    // 何のファイルか。プレビューの作り方がそれぞれ違う。
    //
    //   param … チャンネルの設定。鳴らして 10 秒ぶんを作り、動かして見せる
    //   wave  … 波形そのもの。中身をそのまま線にする (止め絵)
    //   audio … 音声ファイル。上下の幅で形を出す (止め絵)
    enum class Kind { param = 0, wave = 1, audio = 2 };

    struct Item
    {
        juce::File file;
        juce::String name;      // 拡張子を落とした表示名
        juce::String category;  // 区分 (OPNA / OPM / 波形(WT) …)
        juce::String format;    // JSON / YAML / (無印)

        // チャンネルラベル (4.5.0)。ファイルを開いて読むので、出す行のぶんだけ用意する
        juce::String label;
        bool labelLoaded = false;

        // フォルダの行。isParent は一番上の「上へ」。
        bool isFolder = false;
        bool isParent = false;

        Kind kind = Kind::param;

        // param のときだけ使う。作って貯めてある 10 秒ぶん。
        GenWaveRender::Wave wave;
        bool hasWave = false;

        // wave の止め絵 (-1.0〜1.0 の折れ線)
        std::vector<float> points;

        // audio の止め絵 (区間ごとの最小値と最大値)
        std::vector<float> mins;
        std::vector<float> maxs;

        // 一時停止・コマ送り・縦の拡大率。行ごとに持つ。
        GenWavePlayer player;

        // 描画を 3D にしたときの段 (4.5.0)。wave を入れ替えたら捨てる
        mutable Wave3DRows rows3d;

        // プレビューを用意したかどうか。開いた時点で全部を用意すると、
        // 件数が多いフォルダで待たされる。出す行のぶんだけ用意する。
        bool previewLoaded = false;
    };

    // 開くときの注文。増えてきたのでまとめてある。
    struct Request
    {
        juce::File root;

        // 呼んだ側が扱える区分の名前。空なら制限なし。
        juce::StringArray allowed;

        Mode mode = Mode::open;

        // 書き出すときの初期の名前と、付ける拡張子 (".wt" など)
        juce::String defaultName;
        juce::String extension;

        // 名前にこれが入っていないものは選べない。
        //
        // CURVE のように、同じ区分の中で置き場所と対象ごとに中身が違う
        // ものがある。区分だけでは取り違えるので、名前でも縛れるように
        // してある。空なら縛らない。
        juce::String nameMustContain;

        // これより上のフォルダへは行かせない。空なら縛らない。
        //
        // パラメータやプリセットは、このプラグインの置き場の中でしか
        // 意味を持たない。外へ出られると、選べないファイルばかりの
        // フォルダを延々と辿ることになる。音の素材 (wav) だけは、
        // どこから持ってきても構わないので縛らない。
        juce::File limit;

        // 「初期フォルダ」で戻る先。設定で決めてある置き場。
        // 空なら、開いたときのフォルダへ戻る。
        juce::File home;

        std::function<void(const juce::File&)> onChoose;
    };

    explicit GuiParamBrowser(const GuiContext& context);
    ~GuiParamBrowser() override;

    // フォルダを開いたときに自動で作るか (SETTINGS で入れていて、プレビューが 1 件でも
    // 欠けていれば作る。一部だけ出来ていても全部を作り直す)
    bool needsAutoGenerate() const;

    bool isBusy() const { return m_busy; }

    // キーワードで下のフォルダまで探している途中か (4.5.0 で裏のスレッドへ移した)
    bool isSearching() const { return m_searching; }

    void open(juce::Component& parent, const Request& request);
    void close();

    // フォルダを移ったときに呼ばれる。呼んだ側が次に開くときの根を
    // 覚えておくために使う。
    std::function<void(const juce::File&)> onRootChanged;

    // ファイル名から区分を読む。扱えないファイルなら空を返す。
    static juce::String categoryOf(const juce::File& file);

    // ファイル名から形式を読む (JSON / YAML / 無印)
    static juce::String formatOf(const juce::File& file);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    // ショートカットキー。
    //
    // 部品ごとに焦点を持ち合うので、キーはエディタの keyPressed から
    // 回してもらう。ここで受け取ったら true を返す。
    bool handleShortcut(const juce::KeyPress& key);
private:
    GuiContext ctx;

    juce::TextEditor keyword;
    juce::ComboBox categoryFilter;
    GuiComboSkin categoryFilterSkin{ categoryFilter };
    juce::ComboBox formatFilter;
    GuiComboSkin formatFilterSkin{ formatFilter };
    juce::TextButton folderBtn;
    juce::TextButton newFolderBtn;
    juce::TextButton deleteFolderBtn;
    juce::TextButton homeBtn;

    // 一覧のプレビューをまとめて止める・動かす。周期の切り替えの左に置く。
    juce::TextButton playAllBtn;
    juce::TextButton rewindAllBtn;
    juce::TextButton bulkGenerateBtn;
    juce::TextButton bulkDeleteBtn;

    // 書き出す先を決めるときだけ出す
    juce::TextEditor nameEditor;
    juce::TextButton saveBtn;

    // ---- 作り方・見せ方の行 (4.4.1)。値はプロセッサ (browserBpm など) が持つ
    juce::Label tempoLabel;
    juce::Slider tempoSlider;
    GuiSliderSkin tempoSliderSkin{ tempoSlider };
    GuiSwitchToggle followDawToggle;

    juce::Label barsLabel;
    juce::ComboBox barsBox;
    GuiComboSkin barsBoxSkin{ barsBox };

    struct NoteControls
    {
        juce::Label label;
        juce::ComboBox division;
        GuiComboSkin divisionSkin{ division };
        GuiSwitchToggle triplet;
        GuiSwitchToggle dotted;
    };

    NoteControls intervalControls;
    NoteControls lengthControls;

    juce::Label keyLabel;
    juce::Slider keySlider;
    GuiSliderSkin keySliderSkin{ keySlider };

    juce::Label cyclesLabel;
    juce::ComboBox cyclesBox;
    GuiComboSkin cyclesBoxSkin{ cyclesBox };

    juce::Label zoomLabel;
    juce::ComboBox zoomBox;
    GuiComboSkin zoomBoxSkin{ zoomBox };

    juce::Label fpsLabel;
    juce::ComboBox fpsBox;
    GuiComboSkin fpsBoxSkin{ fpsBox };

    // 描画 (2D / ウォーターフォール / 3D オシロ。4.5.0)
    juce::Label drawStyleLabel;
    juce::ComboBox drawStyleBox;
    GuiComboSkin drawStyleBoxSkin{ drawStyleBox };

    // 行の高さ (4.5.0)。選択肢と、数値の入力
    juce::Label rowHeightLabel;
    juce::ComboBox rowHeightBox;
    GuiComboSkin rowHeightBoxSkin{ rowHeightBox };
    juce::Slider rowHeightSlider;
    GuiSliderSkin rowHeightSliderSkin{ rowHeightSlider };

    // 3D の段を作る道具 (行で使い回す)
    Wave3DRowMaker m_rowMaker;

    // 区分のあいだの縦線 (resized で決める)
    std::vector<juce::Rectangle<int>> m_dividers;

    std::function<void(const juce::File&)> m_onChoose;

    juce::File m_root;
    juce::File m_limit;
    juce::File m_home;
    juce::StringArray m_allowed;
    Mode m_mode = Mode::open;
    juce::String m_extension;
    juce::String m_nameMustContain;

    std::vector<Item> m_items;      // 集めたもの全部
    std::vector<int> m_view;        // 絞り込みと並べ替えの結果 (m_items の番号)

    int m_selected = -1;            // m_view の中の位置
    int m_scroll = 0;               // 一番上に出ている行
    int m_rowHeight = rowHeightMedium; // 行の高さ (4.5.0)

    Column m_sortColumn = Column::name;
    Sort m_sort = Sort::ascending;

    // 「すべて停止」を押したあとか。フォルダを移っても、新しく並んだ行を
    // 止めた状態で出すために覚えておく。
    bool m_allPaused = false;

    // スクロールバーのつまみを引っぱっているか。m_thumbGrab はつまみの頭から
    // 押した位置までの距離で、引っぱっている間つまみがずれないようにする。
    bool m_scrollDragging = false;
    int m_thumbGrab = 0;

    // シークバーを引っぱっている行 (m_view の中の位置)。-1 なら引っぱっていない。
    int m_dragView = -1;

    // 一括生成の途中経過
    std::vector<int> m_queue;
    size_t m_queueAt = 0;
    juce::MemoryBlock m_savedState;

    // 作り始める前のパラメータの値 (0〜1)。getParameters() の順
    std::vector<float> m_savedValues;

    // 作り始める前の状態を控える・パラメータの値だけを控えへ戻す
    void saveState();
    void restoreValues();
    bool m_busy = false;

    // 生成の通し番号。終える (やめる) たびに進める。裏の計算が終わって戻ってきたとき、
    // 番号が違えば、もう閉じた・別の並びになった生成のものなので捨てる
    int m_generateId = 0;

    // 生成過程プレビューを止めているか (stagePreviewHold を 1 つ上げているか)
    bool m_holdsStagePreview = false;

    // 作っているあいだ、生成過程プレビューを止める・止めるのをやめる。二重には数えない
    void holdStagePreview(bool hold);
    bool m_cancelled = false;

    juce::ThreadPool m_pool{ 1 };

    // --- 検索 (4.5.0) ---
    // 下のフォルダまで潜るのは時間が掛かるので、裏のスレッドで探す。プレビュー作りと
    // 待ち合わせないよう、スレッドは分けてある。
    juce::ThreadPool m_searchPool{ 1 };

    // 探している途中のものを止める印。探し直すたびに新しいものへ替える
    std::shared_ptr<std::atomic<bool>> m_searchCancel;
    bool m_searching = false;
    juce::uint32 m_searchStartMs = 0;

    // 集め終えたら区分の選択肢を作り直し、自動生成も見るか (フォルダを移ったとき)
    bool m_folderChanged = false;

    // プレビューを作っている途中に集め直しを頼まれたか。作り終えてから集め直す
    bool m_refreshPending = false;

    GuiLoading m_searchLoading;

    std::unique_ptr<juce::FileChooser> m_fileChooser;

    // プレビューを持っている行 (m_items の番号)。出した順に積む。
    std::deque<int> m_previewOrder;

    // --- 区画 ---
    juce::Rectangle<int> panelArea() const;
    juce::Rectangle<int> innerArea() const;
    int topRowsHeight() const;
    int frameRowHeight() const { return searchRowHeight + frameInset * 2; }
    juce::Rectangle<int> searchFrameArea() const;
    juce::Rectangle<int> buttonRowArea() const;
    juce::Rectangle<int> saveFrameArea() const;
    juce::Rectangle<int> customRowArea() const;
    juce::Rectangle<int> pathArea() const;
    juce::Rectangle<int> listArea() const;
    juce::Rectangle<int> headerArea() const;
    juce::Rectangle<int> rowArea(int viewIndex) const;
    juce::Rectangle<int> columnArea(juce::Rectangle<int> row, Column column) const;
    juce::Rectangle<int> previewArea(juce::Rectangle<int> row) const;
    juce::Rectangle<int> waveBox(juce::Rectangle<int> row) const;
    juce::Rectangle<int> playerBox(juce::Rectangle<int> row) const;
    juce::Rectangle<int> actionArea(juce::Rectangle<int> row) const;

    int visibleRows() const;

    // スクロールバーの溝と、つまみ。一覧が収まっているときつまみは空。
    juce::Rectangle<int> scrollTrack() const;
    juce::Rectangle<int> scrollThumb() const;
    void scrollToThumbTop(int thumbTop);

    // その位置にある行 (m_view の中の位置)。無ければ -1。
    int viewIndexAt(juce::Point<int> at) const;

    // 行のプレビューの時間の軸。作ってある 10 秒ぶんが無ければ nullptr。
    const GenWaveRender::Wave* timelineOf(const Item& item) const;

    // --- 中身 ---
    // 集め直して並べ直す。キーワードがあるときは裏で探し、終わってから並べる。
    // folderChanged はフォルダを移った (開いた) とき
    void refresh(bool folderChanged);
    void finishRefresh();
    void startSearch();
    void cancelSearch();
    juce::Rectangle<int> searchLoadingArea() const;

    // 今いるフォルダの中身を集める (下へは潜らない)
    void collect();

    // ファイルを集める。裏のスレッドからも呼ぶので、画面やプロセッサには触らない。
    // audioExtensions は読める音声の拡張子 (".wav" など)
    static void collectFiles(const juce::File& root, bool deep, const juce::StringArray& audioExtensions,
        const std::atomic<bool>* cancelled, std::vector<Item>& items);
    juce::StringArray audioExtensions() const;

    // 集めた行へ、今の見せ方 (表示倍率・FPS・停止) を当てる
    void startPlayers();
    void rebuildView();
    void refillCategoryFilter();
    void loadPreview(int itemIndex);
    static void loadLabel(Item& item);
    void dropOldPreviews();
    void loadWavePoints(Item& item);
    void loadAudioShape(Item& item);

    bool isAllowed(const Item& item) const;

    // そのフォルダへ移ってよいか (m_limit の中かどうか)
    bool canGoTo(const juce::File& dir) const;

    void goTo(const juce::File& dir);
    void chooseAt(int viewIndex);

    // 書き出すとき、行のファイル名を名前の欄へ写す
    void copyNameFrom(const Item& item);
    void toggleSort(Column column);

    void chooseRoot();
    void createFolder();
    void deleteSelectedFolder();
    void goHome();
    void toggleAllPlayback();
    void rewindAllPlayback();
    void updatePlayAllText();
    void commitSave();

    // 名前の欄の字から、書き出しの拡張子 (.ccolor.json など) を外す。
    // 一覧から選んだ名前には拡張子が付いているので、そのまま足すと
    // 「abc.ccolor.ccolor.json」のように二重になる。形式が違う
    // (.yaml を選んで .json で書く) ときも外す。
    juce::String withoutSaveExtension(const juce::String& name) const;
    int extensionWidth() const;

    void startBulkGenerate();

    // targets (m_items の番号) を順に作る
    void startGenerate(const std::vector<int>& targets);

    // フォルダを開いたとき。自動生成が入っていて、欠けていれば全部を作る
    void autoGenerateIfNeeded();

    // ---- 作り方・見せ方の行
    void setupCustomControls();
    void setupNoteControls(NoteControls& c, const juce::String& title, int& division, bool& triplet, bool& dotted);
    void syncCustomFromHost();
    void applyCustomColours();
    void layoutCustomRow();

    // 作り方を変えた。貯めてあるものは作り方ごとに別なので、読み直す
    void patternChanged();

    // 見せ方 (表示倍率・FPS) を行の再生の操作へ当てる。FPS を変えたときは頭から数え直す
    void applyPlayerSettings(Item& item, double nowMs, bool fpsChanged);
    void applyPlayerSettingsToAll(bool fpsChanged);

    // 今の作り方の符号 (貯めておくファイルの名前に付ける)
    juce::String currentPatternKey() const;
    juce::File cacheFileOf(const Item& item) const;
    void generateNext();
    void finishBulk();
    void deleteAllPreviews();
    void generateOne(int itemIndex);

    // --- 描く ---
    void drawPath(juce::Graphics& g);
    void drawSearchFrame(juce::Graphics& g);
    void drawSaveFrame(juce::Graphics& g);
    void drawHeader(juce::Graphics& g);
    void drawRows(juce::Graphics& g);
    void drawRow(juce::Graphics& g, int viewIndex);
    void drawWave(juce::Graphics& g, juce::Rectangle<int> area, const Item& item);
    void drawStill(juce::Graphics& g, juce::Rectangle<int> area, const Item& item);
    void drawScrollBar(juce::Graphics& g);

    void timerCallback() override;
};
