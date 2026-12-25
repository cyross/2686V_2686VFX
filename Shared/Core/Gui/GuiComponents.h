#pragma once

#include <JuceHeader.h>
#include <array>
#include <functional>
#include <span>
#include <vector>
#include <set>
#include <atomic>

#include "./GuiColor.h"
#include "./GuiStructs.h"
#include "./GuiContext.h"
#include "./GuiValues.h"
#include "./GuiText.h"
#include "./GuiChecklistMenu.h"


using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

// カテゴリ見出しから広げた共通の角の丸み。
// 見出し・板・帯・ボタンで同じ値を使うことで、部品が同じ仲間に見えるようにする。
inline constexpr float guiCornerRadius = 3.0f;

// ============================================================================
// 影
// ============================================================================
// 面を持つ部品の右下へ落とす。
//
// juce::DropShadow は描くたびに画像を作ってぼかすため、ドラッグ中に何度も
// 描き直す部品では割に合わない。ここでは輪郭を少しずつ広げながら薄く重ねて、
// 画像を作らずに柔らかい縁を出している。
//
// 部品は自分の領域の外へ描けないので、本体を右下ぶんだけ内側へ寄せて
// 場所を空ける。レイアウトの寸法は変えずに済む。
namespace GuiShadow
{
    inline constexpr float offsetX = 2.0f;
    inline constexpr float offsetY = 2.0f;

    // ぼかしの層数。多いほど柔らかいが、そのぶん外へはみ出す。
    inline constexpr int layers = 2;

    // 本体を描く領域。影のぶんだけ右下を空ける。
    inline juce::Rectangle<float> reserve(juce::Rectangle<float> bounds)
    {
        return bounds.withTrimmedRight(offsetX).withTrimmedBottom(offsetY);
    }

    inline void drawRounded(juce::Graphics& g, juce::Rectangle<float> face, float cornerRadius)
    {
        auto shape = face.translated(offsetX, offsetY);

        // 外へ広げるほど重なりが減り、縁が自然に薄くなる
        for (int i = layers; i >= 1; --i)
        {
            float grow = (float)i - 1.0f;

            g.setColour(GuiColor::Palette::ShadowGray.get().withMultipliedAlpha(1.0f / (float)layers));
            g.fillRoundedRectangle(shape.expanded(grow), cornerRadius + grow);
        }
    }
}

class ColoredGroupComponent : public juce::GroupComponent
{
    juce::Colour backgroundColor = GuiColor::Group::Bg;

    // 見出しの帯を休んでいる色 (灰) で描くか
    bool titleIdle = false;
public:
    // 見出しの寸法。JUCE の既定描画と同じ場所へ収まるようにしてあるので、
    // 各タブが確保している上部の余白はそのままでよい。
    static inline constexpr float titleHeight = 16.0f;
    static inline constexpr float titleFontHeight = 13.0f;
    static inline constexpr float titlePaddingX = 6.0f;
    static inline constexpr float titleInsetX = 8.0f;

    // 枠の上辺は見出しの中ほどを通す。角の丸みはカテゴリ見出しに合わせる。
    static inline constexpr float frameInset = 3.0f;
    static inline constexpr float cornerRadius = 5.0f;
    static inline constexpr float titleCornerRadius = 3.0f;

    void setBackgroundColor(juce::Colour c);

    // 見出しの帯を灰にする。中身が動いていないことを見せるときに使う。
    void setTitleIdle(bool idle);
    bool isTitleIdle() const { return titleIdle; }

    // ---------------- 幅の畳み (4.3.0) ----------------
    // 見出しを押すと、枠の幅を foldedWidth まで縮める。もう一度押すと戻る。
    // 畳んでいるあいだ、見出しは灰の帯にして縦に書く。中身は隠れてよい。
    // 状態を覚えて並べ直すのは GuiGroupFolds (GuiGroupFolds.h) の役目。
    static inline constexpr int foldedWidth = 30;

    // 見出しを押して畳めるようにする
    void setFoldable(bool foldable);
    bool isFoldable() const { return foldable; }

    void setFolded(bool folded);
    bool isFolded() const { return folded; }

    // 列の幅。畳んでいれば foldedWidth、開いていれば openWidth
    int columnWidth(int openWidth) const { return folded ? foldedWidth : openWidth; }

    // 見出しが押されたとき。畳むかどうかは受け取った側が決める
    std::function<void()> onTitleClick;

    // ---------------- 非表示 (4.5.0) ----------------
    // 見出しを右クリックしたとき。何を出すかは受け取った側が決める。GuiScrollGroup は
    // 区分の開閉のチェックリストを出し、畳める枠 (GuiGroupFolds) はその上に
    // 「グループを非表示」を足す
    std::function<void()> onTitleMenu;

    // 枠を丸ごと隠すか。並べる側 (タブ) がこれを見て、列ごと出さない。
    // 状態を覚えるのは GuiGroupFolds
    void setGroupHidden(bool hidden) { groupHidden = hidden; }
    bool isGroupHidden() const { return groupHidden; }

    void paint(juce::Graphics& g) override;
    bool hitTest(int x, int y) override;
    void mouseDown(const juce::MouseEvent& e) override;

    // 畳める見出しにマウスが乗ると、帯の色を変える
    void mouseEnter(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;

    bool isTitleHovered() const { return titleHovered; }

protected:
    // 畳み具合が変わったとき。中身を隠すのは派生の側
    virtual void foldedChanged() {}

private:
    bool foldable = false;
    bool folded = false;
    bool groupHidden = false;

    // 畳める見出しの上にマウスが乗っているか
    bool titleHovered = false;

    // 見出しの上にマウスが乗っているかを見直す。外へ出たときは nullopt
    void updateTitleHover(std::optional<juce::Point<float>> position);

    // 見出しの帯の場所。開いていれば左上に横向き、畳んでいれば上から縦向き
    juce::Rectangle<float> titleChipBounds() const;

    // 見出しの帯だけを描き直す (色が変わるだけのとき。枠の中の部品まで描き直さない)
    void repaintTitle();

    // 見出しの文字の幅。hitTest はマウスが動くたびに呼ばれるので、文字が変わったときだけ測る
    mutable juce::String measuredTitle;
    mutable float measuredTitleWidth = 0.0f;
};

// ============================================================================
// 部品にマウスが乗ったか乗らなくなったかを見て、描き直す (4.3.0)
// ============================================================================
// 子を持つ部品 (値の枠を持つスライダー、中に字の欄を持つテキストエディタ) は、
// 子へ乗ったときに親の mouseExit が来る。子の出入りもまとめて受けて、
// 部品の丸ごとを描き直す。乗っているかどうかは描くときに isMouseOver(true) で見る。
class GuiHoverWatch : private juce::MouseListener
{
public:
    explicit GuiHoverWatch(juce::Component& target) : owner(target) { owner.addMouseListener(this, true); }
    ~GuiHoverWatch() override { owner.removeMouseListener(this); }

private:
    juce::Component& owner;

    void mouseEnter(const juce::MouseEvent&) override { owner.repaint(); }
    void mouseExit(const juce::MouseEvent&) override { owner.repaint(); }

    JUCE_DECLARE_NON_COPYABLE(GuiHoverWatch)
};

class GuiWaveformPreview : public juce::Component
{
public:
    juce::Colour bgColor;
    juce::Colour lineColor;
    juce::Colour borderColor;
    juce::Colour axisColor;

    // 加工前の線の色。エフェクトのプラグインで、加工前と加工後を
    // 重ねて見せるときに使う。
    juce::Colour dryColor = GuiColor::Scope::Dry;

    // コンストラクタで色を受け取る
    GuiWaveformPreview(juce::Colour background, juce::Colour line, juce::Colour border = GuiColor::Scope::Border, juce::Colour axis = GuiColor::Scope::Axis);
    void pushBuffer(const float* data, int numSamples);

    // 加工前の波形。渡さなければ描かないので、音源のプラグインでは
    // 今までどおり 1 本だけになる。
    void pushDryBuffer(const float* data, int numSamples);

    void paint(juce::Graphics& g) override;

    // 縦の倍率 (4.4.0。0.1〜16 倍)。小さな音を大きく見たり、大きな音を枠へ収めたりする。
    // 1 倍以外のときは、右上に倍率を出す
    void setVerticalZoom(float zoom);
    float getVerticalZoom() const { return m_verticalZoom; }

    // 上でホイールを回したときに、新しい倍率を渡す。受ける側が値を決めて setVerticalZoom で返す
    // (L / M / R をそろえて動かすため)。入れなければホイールは親へ流す
    std::function<void(float)> onVerticalZoomWheel;

    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;
private:
    float m_verticalZoom = 1.0f;

    // 線を 1 本描く。加工前と加工後で太さと色だけを変える。
    void strokeWave(juce::Graphics& g, const std::vector<float>& buffer,
        juce::Colour colour, float thickness);

    std::vector<float> m_displayBuffer;
    std::vector<float> m_dryBuffer;

    // 加工前の側が前と変わったか。描き直しは加工後の側 (pushBuffer) から起こす
    bool m_dryChanged = false;
};

class GuiStateView : public juce::Component
{
public:
    bool state = false; // 初期化しないと最初の paint が不定値を読む
    juce::Colour trueColor;
    juce::Colour falseColor;
    juce::Colour borderColor;

    // コンストラクタで色を受け取る
    GuiStateView(juce::Colour tColor = juce::Colours::red.withAlpha(0.85f), juce::Colour fColor = juce::Colours::black.withAlpha(0.85f), juce::Colour bColor = GuiColor::PlayingState::Border);
    void updateState(bool state);
    void paint(juce::Graphics& g) override;
};

class GuiBaseComponent
{
protected:
    GuiContext ctx;
public:
    GuiBaseComponent(const GuiContext& context) : ctx(context) {}
};

class GuiGroup : public ColoredGroupComponent, public GuiBaseComponent
{
    juce::Colour borderColor = GuiColor::Group::Border;
    juce::Colour textColor = GuiColor::Group::Text;
public:
    GuiGroup(const GuiContext& context) : GuiBaseComponent(context) {}

    void setup(juce::Component& parent, const juce::String title);

    // 右クリックで、枠の中身の切り取り・コピー・貼り付け・初期化を出す
    // (ParamEdit::showGroupMenu)。FX の効果のように、見出しの代わりに枠で
    // まとめている区分のため。
    void mouseDown(const juce::MouseEvent& e) override;
};

// =======================================================
// スクロールバー付きのグループコンポーネント
// =======================================================
// カテゴリの中身に敷く板のうち、下端がまだ決まっていないものを閉じる。
// GuiCategoryLabel はこの下で定義されるので、ここでは前方宣言と関数だけ置く。
class GuiCategoryLabel;

// 各タブは中身の高さに末尾の余白を足してから欄の高さを決めるので、
// 最後の板はそのぶんを差し引いた位置で閉じる。
inline constexpr int categoryContentTrailingPadding = 20;

void closeCategoryBackdrops(juce::Component* parent, int bottom);

// ============================================================================
// ダイアログの見た目
// ============================================================================
// AlertWindow は JUCE が共有の LookAndFeel で描く。個々のウィンドウへ
// 色を設定しても、showMessageBoxAsync のように中でウィンドウを組み立てる
// ものには手が届かないので、共有の LookAndFeel 側へ入れる。
namespace GuiDialog
{
    // 起動時に 1 度だけ呼ぶ
    void applyTheme();

    // 自前で組み立てたダイアログのボタンを塗り分ける。
    // 決定と取り消しで色を変えるため、ウィンドウ単位で呼ぶ必要がある。
    void styleButtons(juce::AlertWindow& window);
}
class GuiScrollGroup : public ColoredGroupComponent, public GuiBaseComponent
{
    juce::Colour borderColor = GuiColor::Group::Border;
    juce::Colour textColor = GuiColor::Group::Text;

    juce::Rectangle<int> customViewportBounds;
public:
    // Viewport本体
    juce::Viewport viewport;

    // Viewportの中に入れてスクロールさせる、巨大なキャンバス
    juce::Component contentCanvas;

    GuiScrollGroup(const GuiContext& context) : GuiBaseComponent(context)
    {
        // Viewportの設定
        viewport.setScrollBarsShown(true, false); // 縦スクロールのみON, 横はOFF
        viewport.setOpaque(false);
        // スクロールバーを常に表示させ、常に幅を占有させる
        // (表示・非表示が切り替わるたびにレイアウト可能幅が変動し、中身が見切れるのを防ぐ)
        viewport.getVerticalScrollBar().setAutoHide(false);
        viewport.setScrollBarThickness(CoreGuiValue::ScrollBar::vertical);
        applyScrollBarColour();
        viewport.setViewedComponent(&contentCanvas, false); // キャンバスをセット(所有権は持たせない)

        // 区分の無いところを右クリックすると、区分の開閉のチェックリストを出す (4.5.0)
        contentCanvas.addMouseListener(&canvasClicks, false);

        // 見出しを右クリックしても、同じチェックリストを出す (4.5.0)
        onTitleMenu = [this] { showCategoryMenu(); };

        // 区分を閉じてキャンバスが縮むと、その下は送り台だけになる。送り台は既定では
        // 押下を受けず親へ抜けてしまうので、自分で受けて同じチェックリストを出す
        viewport.setInterceptsMouseClicks(true, true);
        viewport.addMouseListener(&canvasClicks, false);
    }

    ~GuiScrollGroup() override
    {
        viewport.removeMouseListener(&canvasClicks);
        contentCanvas.removeMouseListener(&canvasClicks);
    }

    // 枠の中の区分を並べ、押すと開閉するチェックリストを出す (4.5.0)。
    // 「すべての区分を開く」「すべての区分を閉じる」も並べる。区分が 1 つも無ければ出さない。
    // leading を渡すと、それをいちばん上に置き、区切り線の下へチェックリストを並べる
    // (見出しの右クリックの「グループを非表示」)。このときは区分が無くても leading だけ出す
    void showCategoryMenu(std::vector<GuiChecklistMenu::Action> leading = {});

    // キャンバスの上のこの点が、区分 (見出しと開いた中身) の外か
    bool isOutsideCategories(juce::Point<int> canvasPoint) const;

private:
    struct CanvasClicks : public juce::MouseListener
    {
        GuiScrollGroup& owner;

        explicit CanvasClicks(GuiScrollGroup& g) : owner(g) {}

        void mouseDown(const juce::MouseEvent& e) override
        {
            if (!e.mods.isPopupMenu()) return;

            // キャンバスより下の空いたところ (送り台そのもの) は、区分の外
            if (e.originalComponent == &owner.viewport) {
                owner.showCategoryMenu();
                return;
            }

            // キャンバスそのもの (部品の無いところ) を右クリックしたときだけ
            if (e.originalComponent != &owner.contentCanvas) return;

            if (!owner.isOutsideCategories(e.getPosition())) return;

            owner.showCategoryMenu();
        }
    };

    CanvasClicks canvasClicks{ *this };

public:

    // つまみの色は部品へ写すので、色が変わったら写し直す
    void applyScrollBarColour()
    {
        viewport.getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, GuiColor::ScrollBar::Thumb);
    }

    GuiColor::Refresher colourRefresher{ [this] { applyScrollBarColour(); } };

    void setup(juce::Component& parent, const juce::String title)
    {
        parent.addAndMakeVisible(*this);
        this->setText(title);
        this->setColour(juce::GroupComponent::textColourId, textColor);
        this->setColour(juce::GroupComponent::outlineColourId, borderColor);
        this->toBack();

        // 自身の内側にViewportを配置
        addAndMakeVisible(viewport);
    }

    // 外部からViewportの領域を指定できるようにする
    void setViewportCustomBounds(juce::Rectangle<int> bounds)
    {
        customViewportBounds = bounds;
        viewport.setBounds(customViewportBounds);
    }

    void resized() override
    {
        if (!customViewportBounds.isEmpty()) {
            viewport.setBounds(customViewportBounds);
        }
        else {
            auto bounds = getLocalBounds().reduced(4, 16);
            bounds.removeFromTop(10);
            viewport.setBounds(bounds);
        }
    }

    // レイアウトにもキャンバス幅にも使う「中身の幅」
    // スクロールバーの現在の表示状態に依存しないので、レイアウト結果が毎回同じになる
    int getContentWidth() const
    {
        return juce::jmax(0, viewport.getWidth() - viewport.getScrollBarThickness());
    }

    // 中身のキャンバスの「本当の高さ」をセットする関数
    // (これを呼ばないとスクロール範囲が設定されません)
    void setContentHeight(int totalHeight)
    {
        // 幅はViewportと同じにする（スクロールバーの幅を考慮）
        contentCanvas.setSize(getContentWidth(), totalHeight);

        // 欄の終わりなので、開きっぱなしのカテゴリ背景をここで閉じる。
        // 渡ってくる高さには末尾の余白が含まれているため、そのぶんを引く。
        closeCategoryBackdrops(&contentCanvas, totalHeight - categoryContentTrailingPadding);
    }

protected:
    // 畳んでいるあいだは中身ごと隠す。並べ方は開いているときのまま残す
    void foldedChanged() override { viewport.setVisible(!isFolded()); }
};

class GuiLabel : public juce::Label, public GuiBaseComponent
{
public:
    GuiLabel(const GuiContext& context) : GuiBaseComponent(context) {}
    // =======================================================
    // クリック時の処理を保持するコールバック
    // =======================================================

    std::function<void()> onClick = nullptr;

    // 地色。透明なら塗らない。
    juce::Colour bgColor = juce::Colours::transparentBlack;

    struct Config {
        juce::Component& parent;
        juce::String title;
        std::optional<juce::Font> font = std::nullopt;
        juce::Justification justification = juce::Justification::centred;
        juce::Colour color = GuiColor::Label::Text;

        // 地色。既定は透明で、これまでどおり文字だけを出す。
        // 行の左に置くラベルだけ色を渡して帯にする。
        juce::Colour bgColor = juce::Colours::transparentBlack;
    };

    void setup(const Config& c);
    void paint(juce::Graphics& g) override;

    // =======================================================
    // マウスボタンが押された瞬間のイベントを検知
    // =======================================================
    void mouseDown(const juce::MouseEvent& e) override
    {
        // 左クリックで、かつ onClick に処理が登録されていれば実行
        if (e.mods.isLeftButtonDown() && onClick != nullptr)
        {
            onClick();
        }

        // 親クラス（通常のLabel）のクリック処理も一応呼んでおく
        juce::Label::mouseDown(e);
    }

    // =======================================================
    // マウスが乗った時に「押せる感（指カーソル）」を出す
    // =======================================================
    void mouseEnter(const juce::MouseEvent& e) override
    {
        if (onClick != nullptr) {
            setMouseCursor(juce::MouseCursor::PointingHandCursor); // 👆カーソルにする
        }
        juce::Label::mouseEnter(e);
    }
};

class GuiTextButton;

class GuiSlider : public juce::Slider, public GuiBaseComponent, private juce::Slider::Listener
{
protected:
    std::unique_ptr<SliderAttachment> att;

    // 束ねているパラメータの名前。切り替える前に書き込む先として覚えておく
    juce::String boundId;

    // 値を変えたのに、束縛へまだ届いていない印。
    //
    // sendNotification で値を入れると、束縛へ伝わるのは次にメッセージが
    // 回ってきたときになる。その前に rebind で指し先を変えると、値は新しい
    // 指し先の値で上書きされて消える。オペレータを withOp で切り替えながら
    // 読み込むと、この形で値が失われていた。
    bool pendingToAttachment = false;

    void valueChanged() override { pendingToAttachment = true; }
    void sliderValueChanged(juce::Slider*) override { pendingToAttachment = false; }

    // 届いていない値を、いま束ねているパラメータへ書き込む
    void flushToAttachment()
    {
        const bool pending = std::exchange(pendingToAttachment, false);

        if (!pending || att == nullptr) return;

        auto* param = ctx.apvts.getParameter(boundId);

        if (param == nullptr) return;

        const float normalised = param->convertTo0to1((float)getValue());

        if (param->getValue() == normalised) return;

        param->beginChangeGesture();
        param->setValueNotifyingHost(normalised);
        param->endChangeGesture();
    }

    // =======================================================
    // 値の表示枠を他の部品と同じ丸みで描くための LookAndFeel
    // =======================================================
    class SliderLF : public juce::LookAndFeel_V4
    {
    public:
        // 帯の太さ。行の高さいっぱいに塗ると太くなりすぎる。
        static inline constexpr float barHeight = 10.0f;

        // FF1 のステータスバーを意識した形。つまみは置かず、
        // 枠の中を左から塗って現在値を示す。
        void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
            float sliderPos, float minSliderPos, float maxSliderPos,
            juce::Slider::SliderStyle style, juce::Slider& slider) override
        {
            // 横向き以外は使っていないが、来たときは JUCE の既定へ渡す
            if (style != juce::Slider::LinearHorizontal) {
                juce::LookAndFeel_V4::drawLinearSlider(g, x, y, width, height,
                    sliderPos, minSliderPos, maxSliderPos, style, slider);

                return;
            }

            auto area = GuiShadow::reserve(juce::Rectangle<float>((float)x, (float)y, (float)width, (float)height));
            auto bar = area.withSizeKeepingCentre(area.getWidth(), juce::jmin(area.getHeight(), barHeight));

            float alpha = slider.isEnabled() ? 1.0f : 0.5f;

            if (slider.isEnabled()) GuiShadow::drawRounded(g, bar, guiCornerRadius);

            // マウスが乗っているときは、地と枠をそれぞれの色に合わせて変える
            const bool hovered = slider.isEnabled() && slider.isMouseOver(true);

            juce::Colour trough = GuiColor::Slider::Trough.get().withMultipliedAlpha(alpha);

            g.setColour(hovered ? GuiColor::Hover::face(trough) : trough);
            g.fillRoundedRectangle(bar, guiCornerRadius);

            // sliderPos は絶対座標で来る。左端からの塗り幅に直す。
            float filled = juce::jlimit(bar.getX(), bar.getRight(), sliderPos) - bar.getX();

            if (filled > 0.0f) {
                juce::Graphics::ScopedSaveState state(g);

                // 端の丸みを保ったまま塗り量だけを見せたいので、帯全体を
                // 描いて幅で切り取る。幅で角丸を描くと、値が小さいときに
                // 左端の丸みまで潰れてしまう。
                g.reduceClipRegion(juce::Rectangle<float>(bar.getX(), bar.getY(), filled, bar.getHeight()).toNearestInt());

                g.setColour(slider.findColour(juce::Slider::trackColourId).withMultipliedAlpha(alpha));
                g.fillRoundedRectangle(bar, guiCornerRadius);
            }

            juce::Colour frame = GuiColor::Slider::Frame.get().withMultipliedAlpha(alpha);

            g.setColour(hovered ? GuiColor::Hover::border(frame) : frame);
            g.drawRoundedRectangle(bar.reduced(0.5f), guiCornerRadius, 1.0f);
        }

        // スライダーの値表示は内部の juce::Label が描いている。
        // JUCE の既定は角の立った四角なので、ここだけ差し替える。
        void drawLabel(juce::Graphics& g, juce::Label& label) override
        {
            auto bounds = label.getLocalBounds().toFloat();

            // 値の枠はスライダーの子。スライダーのどこかへマウスが乗っていれば変える
            auto* slider = label.getParentComponent();
            const bool hovered = label.isEnabled() && slider != nullptr && slider->isMouseOver(true);

            juce::Colour bg = label.findColour(juce::Label::backgroundColourId);

            g.setColour(hovered ? GuiColor::Hover::face(bg) : bg);
            g.fillRoundedRectangle(bounds, guiCornerRadius);

            float alpha = label.isEnabled() ? 1.0f : 0.5f;

            // 編集中は JUCE 側が TextEditor を重ねるので、文字は描かない
            if (!label.isBeingEdited())
            {
                auto area = label.getBorderSize().subtractedFrom(label.getLocalBounds());

                g.setColour(label.findColour(juce::Label::textColourId).withMultipliedAlpha(alpha));
                g.setFont(label.getFont());
                g.drawFittedText(label.getText(), area, label.getJustificationType(),
                    juce::jmax(1, (int)((float)area.getHeight() / label.getFont().getHeight())),
                    label.getMinimumHorizontalScale());
            }

            juce::Colour outline = label.findColour(juce::Label::outlineColourId).withMultipliedAlpha(alpha);

            g.setColour(hovered ? GuiColor::Hover::border(outline) : outline);
            g.drawRoundedRectangle(bounds.reduced(0.5f), guiCornerRadius, 1.0f);
        }

        // 数値の文字を既定より少し小さくする。
        //
        // 周波数のように桁の多い値は、既定の大きさだと枠へ収まらず
        // 省略されてしまう。枠も広げるが、まず文字で稼ぐ。
        juce::Label* createSliderTextBox(juce::Slider& slider) override
        {
            auto* box = juce::LookAndFeel_V4::createSliderTextBox(slider);

            box->setFont(juce::Font(juce::FontOptions(CoreGuiValue::Slider::ValueBox::fontHeight)));

            return box;
        }

        // N ボタンを出すつまみは、右端にその場所を空ける。帯と数値の枠を
        // 左へ寄せるだけなので、並べる側の寸法は変えずに済む。
        juce::Slider::SliderLayout getSliderLayout(juce::Slider& slider) override
        {
            auto layout = juce::LookAndFeel_V4::getSliderLayout(slider);

            auto* own = dynamic_cast<GuiSlider*>(&slider);

            if (own == nullptr || !own->isNudgeButtonShown()) return layout;

            const int strip = CoreGuiValue::Slider::Nudge::buttonWidth + CoreGuiValue::Slider::Nudge::buttonGap;

            layout.textBoxBounds.translate(-strip, 0);
            layout.sliderBounds.setRight(juce::jmax(layout.sliderBounds.getX(), layout.sliderBounds.getRight() - strip));

            return layout;
        }
    };

    // SliderLF は値を持たず、渡された slider と label からしか描かない。
    // 実体ごとに持つ必要がないので 1 つを分け合う。
    //
    // LookAndFeel_V4 の組み立ては約 170 回の setColour を伴い、その 1 回ずつが
    // 色表の線形探索になる。部品 1 つあたり 1.4KB ほどの確保も付く。
    // 画面 1 枚で数百個できるので、そこが起動時間として出ていた。
    juce::SharedResourcePointer<SliderLF> sharedLF;

    // マウスが乗ったら描き直す。値の枠 (子) の出入りもまとめて受ける
    GuiHoverWatch hoverWatch{ *this };

    // いま N88-BASIC(86) の向きで見せているか
    bool n88Displayed = false;

    // rebind の途中か
    bool rebinding = false;

    // ---- 値を動かすボタン (ナッジ)
    // 右端の N ボタンを押すと、値を足し引きするボタンの並びを開く。
    // 並びは行へ差し込まず、つまみの下へ重ねて出す。つまみは画面全体で
    // 数百個あり、行へ差し込むと並べる側を 1 つずつ直すことになるため。
    std::unique_ptr<GuiTextButton> nudgeButton;
    std::unique_ptr<juce::Component> nudgePopup;
    bool nudgeButtonWanted = true;

    // ---- STEPS
    // 値を 1 / snapSteps の刻みへ丸めているとき、その刻みの数。0 は自由。
    // 丸めるのは STEPS の側で、ここでは動かす幅を刻みに合わせるのに使う。
    int snapSteps = 0;
    double snapScale = 1.0;

    // 並びへ足す、値を直に置くボタン (カーブ編集の K の「1」など)。内部の値
    std::vector<std::pair<juce::String, double>> nudgeExtras;

    // ---- ラベルのドラッグ
    // ラベルを上下へドラッグすると値が動く。上へ動かすと、画面の数字が増える。
    class LabelDragger : public juce::MouseListener
    {
        GuiSlider& owner;
        double startValue = 0.0;
        int anchorY = 0;
        double alignStep = 0.0;
        bool dragging = false;
    public:
        explicit LabelDragger(GuiSlider& s) : owner(s) {}

        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDrag(const juce::MouseEvent& e) override;
        void mouseUp(const juce::MouseEvent& e) override;
    };

    LabelDragger labelDragger{ *this };
public:
    GuiSlider(const GuiContext& context);
    ~GuiSlider() override;

    // 束縛先のパラメータを差し替える。
    // 1組のスライダーで複数パラメータを切り替えて編集する用途で使う
    // (例: UNISON の対象ボイス切り替え)。
    // 数値欄の幅を、実際に出る文字に合わせる。
    //
    // 範囲や小数桁は setup の後で決められることがあるので、置き場所が
    // 決まってから数える。
    // 直前に測った文字。同じなら測り直さない。
    // 値の枠幅は範囲と書式だけで決まるので、置き直しのたびに
    // 文字の幅を測るのは無駄になる。
    juce::String measuredText;

    void updateValueBoxWidth();

    void resized() override;

    // 束縛を外す。パラメータでない値 (段の表など) をつまみで動かすときに使う。
    // 範囲は呼び出し側が setRange で決めること。
    void unbind()
    {
        flushToAttachment();

        att.reset();
        boundId = {};
        setComponentID({});
    }

    void rebind(const juce::String& id)
    {
        // 束縛し直しているあいだに来る値の知らせは、切り替えた先の値を
        // 見せるだけのもの。聞き手 (STEPS の丸めなど) が見分けられるよう印を付ける
        const juce::ScopedValueSetter<bool> rebindingScope(rebinding, true);

        // 必ず古い束縛を先に破棄すること。
        // unique_ptr::reset(p) は「新しいポインタを格納してから古い方を破棄」するため、
        // reset(new ...) と書くと新アタッチメントの初期値反映が
        // まだ生きている古いアタッチメント経由で切り替え前のパラメータへ書き戻されてしまう。
        // 届いていない値は、切り替える前の指し先のもの
        flushToAttachment();

        att.reset();
        att.reset(new SliderAttachment(ctx.apvts, id, *this));
        boundId = id;
        setComponentID(id);

        applyN88Display();
    }

    // ---- N88-BASIC(86) 準拠の表示
    // FM のレジスタの AR / DR / SR / RR / SL / TL は、98 の N88-BASIC(86) では
    // 大小が逆になっている。
    // 環境設定 (fmN88Display) を入れると、つまみの数字と帯の向きを逆にして
    // 見せる。AR を 0 にすると内部では 31、31 にすると 0。TL も同じく逆
    // (0〜127 なら、画面の 0 が内部の 127)。
    //
    // 見た目だけを変え、getValue / setValue とパラメータの値は内部の値の
    // まま。コピーや読み書きはどれもこれまでどおりに動く。
    static bool isN88Target(const juce::String& id);

    // 束ねているパラメータが対象で、設定が入っていれば逆向きにする。
    // 束縛を作り直すと元へ戻るので、setup / rebind の後で呼ぶ。
    void applyN88Display();

    // root の下のつまみを、いまの設定で見せ直す (設定を切り替えたとき)
    static void refreshN88Display(juce::Component& root);

    bool isN88Displayed() const { return n88Displayed; }

    // rebind の途中か。途中で来る値の知らせは、指し先を切り替えたことによるもの
    bool isRebinding() const { return rebinding; }

    // 画面に出ている数字で値を入れる (MML の入力など)。N88-BASIC(86) の
    // 向きで見せているときは、逆にしてから内部の値として入れる。
    void setDisplayedValue(double displayed, juce::NotificationType notification = juce::sendNotificationAsync)
    {
        setValue(n88Displayed ? getMinimum() + getMaximum() - displayed : displayed, notification);
    }

    // 画面に出ている数字。N88-BASIC(86) の向きなら逆にしたもの
    double getDisplayedValue() const
    {
        return n88Displayed ? getMinimum() + getMaximum() - getValue() : getValue();
    }

    // ---- STEPS
    // STEPS が刻みを選んだら知らせる。0 は自由。
    // ラベルのドラッグとナッジの並びが、動かす幅を刻みに合わせる。
    void setSnapSteps(int steps) { snapSteps = juce::jmax(0, steps); }
    int getSnapSteps() const { return snapSteps; }

    // 刻みの基準の幅。刻みは snapScale / snapSteps になる。既定は 1 (0〜1 のつまみ)。
    // 0〜100% のつまみ (DUTY RATIO ENVELOPE) は 100 にして、1/10 刻みを 10% にする
    void setSnapScale(double scale) { snapScale = scale > 0.0 ? scale : 1.0; }
    double getSnapScale() const { return snapScale; }

    // ---- ラベルのドラッグ
    // ドラッグを始めたときの値 startValue から、上へ dy (px) 動かしたときの値。
    //
    // 刻み (STEPS で選んだもの、なければ alignStep) があれば、画面の数字を
    // その刻みへそろえ、刻みの数で動かす。刻みが粗いほど 1 刻みに長い距離を使う。
    // 刻みがなければ帯の上の位置で動かし、間隔への丸めは setValue に任せる。
    double valueForLabelDrag(double startValue, int dy, double alignStep = 0.0);

    // 押しているキーから、ラベルのドラッグでそろえる刻みを決める。
    // STEPS で刻みを選んでいるあいだは使わない (0)。
    //   Shift         … 0.1 (実数のつまみだけ。整数のつまみでは 0)
    //   Ctrl          … 1
    //   Ctrl + Shift  … 10
    //   Alt           … 100
    double labelDragAlignStep(const juce::ModifierKeys& mods) const;

    // 押しているキーからそろえる刻みを決める (上の決まり)。interval はつまみの間隔で、
    // 0 か整数でなければ実数のつまみとみなす。グラフの拡大率のつまみとも分け合う
    static double alignStepForKeys(const juce::ModifierKeys& mods, double interval);

    // ---- 値を動かすボタン (ナッジ)
    struct NudgeSpec
    {
        juce::String title;

        // true なら value の値へ置く (内部の値)。false なら画面の数字へ value を足す
        bool isSet;
        double value;

        bool isReset = false;
    };

    // 範囲・間隔・STEPS から、並びに出すボタンを決める。
    // 左から MIN・引くボタン (大きい順)・DEF・足すボタン (小さい順)・MAX。
    std::vector<NudgeSpec> nudgeSpecs() const;
    void applyNudge(const NudgeSpec& spec);

    // 並びへ、値を直に置くボタンを足す (DEF の右に並ぶ)。value は内部の値
    void addNudgeValue(const juce::String& title, double value) { nudgeExtras.push_back({ title, value }); }

    // N ボタンを出すか。既定は出す。自前の N ボタンと並びを持つ部品
    // (GuiComponentNudgeSliderInt / Float) は、二重にならないよう外す
    void setNudgeButtonWanted(bool wanted);
    bool isNudgeButtonShown() const;

    void showNudgePopup();
    void hideNudgePopup();
    bool isNudgePopupShown() const { return nudgePopup != nullptr; }
    juce::Component* getNudgePopup() const { return nudgePopup.get(); }

    GuiLabel label;

    struct Config {
        juce::Component& parent;
        juce::String id = "";
        juce::String title;
        juce::Colour trackColor = GuiColor::Slider::Track;
        juce::Colour thumbColor = GuiColor::Slider::Thumb;
        juce::Colour valueBorderColor = GuiColor::Slider::Value::Border;
        juce::Colour valueTextColor = GuiColor::Slider::Value::Text;
        juce::Colour valueHighlightColor = GuiColor::Slider::Value::Highlight;
        bool isReset = false;
        std::optional<juce::Font> labelFont = std::nullopt;
        juce::Justification labelJustification = juce::Justification::centred;
        juce::Colour labelColor = GuiColor::Label::Text;
    };

    void setup(const Config& c);

    // 右クリックによるドラッグ操作を完全にブロックする
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.mods.isRightButtonDown()) return; // 右クリックなら何もしない（値を変えない）

        juce::Slider::mouseDown(e);             // 左クリックなら通常の処理を継続
    }

    // 右クリックによるドラッグ操作を完全にブロックする
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (e.mods.isRightButtonDown()) return; // 右ドラッグなら何もしない

        juce::Slider::mouseDrag(e);             // 左ドラッグなら通常の処理を継続
    }

    inline void setEnabledWithLabel(bool enable)
    {
        this->setEnabled(enable);
        this->label.setEnabled(enable);

        if (!enable) hideNudgePopup();
    }

    inline void setVisibleWithLabel(bool visible)
    {
        this->setVisible(visible);
        this->label.setVisible(visible);

        if (!visible) hideNudgePopup();
    }
};

class GuiComboBox : public juce::ComboBox, public GuiBaseComponent, private juce::ComboBox::Listener
{
public:
    // ComboBox の同名の関数を覆う。届いていない印を付けるため。
    // sendNotification と sendNotificationAsync は別の値だが、どちらも非同期で届く
    static bool isAsync(juce::NotificationType n) { return n != juce::dontSendNotification && n != juce::sendNotificationSync; }

    void setSelectedId(int newItemId, juce::NotificationType notification = juce::sendNotificationAsync)
    {
        if (isAsync(notification) && newItemId != getSelectedId()) pendingToAttachment = true;

        juce::ComboBox::setSelectedId(newItemId, notification);
    }

    void setSelectedItemIndex(int index, juce::NotificationType notification = juce::sendNotificationAsync)
    {
        if (isAsync(notification) && index != getSelectedItemIndex()) pendingToAttachment = true;

        juce::ComboBox::setSelectedItemIndex(index, notification);
    }

    // 束ねる先を差し替える。対象を選ぶつまみで値の組を切り替えるときに使う。
    //
    // 必ず古い束縛を先に破棄すること。unique_ptr::reset(p) は「新しい
    // ポインタを格納してから古い方を破棄」するため、reset(new ...) と
    // 書くと新しい束縛の初期値反映が、まだ生きている古い束縛を通って
    // 切り替え前のパラメータへ書き戻されてしまう。
    void rebind(const juce::String& id)
    {
        // 届いていない値は、切り替える前の指し先のもの
        flushToAttachment();

        att.reset();
        att.reset(new ComboBoxAttachment(ctx.apvts, id, *this));
        boundId = id;
        setComponentID(id);
    }
protected:
    std::unique_ptr<ComboBoxAttachment> att;

    // 束ねているパラメータの名前。切り替える前に書き込む先として覚えておく
    juce::String boundId;

    // 値を変えたのに、束縛へまだ届いていない印。
    //
    // sendNotification で値を入れると、束縛へ伝わるのは次にメッセージが
    // 回ってきたときになる。その前に rebind で指し先を変えると、値は新しい
    // 指し先の値で上書きされて消える。オペレータを withOp で切り替えながら
    // 読み込むと、この形で値が失われていた。
    bool pendingToAttachment = false;

    void comboBoxChanged(juce::ComboBox*) override { pendingToAttachment = false; }

    // 届いていない値を、いま束ねているパラメータへ書き込む。
    // 番号から値への直し方は ComboBoxAttachment と同じ。
    void flushToAttachment()
    {
        const bool pending = std::exchange(pendingToAttachment, false);

        if (!pending || att == nullptr) return;

        auto* param = ctx.apvts.getParameter(boundId);

        if (param == nullptr) return;

        const int numItems = getNumItems();
        const float normalised = numItems > 1 ? (float)getSelectedItemIndex() / (float)(numItems - 1) : 0.0f;

        if (param->getValue() == normalised) return;

        param->beginChangeGesture();
        param->setValueNotifyingHost(normalised);
        param->endChangeGesture();
    }

    // =======================================================
    // ドロップダウン用のカスタム LookAndFeel
    // =======================================================
    class ComboBoxLF : public juce::LookAndFeel_V4
    {
    public:
        ComboBoxLF(): juce::LookAndFeel_V4() {
            applyColours();
        }

        // ドロップダウンは PopupMenu が描く。コンボボックス本体へ色を
        // 設定しても伝わらないので、LookAndFeel 側で指定する。
        //
        // 本体の枠と矢印もここへ置く。部品に色が無ければ JUCE は
        // LookAndFeel を見にくるので、これで両方に効く。
        void applyColours()
        {
            setColour(juce::PopupMenu::backgroundColourId, GuiColor::ComboBox::PopupBg);
            setColour(juce::PopupMenu::textColourId, GuiColor::ComboBox::Text);
            setColour(juce::PopupMenu::highlightedBackgroundColourId, GuiColor::ComboBox::PopupSelectedBg);
            setColour(juce::PopupMenu::highlightedTextColourId, GuiColor::ComboBox::Text);

            setColour(juce::ComboBox::outlineColourId, GuiColor::Outline);
            setColour(juce::ComboBox::arrowColourId, GuiColor::ComboBox::Arrow);
        }

        // 色が変わったら写し直す
        GuiColor::Refresher colourRefresher{ [this] { applyColours(); } };

        // デフォルトのフォントサイズ（少し大きめの14.0fなどを指定）
        juce::Font selectedFont = juce::Font(juce::FontOptions(13.0f));
        juce::Font dropdownFont = juce::Font(juce::FontOptions(14.0f));

        // ドロップダウンメニューのフォントサイズを上書き
        juce::Font getPopupMenuFont() override {
            return dropdownFont;
        }

        // コンボボックス表面（選択中のテキスト）のフォントサイズを上書き
        juce::Font getComboBoxFont(juce::ComboBox&) override {
            return selectedFont;
        }

        // 面を持つ部品なので、ボタンと同じ影と縁取りで描く。
        // JUCE の既定にも角丸はあるが、影を足すため自前で描く。
        void drawComboBox(juce::Graphics& g, int width, int height, bool,
            int, int, int, int, juce::ComboBox& box) override
        {
            auto face = GuiShadow::reserve(juce::Rectangle<float>(0.0f, 0.0f, (float)width, (float)height));
            float alpha = box.isEnabled() ? 1.0f : 0.4f;

            if (box.isEnabled()) GuiShadow::drawRounded(g, face, guiCornerRadius);

            // マウスが乗っているときは、地と枠をそれぞれの色に合わせて変える
            const bool hovered = box.isEnabled() && box.isMouseOver(true);

            juce::Colour bg = box.findColour(juce::ComboBox::backgroundColourId).withMultipliedAlpha(alpha);
            juce::Colour outline = box.findColour(juce::ComboBox::outlineColourId).withMultipliedAlpha(alpha);

            g.setColour(hovered ? GuiColor::Hover::face(bg) : bg);
            g.fillRoundedRectangle(face, guiCornerRadius);

            g.setColour(hovered ? GuiColor::Hover::border(outline) : outline);
            g.drawRoundedRectangle(face.reduced(0.5f), guiCornerRadius, 1.0f);

            // 右端の矢印
            auto arrowArea = face.removeFromRight(face.getHeight()).reduced(face.getHeight() * 0.3f);

            juce::Path arrow;
            arrow.startNewSubPath(arrowArea.getX(), arrowArea.getCentreY() - arrowArea.getHeight() * 0.2f);
            arrow.lineTo(arrowArea.getCentreX(), arrowArea.getCentreY() + arrowArea.getHeight() * 0.3f);
            arrow.lineTo(arrowArea.getRight(), arrowArea.getCentreY() - arrowArea.getHeight() * 0.2f);

            g.setColour(box.findColour(juce::ComboBox::arrowColourId).withMultipliedAlpha(alpha));
            g.strokePath(arrow, juce::PathStrokeType(1.5f));
        }

        juce::PopupMenu::Options getOptionsForComboBoxPopupMenu(juce::ComboBox& box, juce::Label& label) override
        {
            // カスタムフォントの高さに合わせて、ドロップダウン1行の「高さ」を計算
            // (+6 は文字がギリギリにならないための上下の少しの余白です)
            int itemHeight = (int)dropdownFont.getHeight() + 6;

            // デフォルトの挙動を保ちつつ、高さ(StandardItemHeight)だけを強制上書きして返す
            return juce::PopupMenu::Options().withTargetComponent(&box)
                .withItemThatMustBeVisible(box.getSelectedId())
                .withMinimumWidth(box.getWidth())
                .withMaximumNumColumns(1)
                .withStandardItemHeight(itemHeight); // ←ここが最大のポイント
        }
    };

    // クラスのメンバとして保持する
    ComboBoxLF customLF;

    // マウスが乗ったら描き直す
    GuiHoverWatch hoverWatch{ *this };
public:
    GuiComboBox(const GuiContext& context) : GuiBaseComponent(context), label(context) {
        this->setLookAndFeel(&customLF);
        this->addListener(this);
    }

    ~GuiComboBox() override
    {
        this->removeListener(this);

        // メンバ変数(customLF)が破棄される前に、必ず nullptr に戻して安全に解除する
        this->setLookAndFeel(nullptr);
    }

    GuiLabel label;

    struct Config {
        juce::Component& parent;
        juce::String id = "";
        juce::String title;
        // 言語で名前が変わる並びは、その場で作って渡す。const にして
        // あるのは、そうして作ったものを受け取れるようにするため。
        const std::vector<SelectItem>& items;
        juce::Colour color = GuiColor::ComboBox::Text;
        juce::Colour bgColor = GuiColor::ComboBox::Bg;
        bool isReset = true;
        bool isResized = false;
        std::optional<juce::Font> labelFont = std::nullopt;
        juce::Justification labelJustification = juce::Justification::centred;
        juce::Colour labelColor = GuiColor::Label::Text;
        std::optional<juce::Font> selectedFont = juce::Font(juce::FontOptions(13.0f));
        std::optional<juce::Font> dropdownFont = juce::Font(juce::FontOptions(16.0f));
    };

    void setup(const Config& c);

    inline void setEnabledWithLabel(bool enable)
    {
        this->setEnabled(enable);
        this->label.setEnabled(enable);
    }

    inline void setVisibleWithLabel(bool visible)
    {
        this->setVisible(visible);
        this->label.setVisible(visible);
    }
};

// ============================================================================
// ON/OFF ボタンの絵 (4.5.0)
// ============================================================================
// 白い角丸の枠の中に溝を置き、つまみを片側へ寄せて描く。つまみが左なら ON、右なら OFF。
namespace GuiToggleSwitch
{
    inline constexpr float width = 22.0f;
    inline constexpr float height = 14.0f;
    inline constexpr float gap = 3.0f;         // 枠の外側から溝まで
    inline constexpr float knobWidth = 7.0f;

    void draw(juce::Graphics& g, juce::Rectangle<float> box, bool on, float alpha, bool hovered);
}

// 窓の中など、GuiContext を持たない所に置く ON/OFF ボタン
class GuiSwitchToggle : public juce::ToggleButton
{
public:
    void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class GuiToggleButton : public juce::ToggleButton, public GuiBaseComponent
{
public:
    // 今の文字を、1 行で縮めずに描くのに要る幅
    float getTextWidth() const;

    // 束ねる先を差し替える。対象を選ぶつまみで値の組を切り替えるときに使う。
    //
    // 必ず古い束縛を先に破棄すること。unique_ptr::reset(p) は「新しい
    // ポインタを格納してから古い方を破棄」するため、reset(new ...) と
    // 書くと新しい束縛の初期値反映が、まだ生きている古い束縛を通って
    // 切り替え前のパラメータへ書き戻されてしまう。
    void rebind(const juce::String& id)
    {
        att.reset();
        att.reset(new ButtonAttachment(ctx.apvts, id, *this));
        boundId = id;
        setComponentID(id);

        // 止めてある (setEnabled(false)) あいだは、束縛が入れようとした値を
        // Button が捨てる。表示だけでも合わせておく。戻したときに
        // enablementChanged が改めて引き直す。
        if (!isEnabled()) syncFromParameter(false);
    }

    // 札が効いていないあいだ、薄く表示して押せなくする。
    //
    // setEnabled(false) を使わないのは、止めているあいだに来た値の書き換え
    // (TARGET の切り替え、プリセットの読み込み) を JUCE の Button が捨てて
    // しまうため。止めたまま、前の値を表示し続けることになる。こちらは
    // 押せなくするだけなので、値はいつも束縛のとおりに入る。
    void setDimmed(bool shouldDim);
    bool isDimmed() const { return dimmed; }

    // 入り切りが変わったときに呼ぶ処理を足す。
    //
    // onStateChange は 1 つしか持てず、グラフの描き直しが使っている。
    // 区分の中の部品を止める / 戻すのはこちらで受ける。何本でも足せる。
    void watchToggle(std::function<void()> fn) { toggleWatchers.push_back(std::move(fn)); }
protected:
    void buttonStateChanged() override;
    void enablementChanged() override;
    bool keyPressed(const juce::KeyPress& key) override;

    // 束縛しているパラメータの値を読み直して表示へ入れる。
    void syncFromParameter(bool notify);

    std::unique_ptr<ButtonAttachment> att;
    juce::String boundId;
    bool dimmed = false;
    bool lastWatchedState = false;
    std::vector<std::function<void()>> toggleWatchers;
    juce::Justification textJustification = juce::Justification::centred;
    juce::Font buttonFont = juce::Font(juce::FontOptions(12.0f));
    static constexpr float labelGapW = 4.0f;      // ON/OFF ボタンと文字の隙間

    // 左寄せで描くときに、左端へ残す余白。
    //
    // 0 から描くと枠線は太さの外側半分が部品からはみ出し、見切れる。
    float leftMarginW = 4.0f;
public:
    GuiToggleButton(const GuiContext& context) : GuiBaseComponent(context) {
    }

    struct Config {
        juce::Component& parent;
        juce::String id = "";
        juce::String title;
        std::optional<juce::Font> font = std::nullopt;
        juce::Justification justification = juce::Justification::centred;
        juce::Colour color = GuiColor::ToggleButton::Fg;
        bool isReset = false;
        bool isResized = false;
    };

    void setup(const Config& c);
    void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class GuiTextButton : public juce::TextButton, public GuiBaseComponent
{
protected:
    std::unique_ptr<ButtonAttachment> att;

    class TextButtonLF : public juce::LookAndFeel_V4
    {
    public:
        static inline const juce::Font defaultFont = juce::Font(juce::FontOptions(13.0f));

        // テキストボタンのフォントを要求された時に呼ばれる関数をオーバーライド
        //
        // この LookAndFeel は 1 つを皆で分け合うので、フォントはここではなく
        // 部品の側が持つ。渡されたボタンから引く。
        juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override
        {
            if (auto* own = dynamic_cast<GuiTextButton*>(&button)) {
                if (own->customFont.has_value()) return own->customFont.value();
            }
            else {
                return defaultFont;
            }
            // 指定がない場合は、ボタンの高さに合わせたJUCEの標準フォントを返す
            return juce::Font(juce::FontOptions(juce::jmin(16.0f, (float)buttonHeight * 0.6f)));
        }

        // =======================================================
        // ボタンの背景と枠線の描画を完全にコントロールする
        // =======================================================
        void drawButtonBackground(juce::Graphics& g, juce::Button& button,
            const juce::Colour& backgroundColour,
            bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
        {
            auto face = GuiShadow::reserve(button.getLocalBounds().toFloat());

            if (button.isEnabled()) GuiShadow::drawRounded(g, face, guiCornerRadius);

            // 押しているあいだ (と、開いているあいだ) 地を濃くするボタン。
            // 地はいつも元の色から作る。入り切りの色 (buttonOnColourId) は使わない
            auto* own = dynamic_cast<GuiTextButton*>(&button);
            const bool darkens = own != nullptr && own->darkenWhenPressed;

            const juce::Colour face0 = darkens ? button.findColour(juce::TextButton::buttonColourId) : backgroundColour;

            // 背景の塗りつぶし
            juce::Colour baseColour = face0.withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.4f);

            // マウスが乗っているかどうか。押しているときは別に扱う
            const bool hovered = shouldDrawButtonAsHighlighted && !shouldDrawButtonAsDown && button.isEnabled();

            if (darkens && (shouldDrawButtonAsDown || button.getToggleState()))
                baseColour = baseColour.darker(pressedDarkness);
            // クリック時は少し明るくする
            else if (shouldDrawButtonAsDown)
                baseColour = baseColour.brighter(0.5f);
            // マウスが乗っているときは、地の色に合わせて変える
            else if (hovered)
                baseColour = GuiColor::Hover::face(baseColour);

            g.setColour(baseColour);
            g.fillRoundedRectangle(face, guiCornerRadius);

            // 縁取りはカテゴリ見出しのマーカーと同じ色。明るい面が背景へ
            // 溶けないよう、輪郭だけ引き締める。
            juce::Colour outline = GuiColor::Outline.get().withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.4f);

            if (hovered) outline = GuiColor::Hover::border(outline);

            g.setColour(outline);
            g.drawRoundedRectangle(face.reduced(0.5f), guiCornerRadius, 1.0f);
        }
    };

    juce::SharedResourcePointer<TextButtonLF> sharedLF;
public:
    // 描き方は皆で分け合い、フォントの指定だけここで持つ。
    std::optional<juce::Font> customFont = juce::Font(juce::FontOptions(13.0f));

    // 押しているあいだ、地を濃くする (ナッジのボタン)。
    // 入り切りを持たせたもの (N ボタン) は、入っているあいだも濃くする
    bool darkenWhenPressed = false;

    // 濃くする度合い (juce::Colour::darker へ渡す)
    static inline constexpr float pressedDarkness = 0.4f;

    GuiTextButton(const GuiContext& context) : GuiBaseComponent(context) {
        this->setLookAndFeel(&sharedLF.get());
    }

    ~GuiTextButton() override
    {
        this->setLookAndFeel(nullptr);
    }

    struct Config {
        juce::Component& parent;
        juce::String id = "";
        juce::String title;
        std::optional<juce::Font> font = std::nullopt;
        juce::Colour textColor = GuiColor::TextButton::Text;
        juce::Colour textOnColor = GuiColor::TextButton::TextOn;
        juce::Colour bgColor = GuiColor::TextButton::Bg;
        juce::Colour borderColor = GuiColor::TextButton::Border;

        // 使えないときの文字色。
        //
        // 濃い地色を持たないボタンは、使えるときと使えないときで地の明るさが
        // 変わるため、同じ文字色だと片方で読めなくなる。指定しなければ
        // 今までどおり、状態によらず textColor のままになる。
        std::optional<juce::Colour> disabledTextColor = std::nullopt;

        bool isReset = false;
        bool isResized = false;

        // 押しているあいだ、地を濃くする (ナッジのボタン)
        bool darkenWhenPressed = false;
    };

    void setup(const Config& c);

    // 使える／使えないが変わったときに JUCE から呼ばれる
    void enablementChanged() override
    {
        applyTextColour();

        // 基底の処理 (押した状態の作り直しと描き直し) を必ず通す。
        // ここを省くと、使える状態へ変えても見た目が古いまま残る。
        juce::TextButton::enablementChanged();
    }

private:
    juce::Colour enabledTextColor;
    std::optional<juce::Colour> disabledTextColor;

    // 状態に合わせて文字色を入れ替える。指定が無ければ何もしない。
    void applyTextColour()
    {
        if (!disabledTextColor.has_value()) return;

        this->setColour(juce::TextButton::textColourOffId,
            isEnabled() ? enabledTextColor : disabledTextColor.value());
    }
};

class GuiHyperLink : public juce::HyperlinkButton, public GuiBaseComponent
{
protected:
    std::unique_ptr<ButtonAttachment> att;
public:
    GuiHyperLink(const GuiContext& context) : GuiBaseComponent(context) {}

    struct Config {
        juce::Component& parent;
        juce::String id = "";
        juce::String title;
		juce::URL url;
        std::optional<juce::Font> font = std::nullopt;
        juce::Justification justification = juce::Justification::centred;
        juce::Colour color = juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 1.0f);
        bool isReset = false;
        bool isResized = false;
    };

    void setup(const Config& c);
};

class GuiImage : public juce::ImageComponent, public GuiBaseComponent
{
protected:
    std::unique_ptr<ButtonAttachment> att;
public:
    GuiImage(const GuiContext& context) : GuiBaseComponent(context) {}

    void setup(juce::Component& parent);
};

class GuiTableList : public juce::TableListBox, public juce::TableListBoxModel, public GuiBaseComponent
{
protected:
    std::unique_ptr<ButtonAttachment> att;
    juce::Colour selectedBgColor;
    juce::Colour bgColor1;
    juce::Colour bgColor2;
public:
    GuiTableList(const GuiContext& context) : GuiBaseComponent(context) {
        this->setModel(this);
    }

    std::function<int()> onGetNumRows = nullptr;
    std::function<juce::String(int row, int columnId)> onGetCellText = nullptr;
    std::function<void(int row)> onDoubleClicked = nullptr;
    std::function<void(int lastRowSelected)> onSelectionChanged = nullptr;
    std::function<juce::String(int row, int columnId)> onGetCellTooltip = nullptr;

    // セルを自分で描きたいときに使う。true を返すと既定の文字描画を行わない。
    std::function<bool(juce::Graphics&, int row, int columnId, int width, int height, bool selected)> onPaintCell = nullptr;

    // セルへ部品を置きたいときに使う。ボタンのように押せるものは
    // 描くだけでは足りないため。
    //
    // existing には前に作った部品が渡ってくる。行を送るたびに作り直さず
    // 使い回すための仕組みなので、中身だけ入れ替えてそのまま返すとよい。
    // 返した部品はテーブルが持ち、要らなくなれば消す。
    std::function<juce::Component*(int row, int columnId, bool selected, juce::Component* existing)> onRefreshCellComponent = nullptr;

    juce::Component* refreshComponentForCell(int rowNumber, int columnId, bool isRowSelected,
        juce::Component* existingComponentToUpdate) override
    {
        if (onRefreshCellComponent != nullptr) {
            return onRefreshCellComponent(rowNumber, columnId, isRowSelected, existingComponentToUpdate);
        }

        delete existingComponentToUpdate;

        return nullptr;
    }

    struct Config {
        juce::Component& parent;
        juce::String id = "";
        juce::String title;
        std::optional<juce::Font> font = std::nullopt;
        juce::Justification justification = juce::Justification::centred;
        juce::Colour color = GuiColor::TableList::Text;
        juce::Colour bgColor1 = GuiColor::TableList::RowBg1;
        juce::Colour bgColor2 = GuiColor::TableList::RowBg2;
        juce::Colour selectedBgColor = GuiColor::TableList::SelectedBg;
        bool canMultipleSelection = false;
    };

    void setup(const Config& c);
	void addColumn(const juce::String& columnName, int columnId, int width);
    int getNumRows() override;
    void paintRowBackground(juce::Graphics& g, int rowNumber, int width, int height, bool rowIsSelected) override;
    void paintCell(juce::Graphics& g, int rowNumber, int columnId, int width, int height, bool rowIsSelected) override;
    juce::String getCellTooltip(int rowNumber, int columnId) override;
    void cellDoubleClicked(int rowNumber, int columnId, const juce::MouseEvent& e) override;
    void selectedRowsChanged(int lastRowSelected) override;
    std::function<void(int columnId, bool isForwards)> onSortOrderChanged;

    void sortOrderChanged(int newSortColumnId, bool isForwards) override
    {
        if (onSortOrderChanged != nullptr) {
            onSortOrderChanged(newSortColumnId, isForwards);
        }
    }
};

class GuiTextEditor : public juce::TextEditor, public GuiBaseComponent
{
protected:
    std::unique_ptr<ButtonAttachment> att;

    // マウスが乗っているとき、地と枠をそれぞれの色に合わせて変える (4.3.0)。
    // それ以外は JUCE の既定 (LookAndFeel_V4) のまま描く
    class TextEditorLF : public juce::LookAndFeel_V4
    {
    public:
        static bool hovered(juce::TextEditor& editor) { return editor.isEnabled() && editor.isMouseOver(true); }

        void fillTextEditorBackground(juce::Graphics& g, int width, int height, juce::TextEditor& editor) override
        {
            juce::Colour bg = editor.findColour(juce::TextEditor::backgroundColourId);

            g.setColour(hovered(editor) ? GuiColor::Hover::face(bg) : bg);
            g.fillRect(0, 0, width, height);
        }

        void drawTextEditorOutline(juce::Graphics& g, int width, int height, juce::TextEditor& editor) override
        {
            if (!editor.isEnabled()) return;

            // 入力中は JUCE の既定どおり、太い枠で見せる
            if (editor.hasKeyboardFocus(true) && !editor.isReadOnly()) {
                g.setColour(editor.findColour(juce::TextEditor::focusedOutlineColourId));
                g.drawRect(0, 0, width, height, 2);

                return;
            }

            juce::Colour outline = editor.findColour(juce::TextEditor::outlineColourId);

            g.setColour(hovered(editor) ? GuiColor::Hover::border(outline) : outline);
            g.drawRect(0, 0, width, height);
        }
    };

    juce::SharedResourcePointer<TextEditorLF> sharedLF;

    // マウスが乗ったら描き直す。中の字の欄 (子) の出入りもまとめて受ける
    GuiHoverWatch hoverWatch{ *this };
public:
    GuiTextEditor(const GuiContext& context) : GuiBaseComponent(context), label(context) { setLookAndFeel(&sharedLF.get()); }
    ~GuiTextEditor() override { setLookAndFeel(nullptr); }

    GuiLabel label;

    struct Config {
        juce::Component& parent;
        juce::String id = "";
        juce::String title;
        juce::Colour color = GuiColor::TextEditor::Text;
        juce::Colour bgColor = GuiColor::TextEditor::Bg;
        juce::Colour borderColor = GuiColor::TextEditor::Border;
        std::optional<juce::Font> labelFont = std::nullopt;
        juce::Justification labelJustification = juce::Justification::centred;
        juce::Colour labelColor = GuiColor::Label::Text;
        bool isMultiLine = false;
        bool isReturnKeyStartsNewLine = false;
    };

    void setup(const Config& c);

    inline void setEnabledWithLabel(bool enable)
    {
        this->setEnabled(enable);
        this->label.setEnabled(enable);
    }

    inline void setVisibleWithLabel(bool visible)
    {
        this->setVisible(visible);
        this->label.setVisible(visible);
    }
};

class GuiFbSlider : public GuiSlider
{
public:
    // 親のコンストラクタをそのまま使う
    using GuiSlider::GuiSlider;

    void setup(const GuiSlider::Config& c);
};

class GuiMasterVolumeSlider : public GuiSlider
{
public:
    // 親のコンストラクタをそのまま使う
    using GuiSlider::GuiSlider;

    void setup(const GuiSlider::Config& c);
};

// MML 風入力の窓。
//
// 札から離して呼べるところへ出してある。オペレータごとに札を置くのを
// やめたので、鍵で「3 番の窓」を出したいときに押す札が無い。
namespace GuiMml
{
    void openDialog(juce::Component* owner, int opIndex, const juce::String& hintMessage,
        std::function<void(juce::String)> onApplied);
}

class GuiMmlButton : public GuiTextButton
{
public:
    // 親のコンストラクタをそのまま使う
    using GuiTextButton::GuiTextButton;

    // MML入力ポップアップのための専用設定
    struct MmlConfig {
        int opIndex;                     // オペレーター番号 (0〜)
        juce::String hintMessage;        // 音源ごとのヒントテキスト
        std::function<void(juce::String)> onMmlApplied; // OKが押された時の処理
    };

    void setupMml(const MmlConfig& c);
};

// カテゴリを開いたときに、その中身の背後へ敷く半透明の黒。
// 見出しの下から次の見出し (または欄の終わり) までを覆う。
// 装飾なのでマウスは素通しにしてある。
//
// マウスが乗っているあいだは少し明るくする (4.3.0)。板はマウスを受けないので、
// 画面全体のマウスの動きを見て、乗っている板を探す (GuiComponents.cpp)。
// 大区分の板の中に小区分の板があるときは、内側の板だけを明るくする。
class GuiCategoryBackdrop : public juce::Component
{
public:
    GuiCategoryBackdrop();
    ~GuiCategoryBackdrop() override;

    void paint(juce::Graphics& g) override
    {
        g.setColour(hovered ? GuiColor::Category::ContentBgHover : GuiColor::Category::ContentBg);
        g.fillRoundedRectangle(getLocalBounds().toFloat(), 3.0f);
    }

    bool isHovered() const { return hovered; }

    // 画面上の位置 screenPos にマウスがあるものとして、乗っている板を選び直す。
    // マウスが動くたびに呼ばれる。テストからも呼ぶ
    static void updateHover(juce::Point<float> screenPos);

private:
    bool hovered = false;

    friend struct GuiCategoryBackdropHover;
};

// 操作面の一番上の帯 (TARGET・名前・映すものの切り替え) の背後へ敷く板。
// 壁紙の上でも文字が読めるようにする。装飾なのでマウスは素通し。
class GuiRowBoard : public juce::Component
{
public:
    GuiRowBoard() { setInterceptsMouseClicks(false, false); }

    // 親へ入れて最背面へ送る。帯の部品より後に入れても、部品を隠さない。
    void setupComponent(juce::Component& parent)
    {
        parent.addAndMakeVisible(*this);
        toBack();
    }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(0.5f);

        g.setColour(GuiColor::TargetRow::Bg);
        g.fillRoundedRectangle(r, 3.0f);

        g.setColour(GuiColor::TargetRow::Border);
        g.drawRoundedRectangle(r, 3.0f, 1.0f);
    }
};
class GuiCategoryLabel : public GuiLabel
{
    bool enableChangeDetailVisible = false;
    bool detailVisible = false;

    // 見出しの文字。開閉のマーカーと区切りはこのクラスが描くので、
    // 呼び出し側はタイトルだけを渡せばよい。
    juce::String captionText = juce::String();

    juce::Font font = juce::Font(juce::FontOptions(16.0f, juce::Font::bold));

    // 背景色。カテゴリの種類で決まる。
    juce::Colour bgColor = GuiColor::Category::HwBg;

    // 見出しの文字の色 (4.5.0)。FX の効果の区分だけオフブラックにする
    const GuiColor::Entry* textColour = &GuiColor::Category::Text;

    // 簡易表示モードで隠しているか
    bool hidden = false;

    // 大区分か。大区分の板は、中の小区分をまとめて覆う。
    // 小区分の見出しでは閉じず、endMajor で閉じる。
    bool major = false;

    // 中身の背後へ敷く板。開いているときだけ見せる。
    GuiCategoryBackdrop backdrop;

    // 見出しのすぐ下に出すラベルの行 (4.5.0。CategoryLabel::attachAll が付ける)
    std::unique_ptr<juce::Component> labelRow;
    juce::String labelScope;
public:
    GuiCategoryLabel(const GuiContext& context) : GuiLabel(context) {}

    struct Config {
        juce::Component& parent;
        juce::String title;
        std::optional<juce::Font> font = std::nullopt;
        juce::Justification justification = juce::Justification::centred;
        juce::Colour color = GuiColor::Label::CategoryText;
        bool detailVisible = false;
        bool enableChangeDetailVisible = false;
    };

    void setup(const Config& c);
	void setupHwCategory(const Config& c); // ハードウェアカテゴリ用の簡易設定
	void setupSwCategory(const Config& c); // ソフトウェアカテゴリ用の簡易設定
	void setupSwAmpCategory(const Config& c);   // ソフトウェア(音量系)カテゴリ用
	void setupSwPitchCategory(const Config& c); // ソフトウェア(ピッチ系)カテゴリ用
	void setupSwLfoCategory(const Config& c);   // ソフトウェア(LFO)カテゴリ用
	void setupTapAmpCategory(const Config& c);   // TAP AMP SEQUENCER 用
	void setupTapPitchCategory(const Config& c); // TAP PITCH SEQUENCER 用
	void setupParamCategory(const Config& c);    // PARAM ENV[256] / TAP PARAM SEQUENCER 用
	void setupOtherCategory(const Config& c); // その他カテゴリ用の簡易設定
	void setupFxCategory(const Config& c);    // FX の効果の区分 (4.5.0)。オフホワイトの地にオフブラックの文字

	// 背景色を呼び出し側が決める。同じ部品でも、置かれたチャンネルによって
	// ハードとソフトのどちらに見せたいかが変わる場合に使う。
	void setupCategory(const Config& c, juce::Colour bgColor);

    // 大区分用。いくつかの区分を中へ入れて、まとめて畳めるようにする。
    void setupMajorCategory(const Config& c);

    // 大区分の中身 (小区分) を並べ終えたところで呼ぶ。最後の小区分の板と
    // 大区分の板を閉じ、中身のために寄せていた幅を戻す。
    void endMajor(juce::Rectangle<int>& rect);
	// 隠しているあいだは中身も畳んだ扱いにする。部品はここを見て
	// 子の表示を決めているので、これだけで丸ごと消える。
	bool isDetailVisible() const { return !this->hidden && this->detailVisible; }

    // 折りたたみを外から開いておく。置いた先によっては、最初から
    // 中身が見えているほうが都合のよいことがある。
    void setDetailVisible(bool visible) { this->detailVisible = visible; }

    // 開閉を、部品より長く生きる openKeys に key の名前で覚えておく (4.5.0)。いまの開閉を
    // そこから戻し、押して開閉するたびに書き戻す。setup* のあとに呼ぶ。作り直しても
    // (SETTINGS は言語を切り替えると作り直される) 開閉を引き継ぐのに使う
    void rememberDetailVisible(std::set<juce::String>& openKeys, const juce::String& key);

    // 押して開閉できる見出しか (4.5.0。区分の開閉のチェックリストに並べるかを決める)
    bool canChangeDetailVisible() const { return this->enableChangeDetailVisible; }

    // 大区分か (4.5.0。SETTINGS の「すべて閉じる・開く」で使う)
    bool isMajor() const { return this->major; }

    // 見出しの文字 (4.5.0。チェックリストに出す)
    const juce::String& getCaption() const { return this->captionText; }

    // 右クリックで、区分の中身の切り取り・コピー・貼り付け・初期化・複写と
    // 読み込み・書き出しを出す (ParamEdit::showCategoryMenu)。
    void mouseDown(const juce::MouseEvent& e) override;

    // 押して開閉できる見出しは、マウスが乗ると地の色を変える
    void mouseEnter(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;

    // 右クリックの「読み込み (IMPORT)」「書き出し (EXPORT)」で呼ぶもの。
    // UTILITY の [IM] / [EX] と同じ処理をつなぐ (GuiComponentImportExport::bindCategory)。
    // 空なら、その項目は押せない。
    std::function<void()> onImport = nullptr;
    std::function<void()> onExport = nullptr;

    // 中身の背後の板の場所。区分に入っている部品を見分けるのに使う。
    juce::Rectangle<int> backdropBounds() const { return backdrop.isVisible() ? backdrop.getBounds() : juce::Rectangle<int>(); }

    const GuiContext& context() const { return ctx; }

    // ラベルの行。板と同じ親に置き、区分を開いているあいだだけ出す
    void setLabelRow(std::unique_ptr<juce::Component> row);
    juce::Component* getLabelRow() const { return labelRow.get(); }
    void layoutLabelRow(juce::Rectangle<int>& rect);

    // 区分のラベルを、置いてあるチャンネルのものにしないときの持ち主 ("MIDI_" など)
    void setLabelScope(const juce::String& scope) { labelScope = scope; }
    const juce::String& getLabelScope() const { return labelScope; }

    void visibilityChanged() override;

    // 簡易表示モードで丸ごと隠すための札。立てると見出しも中身も出さず、
    // 縦の場所も取らない。開閉の状態は覚えたままなので、戻したときに
    // 前と同じ開き具合で出る。
    void setHidden(bool value) { this->hidden = value; }
    bool isHidden() const { return this->hidden; }

    // 隠すときに、開いていた板を片付ける。
    void hideBackdrop();

    // 折りたたみを持たないカテゴリ (ALGORITHM/FEEDBACK など) は常に開いている扱い。
    bool isOpen() const { return !this->hidden && (this->detailVisible || !this->enableChangeDetailVisible); }

    void paint(juce::Graphics& g) override;

    // 見た目の寸法
    static inline constexpr float cornerRadius = 3.0f;

    // 中身を板の内側へ寄せる量。左右と上下に効く。
    static inline constexpr int contentPadding = 4;

    // 板の下端と、次の見出しとの間に空ける量。
    // ここを詰めすぎると板が下のカテゴリのものに見えてしまう。
    static inline constexpr int gapBelow = 6;


    // ---- 中身の背景 ----
    // 見出しを置いた直後に呼ぶと、そこから下を覆う板の上端が決まる。
    // 下端は次の見出しが置かれたとき、または欄の終わりで確定する。
    void beginBackdrop(const juce::Rectangle<int>& contentArea);

    // 同じ親に対して開きっぱなしの板があれば、指定の位置で閉じる。
    // 閉じる板があれば true を返す。中身を内側へ寄せていた幅を
    // 呼び出し側が元に戻せるようにするため。
    static bool closePending(juce::Component* parent, int bottom);
    static inline constexpr float paddingX = 4.0f;
    static inline constexpr float markerSize = 10.0f;
private:
    void setupInner(const Config& c, juce::Colour background);

};

class GuiSeparator : public juce::Component, public GuiBaseComponent
{
public:
    enum class Style { Horizontal, Vertical };

    struct Config {
        Style lineStyle = Style::Horizontal;
        float lineRate = 100.0;
        float lineThick = 1.0;
        juce::Colour lineColour = juce::Colours::grey.withAlpha(0.5f);

        // 角の丸み。太さの半分を超える指定は端が欠けるので頭打ちにする。
        float cornerRadius = 2.0f;
    };

    GuiSeparator(const GuiContext& context) : GuiBaseComponent(context) {}

    // 止めた区分の中では、ほかの部品と揃えて薄く描く。
    void enablementChanged() override { repaint(); }

    void setup(const Config& c) {
        lineStyle = c.lineStyle;
        lineRate = c.lineRate;
        lineThick = c.lineThick;
        lineColour = c.lineColour;
        cornerRadius = c.cornerRadius;
    }

    void paint(juce::Graphics& g) override
    {
        g.setColour(isEnabled() ? lineColour : lineColour.withMultipliedAlpha(0.4f)); // 区切り線の色

        // 端を丸めた帯として描く。カテゴリ見出しや板と手触りを揃えるため。
        float radius = juce::jmin(cornerRadius, lineThick * 0.5f);

        if (lineStyle == Style::Horizontal) {
            // 水平線の描画 (中央の高さに引く)
            float realWidth = (float)getWidth();
            float width = realWidth * lineRate;
            float paddingX = (realWidth - width) / 2.0f;

            float y = ((float)getHeight() - lineThick) / 2.0f;

            g.fillRoundedRectangle(paddingX, y, width, lineThick, radius);
        }
        else {
            // 垂直線の描画
            float realHeight = (float)getHeight();
            float height = realHeight * lineRate;
            float paddingY = (realHeight - height) / 2.0f;

            float x = ((float)getWidth() - lineThick) / 2.0f;

            g.fillRoundedRectangle(x, paddingY, lineThick, height, radius);
        }
    }

private:
    Style lineStyle = Style::Horizontal;
    float lineRate = 100.0f;
    float lineThick = 1.0f;
    float cornerRadius = 2.0f;
    juce::Colour lineColour = juce::Colours::grey.withAlpha(0.5f);
};

// ============================================================================
// 別の窓 (3D 波形表示・生成過程プレビュー) のキー操作 (4.5.0)
// ============================================================================
namespace GuiKeys
{
	// Ctrl・Alt (Mac では Command) を伴わないか。伴うものはホストや本体のショートカットに譲る
	inline bool isPlain(const juce::KeyPress& key)
	{
		const auto mods = key.getModifiers();

		return !mods.isCtrlDown() && !mods.isAltDown() && !mods.isCommandDown();
	}

	// Ctrl (Mac では Command も) だけを伴うか
	inline bool isCtrlOnly(const juce::KeyPress& key)
	{
		const auto mods = key.getModifiers();

		return (mods.isCtrlDown() || mods.isCommandDown()) && !mods.isAltDown() && !mods.isShiftDown();
	}

	// 数値を打ち込んでいる最中か。入力欄が使わなかったキーが窓へ回ってきても、受けないようにする
	inline bool isTyping()
	{
		return dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent()) != nullptr;
	}

	// 英字のキーか (大文字・小文字を問わない)。letter は大文字で渡す
	inline bool isLetter(const juce::KeyPress& key, char letter)
	{
		// F2 などの特別なキーは、番号の下の桁が英字と重なる。文字の幅へ切り詰めずに比べる
		const int code = key.getKeyCode();

		return code == letter || code == letter + ('a' - 'A');
	}

	// 中の部品にキー入力を取らせない。コンボボックスは矢印キーで選択を変えてしまうので、
	// 窓のキー操作と取り合わないようにする。数値の打ち込み (TextEditor) はそのまま使える
	inline void leaveKeysToWindow(juce::Component& root)
	{
		for (auto* child : root.getChildren())
		{
			if (dynamic_cast<juce::TextEditor*>(child) != nullptr) continue;

			child->setWantsKeyboardFocus(false);
			leaveKeysToWindow(*child);
		}
	}

	// 押しっぱなしの繰り返しで、入り切りがばたつくのを防ぐ。離すまで 1 回だけ通す
	class Latch
	{
	public:
		bool press(int keyCode)
		{
			if (m_held == keyCode) return false;

			m_held = keyCode;

			return true;
		}

		// 離していれば、次を通す
		void refresh()
		{
			if (m_held != 0 && !juce::KeyPress::isKeyCurrentlyDown(m_held)) m_held = 0;
		}

	private:
		int m_held = 0;
	};
}
