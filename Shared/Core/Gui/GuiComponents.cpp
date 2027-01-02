#include "./GuiI18n.h"
#include <map>
#include <set>
#include "./GuiComponents.h"
#include "./GuiParamEdit.h"
#include "./GuiChecklistMenu.h"
#include "./GuiI18n.h"
#include "Shared/Core/Processor/ProcessorKeys.h"


#include "./GuiText.h"

// コンストラクタで色を受け取る
GuiWaveformPreview::GuiWaveformPreview(GuiColor::Ref background, GuiColor::Ref line, GuiColor::Ref border, GuiColor::Ref axis)
    : bgColor(background), lineColor(line), borderColor(border), axisColor(axis)
{
}

// 線を 1 本描く。
//
// もとは 1 本ぶんが paint へ直に書かれていて、最初の点だけ縦の倍率が
// 半分になっていた。切り出すついでにそろえてある。
void GuiWaveformPreview::strokeWave(juce::Graphics& g, const std::vector<float>& buffer,
    juce::Colour colour, float thickness)
{
    if (buffer.size() < 2) return;

    float halfHeight = getHeight() / 2.0f;
    float xStep = (float)getWidth() / (buffer.size() - 1);

    const float zoom = m_verticalZoom;

    auto yOf = [halfHeight, zoom](float v) { return halfHeight - (v * zoom * halfHeight * 2.0f); };

    juce::Path wavePath;

    wavePath.startNewSubPath(0.0f, yOf(buffer[0]));

    for (size_t i = 1; i < buffer.size(); ++i)
    {
        wavePath.lineTo(i * xStep, yOf(buffer[i]));
    }

    g.setColour(colour);
    g.strokePath(wavePath, juce::PathStrokeType(thickness));
}

void GuiWaveformPreview::pushBuffer(const float* data, int numSamples)
{
    if (numSamples <= 0) return;

    // 前と同じ (音が出ていなければずっと 0) なら描き直さない。毎秒 30 回、背景から描き直していた
    const bool same = (int)m_displayBuffer.size() == numSamples && std::equal(data, data + numSamples, m_displayBuffer.begin());

    if (same && !m_dryChanged) return;

    m_displayBuffer.assign(data, data + numSamples);
    m_dryChanged = false;
    repaint(); // データが来たら再描画
}

void GuiWaveformPreview::pushDryBuffer(const float* data, int numSamples)
{
    if (numSamples <= 0) return;

    if ((int)m_dryBuffer.size() == numSamples && std::equal(data, data + numSamples, m_dryBuffer.begin())) return;

    m_dryBuffer.assign(data, data + numSamples);
    m_dryChanged = true;

    // 描き直しは加工後の側から起こす。両方でやると二度描きになる。
}

void GuiWaveformPreview::paint(juce::Graphics& g)
{
    // カスタム背景色で塗りつぶし
    g.fillAll(bgColor);

    // 軸線とメモリを描画
    float xAxis = getWidth() / 8.0f;
    float yAxis = getHeight() / 8.0f;

    g.setColour(axisColor.get().withAlpha(0.8f));

    g.drawLine(0.0f, yAxis * 4.0f, xAxis * 8.0f, yAxis * 4.0f);
    g.drawLine(xAxis * 4.0f, 0.0f, xAxis * 4.0f, yAxis * 8.0f);

    g.setColour(axisColor.get().darker(0.1f).withAlpha(0.8f));

    g.drawLine(0.0f, yAxis * 2.0f, xAxis * 8.0f, yAxis * 2.0f);
    g.drawLine(0.0f, yAxis * 6.0f, xAxis * 8.0f, yAxis * 6.0f);
    g.drawLine(xAxis * 2.0f, 0.0f, xAxis * 2.0f, yAxis * 8.0f);
    g.drawLine(xAxis * 6.0f, 0.0f, xAxis * 6.0f, yAxis * 8.0f);

    g.setColour(axisColor.get().darker(0.3f).withAlpha(0.5f));

    g.drawLine(xAxis * 1.0f, 0.0f, xAxis * 1.0f, yAxis * 8.0f);
    g.drawLine(xAxis * 3.0f, 0.0f, xAxis * 3.0f, yAxis * 8.0f);
    g.drawLine(xAxis * 5.0f, 0.0f, xAxis * 5.0f, yAxis * 8.0f);
    g.drawLine(xAxis * 7.0f, 0.0f, xAxis * 7.0f, yAxis * 8.0f);

    // 加工前を先に、細く薄く描く。加工後を上に重ねて違いを見せる。
    strokeWave(g, m_dryBuffer, dryColor, 1.0f);
    strokeWave(g, m_displayBuffer, lineColor, 2.0f);

    // 1 倍以外のときは、右上に倍率を出す
    if (m_verticalZoom != 1.0f) {
        g.setColour(borderColor.get().withAlpha(0.8f));
        g.setFont(11.0f);
        g.drawText("x" + juce::String(m_verticalZoom, m_verticalZoom < 1.0f ? 2 : 1), getLocalBounds().reduced(4, 2), juce::Justification::topRight, false);
    }

    g.setColour(borderColor);
    g.drawRect(getLocalBounds(), 1);
}

void GuiWaveformPreview::setVerticalZoom(float zoom)
{
    if (zoom == m_verticalZoom) return;

    m_verticalZoom = zoom;
    repaint();
}

void GuiWaveformPreview::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (!onVerticalZoomWheel) {
        juce::Component::mouseWheelMove(e, wheel);
        return;
    }

    onVerticalZoomWheel(m_verticalZoom * std::pow(2.0f, wheel.deltaY * 2.0f));
}

// コンストラクタで色を受け取る
GuiStateView::GuiStateView(GuiColor::Ref tColor, GuiColor::Ref fColor, GuiColor::Ref bColor)
    : trueColor(tColor), falseColor(fColor), borderColor(bColor)
{
}

void GuiStateView::updateState(bool state)
{
    this->state = state;

    repaint(); // データが来たら再描画
}

void GuiStateView::paint(juce::Graphics& g)
{
    g.fillAll(this->state ? trueColor : falseColor);


    g.setColour(borderColor);
    g.drawRect(getLocalBounds(), 2);
}

void ColoredGroupComponent::setBackgroundColor(GuiColor::Ref c)
{
    backgroundColor = c;
    repaint();
}

void ColoredGroupComponent::setTitleIdle(bool idle)
{
    if (titleIdle == idle) return;

    titleIdle = idle;
    repaintTitle();
}

void ColoredGroupComponent::repaintTitle()
{
    // 影のぶんも含める
    repaint(titleChipBounds().expanded(6.0f).getSmallestIntegerContainer());
}

void ColoredGroupComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // 背景色があれば描画 (角丸で少し柔らかく)
    if (!backgroundColor.isTransparent())
    {
        g.setColour(backgroundColor);
        g.fillRoundedRectangle(bounds, 4.0f);
    }

    // ---------------- 枠 ----------------
    // 上辺は見出しの中ほどを通す。JUCE の既定描画と同じ位置関係。
    auto frame = bounds.reduced(frameInset).withTrimmedTop(titleHeight * 0.5f - frameInset);

    if (frame.getWidth() > 1.0f && frame.getHeight() > 1.0f) {
        g.setColour(findColour(juce::GroupComponent::outlineColourId));
        g.drawRoundedRectangle(frame, cornerRadius, 1.0f);
    }

    // ---------------- 見出し ----------------
    // カテゴリ見出しと同じ手触りにする。明るい帯へ黒文字を載せ、
    // 枠線より後に描くことで、線が文字の後ろを通らないようにする。
    auto title = getText();

    auto chip = titleChipBounds();

    if (title.isEmpty() || chip.isEmpty()) return;

    // 見出しの帯も面を持つので、同じ影を落とす
    chip = GuiShadow::reserve(chip);

    GuiShadow::drawRounded(g, chip, titleCornerRadius);

    // 畳んでいるときも灰にする。マウスが乗っていれば差し色へ寄せる。
    // 畳んだ見出しに乗ったときだけは明るい黄色にする
    juce::Colour chipColour = titleIdle || folded ? GuiColor::Group::TitleBgIdle : GuiColor::Group::TitleBg;

    if (titleHovered) {
        chipColour = folded ? juce::Colour(GuiColor::Group::TitleBgFoldedHover)
                            : chipColour.interpolatedWith(GuiColor::Hover::TitleTint, GuiColor::Hover::titleTintAmount);
    }

    g.setColour(chipColour);
    g.fillRoundedRectangle(chip, titleCornerRadius);

    g.setColour(GuiColor::Group::TitleText);
    g.setFont(juce::Font(juce::FontOptions(titleFontHeight)).withStyle(juce::Font::bold));

    if (!folded) {
        g.drawText(title, chip, juce::Justification::centred, true);

        return;
    }

    // 畳んだ帯は縦長なので、文字を右へ 90 度寝かせて上から下へ書く
    const auto centre = chip.getCentre();

    juce::Graphics::ScopedSaveState save(g);

    g.addTransform(juce::AffineTransform::rotation(juce::MathConstants<float>::halfPi, centre.x, centre.y));
    g.drawText(title, juce::Rectangle<float>(chip.getHeight(), chip.getWidth()).withCentre(centre),
        juce::Justification::centred, true);
}

juce::Rectangle<float> ColoredGroupComponent::titleChipBounds() const
{
    auto title = getText();

    if (title.isEmpty()) return {};

    auto bounds = getLocalBounds().toFloat();

    if (title != measuredTitle) {
        auto font = juce::Font(juce::FontOptions(titleFontHeight)).withStyle(juce::Font::bold);

        measuredTitle = title;
        measuredTitleWidth = (float)juce::GlyphArrangement::getStringWidthInt(font, title);
    }

    const float textWidth = measuredTitleWidth;

    if (folded) {
        // 縦の帯。丈は枠の内側まで
        float chipLength = juce::jmin(textWidth + titlePaddingX * 2.0f, bounds.getHeight() - titleInsetX * 2.0f);

        if (chipLength <= 0.0f) return {};

        return { bounds.getCentreX() - titleHeight * 0.5f, bounds.getY(), titleHeight, chipLength };
    }

    float chipWidth = juce::jmin(textWidth + titlePaddingX * 2.0f, bounds.getWidth() - titleInsetX * 2.0f);

    if (chipWidth <= 0.0f) return {};

    return { bounds.getX() + titleInsetX, bounds.getY(), chipWidth, titleHeight };
}

void ColoredGroupComponent::setFoldable(bool shouldFold)
{
    foldable = shouldFold;

    setMouseCursor(foldable ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void ColoredGroupComponent::setFolded(bool shouldFold)
{
    if (folded == shouldFold) return;

    folded = shouldFold;

    foldedChanged();
    repaint();
}

bool ColoredGroupComponent::hitTest(int x, int y)
{
    // 枠そのものはマウスを受けない (中身へ通す) ので、見出しの上だけ受ける。
    // 畳めない枠も、見出しの右クリックのメニューがあれば受ける
    if ((foldable || onTitleMenu != nullptr) && titleChipBounds().expanded(2.0f).contains((float)x, (float)y)) return true;

    return juce::GroupComponent::hitTest(x, y);
}

void ColoredGroupComponent::mouseDown(const juce::MouseEvent& e)
{
    // 見出しを右クリック: 「グループを非表示」と区分の開閉 (4.5.0)
    if (e.mods.isPopupMenu() && onTitleMenu != nullptr
        && titleChipBounds().expanded(2.0f).contains(e.position))
    {
        onTitleMenu();

        return;
    }

    if (foldable && e.mods.isLeftButtonDown() && onTitleClick != nullptr
        && titleChipBounds().expanded(2.0f).contains(e.position))
    {
        onTitleClick();

        // 畳むと見出しの場所が変わるので、マウスがまだ乗っているかを見直す
        updateTitleHover(getMouseXYRelative().toFloat());

        return;
    }

    juce::GroupComponent::mouseDown(e);
}

void ColoredGroupComponent::mouseEnter(const juce::MouseEvent& e)
{
    updateTitleHover(e.position);

    juce::GroupComponent::mouseEnter(e);
}

void ColoredGroupComponent::mouseMove(const juce::MouseEvent& e)
{
    updateTitleHover(e.position);

    juce::GroupComponent::mouseMove(e);
}

void ColoredGroupComponent::mouseExit(const juce::MouseEvent& e)
{
    updateTitleHover(std::nullopt);

    juce::GroupComponent::mouseExit(e);
}

void ColoredGroupComponent::updateTitleHover(std::optional<juce::Point<float>> position)
{
    const bool hovered = foldable && position.has_value()
        && titleChipBounds().expanded(2.0f).contains(*position);

    if (titleHovered == hovered) return;

    titleHovered = hovered;

    repaintTitle();
}

void GuiGroup::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        ParamEdit::showGroupMenu(ctx, *this);
        return;
    }

    ColoredGroupComponent::mouseDown(e);
}

void GuiGroup::setup(juce::Component& parent, const juce::String title)
{
    parent.addAndMakeVisible(*this);

    this->setText(title);

    GuiColor::bind(*this, juce::GroupComponent::textColourId, textColor);
    GuiColor::bind(*this, juce::GroupComponent::outlineColourId, borderColor);

    // 枠線が他のコンポーネントを削らないように最背面へ
    this->toBack();
}

void GuiLabel::setup(const Config& c)
{
    c.parent.addAndMakeVisible(*this);

    this->setText(c.title, juce::NotificationType::sendNotification);
    this->setWantsKeyboardFocus(false);
    this->setJustificationType(c.justification);

    if (c.font.has_value())
    {
        this->setFont(c.font.value());
    }

    this->bgColor = c.bgColor;

    if (!c.color.isTransparent())
    {
        GuiColor::bind(*this, juce::Label::textColourId, c.color);
    }
}

void GuiLabel::paint(juce::Graphics& g)
{
    // 地色を渡されたときだけ、カテゴリ見出しと同じ丸みで帯を敷く
    if (!bgColor.isTransparent())
    {
        g.setColour(bgColor);
        g.fillRoundedRectangle(getLocalBounds().toFloat(), guiCornerRadius);
    }

    juce::Label::paint(g);
}

// 数値欄の幅を、実際に出る文字に合わせる。
//
// 以前は 42px の決め打ちだった。周波数のように 5 桁を超える値や、小数を
// 出すものが「30000...」のように省略されていた。
void GuiSlider::updateValueBoxWidth()
{
    // 範囲の両端を、実際の書式で作ってみる。単位が付くものも含めて、
    // これが画面に出る文字そのものになる。
    auto low = getTextFromValue(getMinimum());
    auto high = getTextFromValue(getMaximum());

    auto widest = high.length() >= low.length() ? high : low;

    if (valueBoxSample.length() > widest.length()) widest = valueBoxSample;

    // 出る文字が前と同じなら幅も同じ。測り直さない。
    if (widest == measuredText) return;

    measuredText = widest;

    // 波括弧で初期化する。丸括弧だと関数の宣言として読まれてしまう。
    juce::Font font{ juce::FontOptions(CoreGuiValue::Slider::ValueBox::fontHeight) };

    int needed = (int)std::ceil(juce::GlyphArrangement::getStringWidth(font, widest))
        + CoreGuiValue::Slider::ValueBox::padding;

    int width = juce::jlimit(CoreGuiValue::Slider::ValueBox::minWidth,
        CoreGuiValue::Slider::ValueBox::maxWidth, needed);

    // 同じ幅で呼び直すと置き直しがもう一巡するので、変わるときだけ触る
    if (width == getTextBoxWidth()) return;

    setTextBoxStyle(juce::Slider::TextBoxRight, false, width,
        CoreGuiValue::Slider::ValueBox::height);
}

// ============================================================================
// つまみの N ボタンで開く、値を動かすボタンの並び
// ============================================================================
// 編集画面のいちばん上へ重ねて、つまみのすぐ下 (下に場所が無ければ上) に出す。
// 並びの外を押すか、ホイールを回すと閉じる。つまみそのものとラベルを
// 触っているあいだは閉じない (帯のドラッグや N ボタンでの閉じ直しのため)。
namespace
{
    class GuiSliderNudgePopup : public juce::Component
    {
    public:
        GuiSliderNudgePopup(GuiSlider& s, const GuiContext& ctx) : slider(s)
        {
            namespace V = CoreGuiValue::Slider::Nudge;

            const juce::Font font{ juce::FontOptions(V::popupFontHeight) };

            int width = V::popupPadding;

            for (const auto& spec : slider.nudgeSpecs())
            {
                auto b = std::make_unique<GuiTextButton>(ctx);

                b->setup({ .parent = *this, .title = spec.title, .font = font,
                    .bgColor = spec.isReset ? std::optional<GuiColor::Ref>(GuiColor::Slider::Nudge::Reset) : std::nullopt,
                    .darkenWhenPressed = true });
                b->setWantsKeyboardFocus(false);
                b->onClick = [this, spec] { slider.applyNudge(spec); };

                const int w = juce::jmax(V::popupButtonMinWidth,
                    (int)std::ceil(juce::GlyphArrangement::getStringWidth(font, spec.title)) + 10);

                b->setSize(w, V::popupButtonHeight);

                width += w + V::popupButtonGap;

                buttons.push_back(std::move(b));
            }

            width += V::popupPadding - V::popupButtonGap;

            setSize(width, V::popupButtonHeight + V::popupPadding * 2);

            juce::Desktop::getInstance().addGlobalMouseListener(&outside);
        }

        ~GuiSliderNudgePopup() override
        {
            juce::Desktop::getInstance().removeGlobalMouseListener(&outside);
        }

        int buttonCount() const { return (int)buttons.size(); }

        void paint(juce::Graphics& g) override
        {
            auto bounds = getLocalBounds().toFloat();

            g.setColour(GuiColor::Slider::Nudge::PopupBg);
            g.fillRoundedRectangle(bounds, guiCornerRadius);

            g.setColour(GuiColor::Slider::Nudge::PopupBorder);
            g.drawRoundedRectangle(bounds.reduced(0.5f), guiCornerRadius, 1.0f);
        }

        void resized() override
        {
            namespace V = CoreGuiValue::Slider::Nudge;

            int x = V::popupPadding;

            for (auto& b : buttons)
            {
                b->setTopLeftPosition(x, V::popupPadding);
                x += b->getWidth() + V::popupButtonGap;
            }
        }
    private:
        // 並びの外で押されたら閉じる
        struct Outside : public juce::MouseListener
        {
            GuiSliderNudgePopup& popup;

            explicit Outside(GuiSliderNudgePopup& p) : popup(p) {}

            void mouseDown(const juce::MouseEvent& e) override { popup.touchedSomewhere(e); }
            void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails&) override { popup.touchedSomewhere(e); }
        };

        void touchedSomewhere(const juce::MouseEvent& e)
        {
            auto* c = e.eventComponent;

            if (c == nullptr || c == this || isParentOf(c)) return;
            if (c == &slider || slider.isParentOf(c) || c == &slider.label) return;

            // 知らせの途中で自分を消さないよう、閉じるのは後で
            juce::Component::SafePointer<GuiSlider> target(&slider);

            juce::MessageManager::callAsync([target] {
                if (target != nullptr) target->hideNudgePopup();
                });
        }

        GuiSlider& slider;
        std::vector<std::unique_ptr<GuiTextButton>> buttons;
        Outside outside{ *this };
    };

    // 刻みの数字を、要るだけの桁で書く (0.5 / 0.25 / 10 など)
    juce::String formatMagnitude(double m)
    {
        for (int d = 0; d <= 6; ++d)
        {
            const double scaled = m * std::pow(10.0, d);

            if (std::abs(scaled - std::round(scaled)) < 1.0e-6 * juce::jmax(1.0, scaled)) return juce::String(m, d);
        }

        return juce::String(m, 6);
    }
}

GuiSlider::GuiSlider(const GuiContext& context) : GuiBaseComponent(context), label(context)
{
    this->setLookAndFeel(&sharedLF.get());
    this->addListener(this);
}

GuiSlider::~GuiSlider()
{
    nudgePopup.reset();

    label.removeMouseListener(&labelDragger);

    this->removeListener(this);

    // 分け合っているものを指したままにしない
    this->setLookAndFeel(nullptr);
}

void GuiSlider::resized()
{
    updateValueBoxWidth();

    juce::Slider::resized();

    if (nudgeButton == nullptr) return;

    const bool shown = isNudgeButtonShown();

    nudgeButton->setVisible(shown);

    if (!shown)
    {
        hideNudgePopup();
        return;
    }

    auto area = getLocalBounds().removeFromRight(CoreGuiValue::Slider::Nudge::buttonWidth);

    nudgeButton->setBounds(area.withSizeKeepingCentre(area.getWidth(),
        juce::jmin(area.getHeight(), CoreGuiValue::Slider::ValueBox::height)));
}

bool GuiSlider::isNudgeButtonShown() const
{
    if (nudgeButton == nullptr || !nudgeButtonWanted) return false;

    namespace V = CoreGuiValue::Slider::Nudge;

    return getWidth() >= getTextBoxWidth() + V::buttonWidth + V::buttonGap + V::minBarWidth;
}

void GuiSlider::setNudgeButtonWanted(bool wanted)
{
    if (nudgeButtonWanted == wanted) return;

    nudgeButtonWanted = wanted;

    if (!wanted) hideNudgePopup();

    // 帯と数値の枠の置き場所が変わる
    resized();
}

void GuiSlider::showNudgePopup()
{
    if (nudgePopup != nullptr) return;

    juce::Component* host = findParentComponentOfClass<juce::AudioProcessorEditor>();

    if (host == nullptr) host = getTopLevelComponent();

    if (host == nullptr || host == this) return;

    auto popup = std::make_unique<GuiSliderNudgePopup>(*this, ctx);

    if (popup->buttonCount() == 0) return;

    const auto area = host->getLocalArea(this, getLocalBounds());
    const int gap = CoreGuiValue::Slider::Nudge::buttonGap;

    // つまみの右端にそろえて下へ。下に収まらなければ上へ
    auto bounds = popup->getBounds().withPosition(area.getRight() - popup->getWidth(), area.getBottom() + gap);

    if (bounds.getBottom() > host->getHeight()) bounds.setY(area.getY() - bounds.getHeight() - gap);

    popup->setBounds(bounds.constrainedWithin(host->getLocalBounds()));

    host->addAndMakeVisible(*popup);
    popup->toFront(false);

    nudgePopup = std::move(popup);

    // 開いているあいだは、N ボタンの地を濃くする
    if (nudgeButton != nullptr) nudgeButton->setToggleState(true, juce::dontSendNotification);
}

void GuiSlider::hideNudgePopup()
{
    nudgePopup.reset();

    if (nudgeButton != nullptr) nudgeButton->setToggleState(false, juce::dontSendNotification);
}

std::vector<GuiSlider::NudgeSpec> GuiSlider::nudgeSpecs() const
{
    std::vector<NudgeSpec> out;

    const double lo = getMinimum();
    const double hi = getMaximum();
    const double span = hi - lo;

    if (span <= 0.0) return out;

    // 足し引きする幅 (小さい順) と、ボタンに出す文字
    std::vector<std::pair<double, juce::String>> steps;

    if (snapSteps > 0)
    {
        // STEPS で丸めているあいだは、刻みの倍数だけ動かす。
        // 半端な幅で動かすと、丸めで元の値へ戻されてしまう
        const double step = snapScale / snapSteps;

        auto name = [this](int k) {
            return snapSteps == 1 ? juce::String(k) : juce::String(k) + "/" + juce::String(snapSteps);
        };

        steps.push_back({ step, name(1) });

        if (step * 10.0 <= span / 2.0) steps.push_back({ step * 10.0, name(10) });
    }
    else
    {
        // 範囲の半分までの 10 の累乗を、大きいほうから 3 つまで。
        // 間隔 (整数のつまみなら 1) より細かいものは出さない
        const double interval = getInterval();

        for (int k = (int)std::floor(std::log10(span / 2.0)); (int)steps.size() < 3 && k >= -6; --k)
        {
            const double m = std::pow(10.0, k);

            if (interval > 0.0 && m < interval * (1.0 - 1.0e-9)) break;

            steps.insert(steps.begin(), { m, formatMagnitude(m) });
        }

        if (steps.empty())
        {
            const double m = interval > 0.0 ? interval : span / 10.0;

            steps.push_back({ m, formatMagnitude(m) });
        }
    }

    // 画面の数字で端を決める。N88-BASIC(86) の向きなら、内部の値は逆になる
    out.push_back({ "MIN", true, n88Displayed ? hi : lo });

    for (auto it = steps.rbegin(); it != steps.rend(); ++it) out.push_back({ "-" + it->second, false, -it->first });

    // 既定の値。パラメータを束ねていないつまみは、範囲に 0 があれば 0 へ戻す
    if (auto* param = att != nullptr ? ctx.apvts.getParameter(boundId) : nullptr)
    {
        out.push_back({ "DEF", true, (double)param->convertFrom0to1(param->getDefaultValue()), true });
    }
    else if (lo <= 0.0 && 0.0 <= hi)
    {
        out.push_back({ "0", true, n88Displayed ? lo + hi : 0.0, true });
    }

    for (const auto& [title, value] : nudgeExtras) out.push_back({ title, true, value, true });

    for (const auto& [m, title] : steps) out.push_back({ "+" + title, false, m });

    out.push_back({ "MAX", true, n88Displayed ? lo : hi });

    return out;
}

void GuiSlider::applyNudge(const NudgeSpec& spec)
{
    if (!isEnabled()) return;

    // 帯のドラッグと同じく、始まりと終わりを知らせる (Undo も 1 手に分かれる)。
    // カーブ編集は終わりの知らせで表を作り直すので、値の知らせはその前に届けておく (Sync)
    const juce::Slider::ScopedDragNotification drag(*this);

    if (spec.isSet) setValue(spec.value, juce::sendNotificationSync);
    else setDisplayedValue(getDisplayedValue() + spec.value, juce::sendNotificationSync);
}

double GuiSlider::valueForLabelDrag(double startValue, int dy, double alignStep)
{
    namespace V = CoreGuiValue::Slider::LabelDrag;

    const double lo = getMinimum();
    const double hi = getMaximum();

    if (hi <= lo) return startValue;

    const double pixels = V::pixelsForFullRange;

    // STEPS で丸めているあいだは、その刻み。キーでそろえる刻みより先に効く
    const double step = snapSteps > 0 ? snapScale / snapSteps : alignStep;

    // 範囲より粗い刻みでは、そろえる先が端しか無いので使わない
    if (step > 0.0 && step <= hi - lo)
    {
        // 画面の数字を刻みへそろえ、刻みの数で数える。
        // 刻みが粗いほど、1 刻みに長い距離を使う
        const double perStep = juce::jmax((double)V::minPixelsPerStep, pixels * step / (hi - lo));

        const double shown = n88Displayed ? lo + hi - startValue : startValue;
        const double aligned = std::round(shown / step) * step + std::round((double)dy / perStep) * step;
        const double next = juce::jlimit(lo, hi, aligned);

        return n88Displayed ? lo + hi - next : next;
    }

    // 帯の上の位置で動かす。片寄せのある範囲でも、N88-BASIC(86) の向きでも、
    // 帯を右へ動かしたのと同じ向きになる (画面の数字が増える)
    const double proportion = valueToProportionOfLength(startValue) + (double)dy / pixels;

    return proportionOfLengthToValue(juce::jlimit(0.0, 1.0, proportion));
}

double GuiSlider::labelDragAlignStep(const juce::ModifierKeys& mods) const
{
    if (snapSteps > 0) return 0.0;

    return alignStepForKeys(mods, getInterval());
}

double GuiSlider::alignStepForKeys(const juce::ModifierKeys& mods, double interval)
{
    // macOS では Command も Ctrl と同じに扱う
    const bool ctrl = mods.isCtrlDown() || mods.isCommandDown();
    const bool shift = mods.isShiftDown();

    // Alt は 100 刻み (4.3.0)。範囲が 100 より狭いつまみでは、呼ぶ側が使わない
    if (mods.isAltDown()) return 100.0;

    if (ctrl && shift) return 10.0;
    if (ctrl) return 1.0;

    if (shift)
    {
        // 0.1 刻みは実数のつまみだけ。整数のつまみでは何もしない
        const bool isReal = interval <= 0.0 || std::abs(interval - std::round(interval)) > 1.0e-9;

        return isReal ? 0.1 : 0.0;
    }

    return 0.0;
}

void GuiSlider::LabelDragger::mouseDown(const juce::MouseEvent& e)
{
    dragging = e.mods.isLeftButtonDown() && owner.isEnabled();

    if (!dragging) return;

    startValue = owner.getValue();
    anchorY = e.y;
    alignStep = owner.labelDragAlignStep(e.mods);

    // 帯のドラッグと同じく、始まりと終わりを知らせる (カーブ編集の表の作り直し・Undo の区切りなど)
    notification.emplace(owner);
}

void GuiSlider::LabelDragger::mouseDrag(const juce::MouseEvent& e)
{
    if (!dragging || !owner.isEnabled()) return;

    // キーを押したり離したりしたら、いまの位置から数え直す。
    // そうしないと、刻みが変わった瞬間に値が跳ぶ
    const double step = owner.labelDragAlignStep(e.mods);

    if (step != alignStep)
    {
        alignStep = step;
        startValue = owner.getValue();
        anchorY = e.y;
    }

    // 終わりの知らせより前に値が届くよう、知らせはその場で出す
    owner.setValue(owner.valueForLabelDrag(startValue, anchorY - e.y, alignStep), juce::sendNotificationSync);
}

void GuiSlider::LabelDragger::mouseUp(const juce::MouseEvent&)
{
    if (!std::exchange(dragging, false)) return;

    notification.reset();
}

void GuiSlider::setup(const Config& c)
{
    label.setup({ .parent = c.parent, .title = c.title, .color = c.labelColor, .bgColor = GuiColor::Label::RowBg });

    c.parent.addAndMakeVisible(*this);
    this->setSliderStyle(juce::Slider::LinearHorizontal);
    // 幅は置き場所が決まってから updateValueBoxWidth が決め直す。
    // ここでは下限で置いておく。
    this->setTextBoxStyle(juce::Slider::TextBoxRight, false,
        CoreGuiValue::Slider::ValueBox::minWidth, CoreGuiValue::Slider::ValueBox::height);

    if (!c.trackColor.isTransparent())
    {
        GuiColor::bind(*this, juce::Slider::trackColourId, c.trackColor);
    }

    if (!c.thumbColor.isTransparent())
    {
        GuiColor::bind(*this, juce::Slider::thumbColourId, c.thumbColor);
    }

    if (!c.valueBorderColor.isTransparent())
    {
        GuiColor::bind(*this, juce::Slider::textBoxOutlineColourId, c.valueBorderColor);
    }

    if (!c.valueTextColor.isTransparent())
    {
        GuiColor::bind(*this, juce::Slider::textBoxTextColourId, c.valueTextColor);
    }

    if (!c.valueHighlightColor.isTransparent())
    {
        GuiColor::bind(*this, juce::Slider::textBoxHighlightColourId, c.valueHighlightColor);
    }

    if (c.isReset)
    {
        att.reset(new SliderAttachment(ctx.apvts, c.id, *this));
        boundId = c.id;
        setComponentID(c.id);

        applyN88Display();
    }

    // ラベルを上下へドラッグして値を動かす
    label.addMouseListener(&labelDragger, false);
    label.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);

    // 右端の N ボタン。押すと値を動かすボタンの並びを開く
    if (nudgeButton == nullptr)
    {
        nudgeButton = std::make_unique<GuiTextButton>(ctx);
        nudgeButton->setup({ .parent = *this, .title = "N",
            .font = juce::Font(juce::FontOptions(CoreGuiValue::Slider::Nudge::popupFontHeight)),
            .bgColor = GuiColor::Slider::Nudge::Toggle, .darkenWhenPressed = true });
        nudgeButton->setWantsKeyboardFocus(false);
        nudgeButton->onClick = [this] {
            if (isNudgePopupShown()) hideNudgePopup();
            else showNudgePopup();
            };
        nudgeButton->setVisible(isNudgeButtonShown());
    }
}

GuiSliderSkin::GuiSliderSkin(juce::Slider& target) : slider(target), hoverWatch(target)
{
    applyColours();
    slider.setLookAndFeel(&lookAndFeel.getObject());
}

GuiSliderSkin::~GuiSliderSkin()
{
    slider.setLookAndFeel(nullptr);
}

GuiComboSkin::GuiComboSkin(juce::ComboBox& target) : box(target), hoverWatch(target)
{
    box.setLookAndFeel(&lookAndFeel.getObject());
}

GuiComboSkin::~GuiComboSkin()
{
    box.setLookAndFeel(nullptr);
}

void GuiSliderSkin::applyColours()
{
    slider.setColour(juce::Slider::trackColourId, GuiColor::Slider::Track);
    slider.setColour(juce::Slider::thumbColourId, GuiColor::Slider::Thumb);
    slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setColour(juce::Slider::textBoxOutlineColourId, GuiColor::Slider::Value::Border);
    slider.setColour(juce::Slider::textBoxTextColourId, GuiColor::Slider::Value::Text);
    slider.setColour(juce::Slider::textBoxHighlightColourId, GuiColor::Slider::Value::Highlight);
}

bool GuiSlider::isN88Target(const juce::String& id)
{
    // OPM / OPZX7 は DR / SR / SL を D1R / D2R / D1L と呼ぶ
    for (const auto& suffix : { CPK::Fm::rgAr, CPK::Fm::rgDr, CPK::Fm::rgSr, CPK::Fm::rgRr, CPK::Fm::rgSl,
        CPK::Fm::rgD1r, CPK::Fm::rgD2r, CPK::Fm::rgD1l, CPK::Fm::rgTl })
    {
        if (id.endsWith(suffix)) return true;
    }

    return false;
}

void GuiSlider::applyN88Display()
{
    // 束縛を作ると、範囲と文字の作り方はパラメータどおりに戻っている
    n88Displayed = false;

    if (att == nullptr || !ctx.audioProcessor.fmN88Display || !isN88Target(boundId)) return;

    const double lo = getMinimum();
    const double hi = getMaximum();
    const double step = getInterval() > 0.0 ? getInterval() : 1.0;

    if (hi <= lo) return;

    // 左端が最大、右端が最小。帯の塗りも、ドラッグやホイールの向きも逆になる
    setNormalisableRange(juce::NormalisableRange<double>(lo, hi,
        [](double start, double end, double p) { return end - p * (end - start); },
        [](double start, double end, double v) { return (end - v) / (end - start); },
        [step](double start, double end, double v) {
            return juce::jlimit(start, end, start + std::round((v - start) / step) * step);
        }));

    // 数字は lo + hi - 値 (0〜31 なら 31 - 値)
    textFromValueFunction = [lo, hi](double v) { return juce::String(juce::roundToInt(lo + hi - v)); };
    valueFromTextFunction = [lo, hi](const juce::String& text) { return lo + hi - text.getDoubleValue(); };

    n88Displayed = true;

    updateText();
    repaint();
}

void GuiSlider::refreshN88Display(juce::Component& root)
{
    // 先に集めてから結び直す。結び直すと値の知らせで画面が組み替わる
    // ことがあり、たどりながらだと子の並びが途中で変わってしまう
    std::vector<juce::Component::SafePointer<GuiSlider>> sliders;
    std::set<juce::Component*> visited;

    std::function<void(juce::Component&)> collect = [&](juce::Component& c) {
        if (!visited.insert(&c).second) return;

        if (auto* s = dynamic_cast<GuiSlider*>(&c)) sliders.emplace_back(s);

        for (auto* child : c.getChildren()) collect(*child);

        // タブは、開いているものの中身しか子に持たない。SETTINGS から
        // 切り替えたとき、閉じている FM のタブにも届くよう中身を直にたどる
        if (auto* tabs = dynamic_cast<juce::TabbedComponent*>(&c))
        {
            for (int i = 0; i < tabs->getNumTabs(); ++i)
            {
                if (auto* content = tabs->getTabContentComponent(i)) collect(*content);
            }
        }
    };

    collect(root);

    for (auto& s : sliders)
    {
        // 束縛を作り直すと、元の向きへ戻してから設定どおりに見せ直す
        if (s != nullptr && s->att != nullptr && isN88Target(s->boundId)) s->rebind(s->boundId);
    }
}

void GuiComboBox::setup(const Config& c)
{
    label.setup({ .parent = c.parent, .title = c.title, .color = c.labelColor, .bgColor = GuiColor::Label::RowBg });

    c.parent.addAndMakeVisible(*this);

    if (c.selectedFont.has_value()) {
        customLF.selectedFont = c.selectedFont.value();
    }

    if (c.dropdownFont.has_value()) {
        customLF.dropdownFont = c.dropdownFont.value();
    }

    if (!c.color.isTransparent())
    {
        GuiColor::bind(*this, juce::ComboBox::textColourId, c.color);
    }

    if (!c.bgColor.isTransparent())
    {
        GuiColor::bind(*this, juce::ComboBox::backgroundColourId, c.bgColor);
    }


    for (const SelectItem& item : c.items)
    {
        this->addItem(item.name, item.value);
    }

    if (c.isReset)
    {
        att.reset(new ComboBoxAttachment(ctx.apvts, c.id, *this));
        boundId = c.id;
        setComponentID(c.id);
    }

    if (c.isResized)
    {
        this->onChange = [this] { ctx.editor.resized(); };
    }
}

void GuiToggleButton::setup(const Config& c)
{
    radio = c.isRadio;
    c.parent.addAndMakeVisible(*this);

    this->setButtonText(c.title);

    this->textJustification = c.justification;

    if (c.font.has_value()) {
        this->buttonFont = c.font.value();
    }

    if (!c.color.isTransparent())
    {
        GuiColor::bind(*this, juce::ToggleButton::textColourId, c.color);
    }

    if (c.isReset) {
        att.reset(new ButtonAttachment(ctx.apvts, c.id, *this));
        boundId = c.id;
        setComponentID(c.id);
    }

    lastWatchedState = getToggleState();

    if (c.isResized) {
        this->onClick = [this] { ctx.editor.resized(); };
    }
}

void GuiToggleButton::setDimmed(bool shouldDim)
{
    if (dimmed == shouldDim) return;

    dimmed = shouldDim;

    // 押しても通らないよう、マウスを受けない。下にある板へ素通しになる。
    setInterceptsMouseClicks(!dimmed, !dimmed);

    repaint();
}

void GuiToggleButton::buttonStateChanged()
{
    juce::ToggleButton::buttonStateChanged();

    // マウスが乗っただけでも呼ばれる。入り切りが変わったときだけ知らせる。
    const bool state = getToggleState();

    if (state == lastWatchedState) return;

    lastWatchedState = state;

    for (auto& fn : toggleWatchers) {
        if (fn) fn();
    }
}

void GuiToggleButton::enablementChanged()
{
    juce::ToggleButton::enablementChanged();

    // 止めてあったあいだに捨てられた値を拾い直す。
    if (isEnabled()) syncFromParameter(true);
}

bool GuiToggleButton::keyPressed(const juce::KeyPress& key)
{
    // 薄くしてあるあいだは、スペースキーでも切り替えない。
    if (dimmed) return false;

    return juce::ToggleButton::keyPressed(key);
}

void GuiToggleButton::syncFromParameter(bool notify)
{
    if (boundId.isEmpty()) return;

    auto* param = ctx.apvts.getParameter(boundId);

    if (param == nullptr) return;

    const bool state = param->getValue() >= 0.5f;

    if (state == getToggleState()) return;

    if (isEnabled()) {
        // 押したことにはしない (パラメータへ書き戻さない)。止める処理は
        // buttonStateChanged から走る。グラフの描き直しはここで頼む。
        setToggleState(state, juce::dontSendNotification);

        if (notify && onStateChange) onStateChange();
    }
    else {
        // 止めてあると setToggleState は通らない。値の置き場へ直に入れると
        // 表示 (getToggleState) だけは合う。
        getToggleStateValue() = state;

        // 知らせは出さない。止めてある区分の中なので、戻したときに
        // 外側 (部品の setEnabled) が今の状態から引き直す。印だけ揃えて
        // おかないと、次に押したときの変化を見落とす。
        lastWatchedState = state;
    }
}

namespace
{
    // 白い枠と黒い縁を描き、その内側を返す
    juce::Rectangle<float> drawSwitchFrame(juce::Graphics& g, juce::Rectangle<float> box, float alpha, bool hovered)
    {
        const juce::Colour frame = GuiColor::ToggleButton::Box.get().withMultipliedAlpha(alpha);

        g.setColour(hovered ? GuiColor::Hover::border(frame) : frame);
        g.fillRoundedRectangle(box, 2.0f);

        g.setColour(GuiColor::ToggleButton::Edge.get().withMultipliedAlpha(alpha));
        g.fillRoundedRectangle(box.reduced(1.0f), 1.5f);

        return box.reduced(GuiToggleSwitch::frame);
    }

    // 面を塗り、下 (と右) の 1px へ影を落とす
    void drawSwitchFace(juce::Graphics& g, juce::Rectangle<float> area, juce::Colour face, juce::Colour shade, bool rightShade, bool hovered)
    {
        g.setColour(hovered ? GuiColor::Hover::face(face) : face);
        g.fillRect(area);

        g.setColour(hovered ? GuiColor::Hover::face(shade) : shade);
        g.fillRect(area.withTop(area.getBottom() - 1.0f));

        if (rightShade) g.fillRect(area.withLeft(area.getRight() - 1.0f).withTrimmedBottom(1.0f));
    }

    juce::Colour shadeOf(juce::Colour c) { return c.interpolatedWith(juce::Colours::black.withAlpha(c.getAlpha()), 0.5f); }
}

void GuiToggleSwitch::draw(juce::Graphics& g, juce::Rectangle<float> box, bool on, float alpha, bool hovered)
{
    const juce::Colour track = GuiColor::ToggleButton::Track.get().withMultipliedAlpha(alpha);
    const juce::Colour knob = GuiColor::ToggleButton::Knob.get().withMultipliedAlpha(alpha);
    auto right = drawSwitchFrame(g, box, alpha, hovered);

    // 左が 9px。ON ならつまみ、OFF なら溝
    const auto left = right.removeFromLeft(knobWidth);

    drawSwitchFace(g, left, on ? knob : track, shadeOf(on ? knob : track), false, hovered);
    drawSwitchFace(g, right, on ? track : knob, shadeOf(on ? track : knob), true, hovered);
}

void GuiToggleSwitch::drawRadio(juce::Graphics& g, juce::Rectangle<float> box, bool on, float alpha, bool hovered)
{
    const juce::Colour face = (on ? GuiColor::ToggleButton::Knob : GuiColor::ToggleButton::Track).get().withMultipliedAlpha(alpha);

    // 消えているときは、影ではなく少し明るい縁を付ける
    const juce::Colour shade = on ? shadeOf(face) : face.interpolatedWith(juce::Colours::white.withAlpha(face.getAlpha()), 0.13f);

    drawSwitchFace(g, drawSwitchFrame(g, box, alpha, hovered), face, shade, true, hovered);
}

void GuiSwitchToggle::paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool)
{
    const auto text = getButtonText();
    const auto bounds = getLocalBounds().toFloat();
    const float alpha = isEnabled() ? 1.0f : 0.5f;

    // 文字が無ければ真ん中へ置く
    const float x = text.isEmpty() ? (bounds.getWidth() - GuiToggleSwitch::width) * 0.5f : 2.0f;
    const juce::Rectangle<float> box(x, (bounds.getHeight() - GuiToggleSwitch::height) * 0.5f, GuiToggleSwitch::width, GuiToggleSwitch::height);

    GuiToggleSwitch::draw(g, box, getToggleState(), alpha, shouldDrawButtonAsHighlighted && isEnabled());

    if (text.isEmpty()) return;

    g.setColour(findColour(juce::ToggleButton::textColourId).withMultipliedAlpha(alpha));
    g.setFont(juce::Font(juce::FontOptions(juce::jmin(15.0f, bounds.getHeight() * 0.75f))));
    g.drawFittedText(text, bounds.withLeft(box.getRight() + 4.0f).toNearestInt(), juce::Justification::centredLeft, 1);
}

float GuiToggleButton::getTextWidth() const
{
    return juce::GlyphArrangement::getStringWidth(buttonFont, juce::StringRef(getButtonText()));
}

void GuiToggleButton::paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    if (!this->isVisible())
    {
        return; // 非表示なら描画しない
    }

    g.setFont(buttonFont);
    juce::String text = getButtonText();
    const float textWidth = getTextWidth();
    const float boxW = radio ? GuiToggleSwitch::radioWidth : GuiToggleSwitch::width;
    constexpr float boxH = GuiToggleSwitch::height;
    float totalWidth = boxW + labelGapW + textWidth;

    float alpha = (isEnabled() && !dimmed) ? 1.0f : 0.5f;
    juce::Colour textColor = findColour(juce::ToggleButton::textColourId);
    if (textColor.isTransparent()) textColor = juce::Colours::white; // フォールバック

    juce::Rectangle<float> bounds = getLocalBounds().toFloat();

    // 左寄せのときは左端へ余白を残す。0 から描くと四角の枠線が
    // はみ出して見切れる。
    float startX = leftMarginW;

    // Configで中央寄せ(centred)が指定されている場合、ボックスと文字のセットを中央に配置する。
    //
    // ただし環境設定で「左寄せ」を選んでいるときは、中央寄せの指定でも
    // 左端へ置く。ここで見るだけなので、切り替えは描き直しだけで効く。
    if (textJustification == juce::Justification::centred
        && ctx.audioProcessor.toggleAlign == ToggleAlign::Centred) {
        startX = std::max(0.0f, (bounds.getWidth() - totalWidth) * 0.5f);
    }

    // 1. ON/OFF ボタン。マウスが乗っているときは、それぞれの色に合わせて変える (4.3.0)
    const juce::Rectangle<float> box(startX, (bounds.getHeight() - boxH) * 0.5f, boxW, boxH);

    const bool hovered = shouldDrawButtonAsHighlighted && isEnabled() && !dimmed;

    if (radio) GuiToggleSwitch::drawRadio(g, box, getToggleState(), alpha, hovered);
    else GuiToggleSwitch::draw(g, box, getToggleState(), alpha, hovered);

    // 2. テキストの描画
    //
    // 直前でつまみを塗っているので、色を戻さないと文字までその色になる。
    g.setColour(textColor.withMultipliedAlpha(alpha));

    juce::Rectangle<float> textBounds(box.getRight() + labelGapW, 0.0f, bounds.getWidth() - box.getRight() - labelGapW, bounds.getHeight());
    g.drawFittedText(text, textBounds.toNearestInt(), juce::Justification::centredLeft, 1);
}

int GuiTextButton::gapToStandard(int side) const
{
    auto* parent = getParentComponent();

    if (parent == nullptr) return -1;

    for (int gap = 0; gap <= 1; ++gap)
    {
        const int x = side < 0 ? getX() - 1 - gap : getRight() + gap;
        auto* other = dynamic_cast<GuiTextButton*>(parent->getComponentAt(x, getBounds().getCentreY()));

        if (other != nullptr && other != this && other->standardFace && other->getParentComponent() == parent
            && other->getY() == getY() && other->getHeight() == getHeight()) return gap;
    }

    return -1;
}

void GuiTextButton::drawStandardFace(juce::Graphics& g, bool highlighted, bool down)
{
    const float alpha = isEnabled() ? 1.0f : 0.4f;
    const bool pressed = down || getToggleState();

    juce::Colour face = pressed ? GuiColor::TextButton::BgDown.get() : findColour(juce::TextButton::buttonColourId);
    juce::Colour border = GuiColor::TextButton::Border;

    if (pressed) border = border.darker(0.1f);
    else if (highlighted && isEnabled())
    {
        face = GuiColor::Hover::face(face);
        border = GuiColor::Hover::border(border);
    }

    const int leftGap = gapToStandard(-1);
    const bool left = leftGap >= 0, right = gapToStandard(1) >= 0;
    const auto area = getLocalBounds();

    juce::Path shape;

    shape.addRoundedRectangle(0.0f, 0.0f, (float)area.getWidth(), (float)area.getHeight(), guiControlRadius, guiControlRadius,
        !left, !right, !left, !right);

    // 下端の 1px だけ線の色で塗る。重ねると、薄くしたときに濃さが変わる
    const auto fill = [&](juce::Rectangle<int> part, juce::Colour colour) {
        juce::Graphics::ScopedSaveState saved(g);

        g.reduceClipRegion(part);
        g.setColour(colour.withMultipliedAlpha(alpha));
        g.fillPath(shape);
        };

    fill(area.withTrimmedBottom(1), face);
    fill(area.withTop(area.getBottom() - 1), border);

    if (left)
    {
        // 隙間があれば、その 1px へ引く (setPaintingIsUnclipped)
        g.setColour(GuiColor::TextButton::Separator);
        g.fillRect(area.withWidth(1).translated(-leftGap, 0));
    }
}

void GuiTextButton::setup(const Config& c)
{
    c.parent.addAndMakeVisible(*this);

    this->setButtonText(c.title);

    if (c.font.has_value()) {
        customFont = c.font.value();
    }

    if (!c.textColor.isTransparent())
    {
        GuiColor::bind(*this, juce::TextButton::textColourOffId, c.textColor); // 通常時
    }

    if (!c.textOnColor.isTransparent())
    {
        GuiColor::bind(*this, juce::TextButton::textColourOnId, c.textOnColor);  // 押下時
    }

    standardFace = !c.bgColor.has_value();
    setPaintingIsUnclipped(standardFace);

    const GuiColor::Ref bg = c.bgColor.value_or(GuiColor::TextButton::Bg);

    if (!bg.isTransparent())
    {
        GuiColor::bind(*this, juce::TextButton::buttonColourId, bg);
    }

    // 状態で文字色を変えるものは、今の状態に合わせておく
    enabledTextColor = c.textColor;
    disabledTextColor = c.disabledTextColor;

    applyTextColour();

    if (c.isReset) {
        att.reset(new ButtonAttachment(ctx.apvts, c.id, *this));
    }

    if (c.isResized) {
        this->onClick = [this] { ctx.editor.resized(); };
    }

    darkenWhenPressed = c.darkenWhenPressed;
}

void GuiHyperLink::setup(const Config& c)
{
    c.parent.addAndMakeVisible(*this);

    this->setButtonText(c.title);

    if (c.font.has_value())
    {
        this->setFont(c.font.value(), false);
    }

    this->setJustificationType(c.justification);

    this->setURL(c.url);

    if (!c.color.isTransparent())
    {
        GuiColor::bind(*this, juce::Label::textColourId, c.color);
    }

    if (c.isReset) {
        att.reset(new ButtonAttachment(ctx.apvts, c.id, *this));
    }

    if (c.isResized) {
        this->onClick = [this] { ctx.editor.resized(); };
    }
}

void GuiImage::setup(juce::Component& parent)
{
    parent.addAndMakeVisible(*this);
}

void GuiTableList::setup(const Config& c)
{
    c.parent.addAndMakeVisible(*this);

    this->setMultipleSelectionEnabled(c.canMultipleSelection);

    if (!c.color.isTransparent())
    {
        GuiColor::bind(*this, juce::Label::textColourId, c.color);
    }

    selectedBgColor = c.selectedBgColor;
    bgColor1 = c.bgColor1;
    bgColor2 = c.bgColor2;
}

void GuiTableList::addColumn(const juce::String& columnName, int columnId, int width)
{
    this->getHeader().addColumn(columnName, columnId, width);
}

// 行数を返す
int GuiTableList::getNumRows()
{
    // ラムダ式がセットされていればそれを呼び出し、なければ0を返す
    return onGetNumRows ? onGetNumRows() : 0;
}

// 行の背景を描画する
void GuiTableList::paintRowBackground(juce::Graphics& g, int rowNumber, int width, int height, bool rowIsSelected) {
    if (rowIsSelected) {
        g.fillAll(selectedBgColor);
    }
    else if (rowNumber % 2) {
        g.fillAll(bgColor1); // ストライプ
    }
    else {
        g.fillAll(bgColor2); // ストライプ
    }
}

void GuiTableList::paintCell(juce::Graphics& g, int rowNumber, int columnId, int width, int height, bool rowIsSelected) {
    // 自分で描くと言っているセルは任せる
    if (onPaintCell && onPaintCell(g, rowNumber, columnId, width, height, rowIsSelected)) return;

    // 文字色
    g.setColour(rowIsSelected ? GuiColor::TableRow::TextSelected : GuiColor::TableRow::Text);

    // ラムダ式からテキストを取得
    juce::String text = onGetCellText ? onGetCellText(rowNumber, columnId) : "";
    g.drawText(text, 2, 0, width - 4, height, juce::Justification::centredLeft, true);
}

// セル（行）ごとのツールチップテキストを返す処理
juce::String GuiTableList::getCellTooltip(int rowNumber, int columnId)
{
    // ラムダ式が設定されていればそれを呼び出し、なければ空文字(表示しない)を返す
    if (onGetCellTooltip != nullptr) {
        return onGetCellTooltip(rowNumber, columnId);
    }
    return juce::String();
}

void GuiTableList::cellDoubleClicked(int rowNumber, int columnId, const juce::MouseEvent& e) {
    if (onDoubleClicked) onDoubleClicked(rowNumber);
}

void GuiTableList::selectedRowsChanged(int lastRowSelected) {
    if (onSelectionChanged) onSelectionChanged(lastRowSelected);
}

void GuiTextEditor::setup(const Config& c)
{
    label.setup({ .parent = c.parent, .title = c.title, .color = c.labelColor, .bgColor = GuiColor::Label::RowBg });

    c.parent.addAndMakeVisible(*this);

    this->setMultiLine(c.isMultiLine);
    this->setReturnKeyStartsNewLine(c.isReturnKeyStartsNewLine);

    if (!c.color.isTransparent())
    {
        GuiColor::bind(*this, juce::TextEditor::textColourId, c.color);
    }

    if (!c.bgColor.isTransparent())
    {
        GuiColor::bind(*this, juce::TextEditor::backgroundColourId, c.bgColor);
    }

    if (!c.borderColor.isTransparent())
    {
        GuiColor::bind(*this, juce::TextEditor::outlineColourId, c.borderColor);
    }
}

void GuiFbSlider::setup(const GuiSlider::Config& c)
{
    GuiSlider::setup(c);
    GuiSlider::setRange(0.0, 7.0, 1.0);
}

void GuiMasterVolumeSlider::setup(const GuiSlider::Config& c)
{
    GuiSlider::setup(c);
    GuiSlider::setTextValueSuffix(CoreGuiText::MasterVol::unit); // 単位表示
}

void GuiMml::openDialog(juce::Component* owner, int opIndex, const juce::String& hintMessage,
    std::function<void(juce::String)> onApplied)
{
    // オペレーター番号は 0始まりを想定しているので +1 して表示
    auto* w = new juce::AlertWindow(
        I18n::pick(u8"MML風入力(オペレーター", u8"MML-style input (operator ") + juce::String(opIndex + 1) + ")",
        hintMessage, // ← 外から渡されたチャンネルごとのメッセージ
        juce::AlertWindow::QuestionIcon);

    w->addTextEditor("mmlInput", "", "");
    w->addButton(I18n::pick(u8"決定", u8"OK"), 1, juce::KeyPress(juce::KeyPress::returnKey, 0, 0));
    w->addButton(I18n::pick(u8"キャンセル", u8"Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey, 0, 0));

    GuiDialog::styleButtons(*w);

    // 画面が閉じたあとに答えが返ってくることがある。onApplied は音源の
    // 画面を捕まえているので、呼び手がまだ生きているかを見てから呼ぶ。
    juce::Component::SafePointer<juce::Component> safeOwner(owner);

    w->enterModalState(true, juce::ModalCallbackFunction::create([w, safeOwner, onApplied](int result) {
        if (safeOwner == nullptr) return;

        if (result == 1 && onApplied) onApplied(w->getTextEditorContents("mmlInput"));
        }), true); // deleteWhenDismissed = true になっているので w は自動で破棄されます

    if (auto* editor = w->getTextEditor("mmlInput"))
    {
        editor->grabKeyboardFocus();

        // テキストエディタ内でEnterキーが押されたら、OK(1)として終了する
        editor->onReturnKey = [w] { w->exitModalState(1); };
    }
}

void GuiMmlButton::setupMml(const MmlConfig& c)
{
    // 札を押したときの中身は、窓を出す手続きへ預けてある。
    juce::Component::SafePointer<GuiMmlButton> safeThis(this);

    this->onClick = [safeThis, c] {
        if (safeThis == nullptr) return;

        GuiMml::openDialog(safeThis, c.opIndex, c.hintMessage, c.onMmlApplied);
        };
}

void GuiCategoryLabel::setupInner(const Config& c, GuiColor::Ref background)
{
    this->captionText = c.title;
    this->detailVisible = c.detailVisible;
    this->enableChangeDetailVisible = c.enableChangeDetailVisible;
    this->bgColor = background;
    this->font = c.font.value_or(juce::Font(juce::FontOptions(16.0f, juce::Font::bold)));

    GuiLabel::setup({ .parent = c.parent, .title = this->captionText, .font = font, .justification = c.justification, .color = GuiColor::Category::Text });

    // 中身の背後へ敷く板。見出しより先に親へ入れて背面へ送る。
    c.parent.addAndMakeVisible(backdrop);
    backdrop.setVisible(false);
    backdrop.toBack();

    // 背景はこのクラスが自前で描くので、Label 側の塗りは切っておく
    this->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);

    // 切り替え可能なときは、表示・非表示をトグルする
    if (this->enableChangeDetailVisible) {
        this->onClick = [this] {
            this->detailVisible = !this->detailVisible;

            this->repaint();

            ctx.editor.resized();
            };
    }
}

void GuiCategoryLabel::rememberDetailVisible(std::set<juce::String>& openKeys, const juce::String& key)
{
    this->detailVisible = openKeys.count(key) > 0;

    auto toggle = this->onClick;

    this->onClick = [this, &openKeys, key, toggle] {
        if (toggle) toggle();

        if (this->detailVisible) openKeys.insert(key);
        else openKeys.erase(key);
        };
}

void GuiCategoryLabel::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        ParamEdit::showCategoryMenu(*this);
        return;
    }

    GuiLabel::mouseDown(e);
}

void GuiCategoryLabel::mouseEnter(const juce::MouseEvent& e)
{
    if (onClick != nullptr) repaint();

    GuiLabel::mouseEnter(e);
}

void GuiCategoryLabel::mouseExit(const juce::MouseEvent& e)
{
    if (onClick != nullptr) repaint();

    GuiLabel::mouseExit(e);
}

void GuiCategoryLabel::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    if (bounds.isEmpty()) return;

    // ---------------- 背景 ----------------
    // 影のぶんだけ右下を空けてから描く
    bounds = GuiShadow::reserve(bounds);

    GuiShadow::drawRounded(g, bounds, cornerRadius);

    // 押して開閉できる見出しは、マウスが乗っていれば差し色へ寄せる
    const bool hovered = onClick != nullptr && isMouseOver();

    g.setColour(hovered ? bgColor.get().interpolatedWith(GuiColor::Hover::TitleTint, GuiColor::Hover::titleTintAmount) : bgColor.get());
    g.fillRoundedRectangle(bounds, cornerRadius);

    auto textArea = bounds.reduced(paddingX, 0.0f);

    // ---------------- 開閉マーカー ----------------
    // 位置は左端固定。開いているときはピンク、閉じているときは黒。
    if (enableChangeDetailVisible) {
        float side = juce::jmin(markerSize, bounds.getHeight() - 4.0f);

        juce::Rectangle<float> marker(
            bounds.getX() + paddingX,
            bounds.getCentreY() - side * 0.5f,
            side,
            side);

        g.setColour(detailVisible ? GuiColor::Category::MarkerOpen : GuiColor::Category::MarkerClosed);
        g.fillRoundedRectangle(marker, 1.5f);

        g.setColour(GuiColor::Category::MarkerBorder);
        g.drawRoundedRectangle(marker, 1.5f, 1.0f);

        textArea.removeFromLeft(side + paddingX);
    }

    // ---------------- 見出し ----------------
    g.setColour(*textColour);
    g.setFont(font);
    g.drawText(captionText, textArea, getJustificationType(), false);
}

// ----------------------------------------------------------------------------
// マウスが乗っている区分の板 (4.3.0)
// ----------------------------------------------------------------------------
// 板はマウスを受けないので、画面全体のマウスの動きを 1 か所で受けて、
// 乗っている板を探す。板ができているあいだだけ受ける。
struct GuiCategoryBackdropHover : private juce::MouseListener
{
    std::vector<GuiCategoryBackdrop*> backdrops;
    GuiCategoryBackdrop* current = nullptr;

    // update の作業場所 (出来事のたびに確保しない)
    std::vector<GuiCategoryBackdrop*> candidates;

    static GuiCategoryBackdropHover& get()
    {
        static GuiCategoryBackdropHover instance;
        return instance;
    }

    void add(GuiCategoryBackdrop* b)
    {
        if (backdrops.empty()) juce::Desktop::getInstance().addGlobalMouseListener(this);

        backdrops.push_back(b);
    }

    void remove(GuiCategoryBackdrop* b)
    {
        std::erase(backdrops, b);

        if (current == b) current = nullptr;

        if (backdrops.empty()) juce::Desktop::getInstance().removeGlobalMouseListener(this);
    }

    // 板が画面に出ていて (隠れたタブ・畳んだ枠の中ではなく)、マウスが板の範囲にあるか
    static bool covers(GuiCategoryBackdrop& b, juce::Point<float> screenPos)
    {
        if (b.getParentComponent() == nullptr) return false;

        // isShowing はデスクトップに載っていない木では偽になるので、親までの見え方だけを見る
        for (auto* c = static_cast<juce::Component*>(&b); c != nullptr; c = c->getParentComponent()) {
            if (!c->isVisible()) return false;
        }

        return b.getLocalBounds().toFloat().contains(b.getLocalPoint(nullptr, screenPos));
    }

    // マウスの下にある部品。送り棒で隠れた場所や、手前の別の窓に重なった場所では nullptr。
    // 部品の木を降りるのは重いので、1 回の出来事につき窓ごとに 1 回だけ求める
    static juce::Component* componentUnder(juce::Component* top, juce::Point<float> screenPos)
    {
        if (top->isOnDesktop()) {
            auto* front = juce::Desktop::getInstance().findComponentAt(screenPos.roundToInt());

            if (front == nullptr || front->getTopLevelComponent() != top) return nullptr;
        }

        return top->getComponentAt(top->getLocalPoint(nullptr, screenPos).roundToInt());
    }

    void update(juce::Point<float> screenPos)
    {
        // 範囲に入った板を、小さい順に並べる。大区分の板は中の小区分の板も覆うので、
        // その場所の部品が板と同じ親の中にある板のうち、いちばん小さいものを選ぶ
        candidates.clear();

        for (auto* b : backdrops) {
            if (covers(*b, screenPos)) candidates.push_back(b);
        }

        std::sort(candidates.begin(), candidates.end(), [](const GuiCategoryBackdrop* a, const GuiCategoryBackdrop* b) {
            return a->getWidth() * a->getHeight() < b->getWidth() * b->getHeight();
        });

        GuiCategoryBackdrop* best = nullptr;
        juce::Component* probedTop = nullptr;
        juce::Component* under = nullptr;

        for (auto* b : candidates) {
            auto* top = b->getTopLevelComponent();

            if (top != probedTop) {
                probedTop = top;
                under = componentUnder(top, screenPos);
            }

            auto* parent = b->getParentComponent();

            if (under != nullptr && (under == parent || parent->isParentOf(under))) {
                best = b;
                break;
            }
        }

        if (best == current) return;

        if (current != nullptr) {
            current->hovered = false;
            current->repaint();
        }

        current = best;

        if (current != nullptr) {
            current->hovered = true;
            current->repaint();
        }
    }

    void refresh() { update(juce::Desktop::getInstance().getMainMouseSource().getScreenPosition()); }

    void mouseMove(const juce::MouseEvent&) override { refresh(); }
    // 引いているあいだは板を変えない (つまみを引くたびに探さない)
    void mouseDrag(const juce::MouseEvent&) override {}
    void mouseEnter(const juce::MouseEvent&) override { refresh(); }
    void mouseExit(const juce::MouseEvent&) override { refresh(); }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override { refresh(); }
};

GuiCategoryBackdrop::GuiCategoryBackdrop()
{
    setInterceptsMouseClicks(false, false);

    GuiCategoryBackdropHover::get().add(this);
}

GuiCategoryBackdrop::~GuiCategoryBackdrop()
{
    GuiCategoryBackdropHover::get().remove(this);
}

void GuiCategoryBackdrop::updateHover(juce::Point<float> screenPos)
{
    GuiCategoryBackdropHover::get().update(screenPos);
}

// ----------------------------------------------------------------------------
// カテゴリの中身に敷く板
// ----------------------------------------------------------------------------
// 見出しを置いた時点では中身の高さが分からないので、次の見出しが置かれた
// ときに 1 つ前の板を閉じる、という繋ぎ方にしてある。最後の 1 枚は欄の
// 終わり (GuiScrollGroup::setContentHeight) で閉じる。
namespace
{
    // 親コンポーネントごとに「まだ下端が決まっていない板」を覚えておく。
    // レイアウトはメッセージスレッドでしか走らないので単純な map でよい。
    std::map<juce::Component*, GuiCategoryLabel*> g_pendingBackdrops;
}

void GuiCategoryLabel::beginBackdrop(const juce::Rectangle<int>& contentArea)
{
    auto* parent = getParentComponent();

    if (parent == nullptr) return;

    if (!isOpen()) {
        backdrop.setVisible(false);
        return;
    }

    // 上端だけ決めておく。高さは closePending で入る。
    // 板は見出しと同じ幅。中身はこのあと内側へ寄せるので、左右に余白ができる。
    backdrop.setBounds(contentArea.getX(), contentArea.getY(), contentArea.getWidth(), 0);
    backdrop.setVisible(false);

    // 大区分の板は、中の小区分の見出しで閉じられては困る。
    // 閉じ待ちへは入れず、endMajor で閉じる。
    if (major) return;

    g_pendingBackdrops[parent] = this;
}


// 隠している見出しの板を片付ける。閉じ待ちに登録したままだと、
// 次の見出しのところで自分の板が閉じられてしまう。
void GuiCategoryLabel::hideBackdrop()
{
    backdrop.setVisible(false);
    if (labelRow != nullptr) labelRow->setVisible(false);

    auto* parent = getParentComponent();

    if (parent == nullptr) return;

    auto it = g_pendingBackdrops.find(parent);

    if (it != g_pendingBackdrops.end() && it->second == this) {
        g_pendingBackdrops.erase(it);
    }
}

void GuiCategoryLabel::setLabelRow(std::unique_ptr<juce::Component> row)
{
    labelRow = std::move(row);

    if (auto* parent = getParentComponent(); parent != nullptr && labelRow != nullptr) parent->addChildComponent(*labelRow);
}

void GuiCategoryLabel::layoutLabelRow(juce::Rectangle<int>& rect)
{
    if (labelRow == nullptr) return;

    const bool shown = isVisible() && isOpen();

    labelRow->setVisible(shown);

    if (!shown) return;

    labelRow->setBounds(rect.removeFromTop(CoreGuiValue::LabelRow::totalHeight));
    rect.removeFromTop(CoreGuiValue::LabelRow::gap);
}

// 見出しごと消したときに、行だけが残らないようにする。出すのは layoutLabelRow
void GuiCategoryLabel::visibilityChanged()
{
    GuiLabel::visibilityChanged();

    if (labelRow != nullptr && !isVisible()) labelRow->setVisible(false);
}

bool GuiCategoryLabel::closePending(juce::Component* parent, int bottom)
{
    if (parent == nullptr) return false;

    auto it = g_pendingBackdrops.find(parent);

    if (it == g_pendingBackdrops.end()) return false;

    auto* label = it->second;

    g_pendingBackdrops.erase(it);

    if (label == nullptr) return false;

    auto b = label->backdrop.getBounds();

    // 次の見出しにくっつくと、板が下のカテゴリのものに見えてしまう。
    int height = (bottom - gapBelow) - b.getY();

    if (height <= 0) {
        label->backdrop.setVisible(false);
        return true;
    }

    label->backdrop.setBounds(b.getX(), b.getY(), b.getWidth(), height);
    label->backdrop.setVisible(true);
    label->backdrop.toBack();

    return true;
}


void GuiCategoryLabel::setup(const Config& c)
{
    setupInner(c, c.color);
}

void GuiCategoryLabel::setupHwCategory(const Config& c)
{
    setupInner(c, GuiColor::Category::HwBg);
}

void GuiCategoryLabel::setupSwCategory(const Config& c)
{
    setupInner(c, GuiColor::Category::SwBg);
}

void GuiCategoryLabel::setupSwAmpCategory(const Config& c)
{
    setupInner(c, GuiColor::Category::SwAmpBg);
}

void GuiCategoryLabel::setupSwPitchCategory(const Config& c)
{
    setupInner(c, GuiColor::Category::SwPitchBg);
}

void GuiCategoryLabel::setupSwLfoCategory(const Config& c)
{
    setupInner(c, GuiColor::Category::SwLfoBg);
}

void GuiCategoryLabel::setupTapAmpCategory(const Config& c)
{
    setupInner(c, GuiColor::Category::TapAmpBg);
}

void GuiCategoryLabel::setupTapPitchCategory(const Config& c)
{
    setupInner(c, GuiColor::Category::TapPitchBg);
}

void GuiCategoryLabel::setupParamCategory(const Config& c)
{
    setupInner(c, GuiColor::Category::ParamBg);
}

void GuiCategoryLabel::setupOtherCategory(const Config& c)
{
    setupInner(c, GuiColor::Category::OtherBg);
}

void GuiCategoryLabel::setupFxCategory(const Config& c)
{
    setupInner(c, GuiColor::Category::FxBg);

    textColour = &GuiColor::Category::FxText;
}

void GuiCategoryLabel::setupCategory(const Config& c, GuiColor::Ref bgColor)
{
    setupInner(c, bgColor);
}

void GuiCategoryLabel::setupMajorCategory(const Config& c)
{
    this->major = true;

    setupInner(c, GuiColor::Category::MajorBg);
}

void GuiCategoryLabel::endMajor(juce::Rectangle<int>& rect)
{
    // 隠しているか閉じているときは、中身を寄せていないので戻すものも無い。
    if (!isOpen()) {
        backdrop.setVisible(false);

        return;
    }

    const int pad = contentPadding;

    // 最後の小区分の板をここで閉じる。閉じたときは、その中身のために
    // 内側へ寄せていた幅を戻す。
    if (closePending(getParentComponent(), rect.getY())) {
        rect.setX(rect.getX() - pad);
        rect.setWidth(rect.getWidth() + pad * 2);
    }

    // 小区分の板の下端から少し離して、大区分の板を閉じる。
    rect.removeFromTop(pad);

    auto b = backdrop.getBounds();

    int height = (rect.getY() - gapBelow) - b.getY();

    if (height > 0) {
        backdrop.setBounds(b.getX(), b.getY(), b.getWidth(), height);
        backdrop.setVisible(true);

        // 小区分の板より後ろへ回す。小区分の板は先に閉じてあるので、
        // ここで回せば必ず一番後ろになる。
        backdrop.toBack();
    }
    else {
        backdrop.setVisible(false);
    }

    // 大区分の中身のために寄せていた幅を戻す。
    rect.setX(rect.getX() - pad);
    rect.setWidth(rect.getWidth() + pad * 2);
}

void closeCategoryBackdrops(juce::Component* parent, int bottom)
{
    GuiCategoryLabel::closePending(parent, bottom);
}

void GuiDialog::applyTheme()
{
    // ここだけは共有の LookAndFeel を直接触っている。
    //
    // JUCE の AlertWindow は TopLevelWindow なので、親をたどらず
    // 既定の LookAndFeel を見る。showMessageBoxAsync に部品を渡しても
    // 位置合わせに使われるだけで、色には効かない。
    // つまり、自前の LookAndFeel を差し込めるのは自分で new した
    // ダイアログだけで、JUCE が中で作る確認・警告のダイアログには届かない。
    //
    // 既定を自前のものに差し替える手もあるが、プラグインが外されたあとに
    // 消えたオブジェクトを指したままになるので、そちらの方が危ない。
    // すべてのダイアログを自前で組み直すまでは、この形のままにしておく。
    auto& lf = juce::LookAndFeel::getDefaultLookAndFeel();

    lf.setColour(juce::AlertWindow::backgroundColourId, GuiColor::Palette::OffWhite);
    lf.setColour(juce::AlertWindow::textColourId, GuiColor::Palette::OffBlack);
    lf.setColour(juce::AlertWindow::outlineColourId, GuiColor::Palette::OffBlack);

    // 文章や入力欄も明るい地に黒文字で揃える
    lf.setColour(juce::Label::textColourId, GuiColor::Palette::OffBlack);
    lf.setColour(juce::TextEditor::backgroundColourId, GuiColor::Palette::OffWhite);
    lf.setColour(juce::TextEditor::textColourId, GuiColor::Palette::OffBlack);
    lf.setColour(juce::TextEditor::outlineColourId, GuiColor::Palette::OffBlack);
    lf.setColour(juce::TextEditor::highlightedTextColourId, GuiColor::Palette::OffBlack);

    // ボタンの既定は決定ボタンの色にしておく。警告のように OK が 1 つしか
    // 無いダイアログは中でボタンが作られ、あとから触れないため。
    lf.setColour(juce::TextButton::buttonColourId, GuiColor::Palette::DialogOkBackBlue);
    lf.setColour(juce::TextButton::textColourOffId, GuiColor::Palette::OffBlack);
    lf.setColour(juce::TextButton::textColourOnId, GuiColor::Palette::OffBlack);

    // JUCE はボタンの枠を ComboBox の枠色で描く。
    // 画面側のコンボボックスは自前の LookAndFeel を持つので影響しない。
    lf.setColour(juce::ComboBox::outlineColourId, GuiColor::Palette::OffBlack);

    // JUCE が中で開くメニュー (ダイアログの入力欄の右クリックなど) も色を揃える
    lf.setColour(juce::PopupMenu::backgroundColourId, GuiColor::PopupMenu::Bg);
    lf.setColour(juce::PopupMenu::textColourId, GuiColor::PopupMenu::Text);
    lf.setColour(juce::PopupMenu::headerTextColourId, GuiColor::PopupMenu::Text);
    lf.setColour(juce::PopupMenu::highlightedBackgroundColourId, GuiColor::PopupMenu::SelectedBg);
    lf.setColour(juce::PopupMenu::highlightedTextColourId, GuiColor::PopupMenu::SelectedText);
}

void GuiDialog::styleButtons(juce::AlertWindow& window)
{
    int index = 0;

    for (int i = 0; i < window.getNumChildComponents(); ++i)
    {
        auto* button = dynamic_cast<juce::TextButton*>(window.getChildComponent(i));

        if (button == nullptr) continue;

        // 先に addButton した方を決定として扱う。子は追加した順に並ぶ。
        button->setColour(juce::TextButton::buttonColourId,
            (index == 0) ? GuiColor::Palette::DialogOkBackBlue : GuiColor::Palette::OffWhite);

        ++index;
    }
}

// ============================================================================
// 区分の開閉のチェックリスト (4.5.0)
// ============================================================================
namespace
{
    // キャンバスの中の区分の見出しを、上から順に集める。簡易表示モードで
    // 隠しているもの・押して開閉できないものは入れない
    std::vector<GuiCategoryLabel*> collectCategories(juce::Component& canvas)
    {
        std::vector<GuiCategoryLabel*> found;

        std::function<void(juce::Component&)> walk = [&](juce::Component& parent) {
            for (auto* child : parent.getChildren()) {
                if (auto* cat = dynamic_cast<GuiCategoryLabel*>(child)) {
                    if (cat->canChangeDetailVisible() && !cat->isHidden() && cat->isVisible()) found.push_back(cat);
                }

                walk(*child);
            }
            };

        walk(canvas);

        std::stable_sort(found.begin(), found.end(), [&](GuiCategoryLabel* a, GuiCategoryLabel* b) {
            return canvas.getLocalPoint(a, juce::Point<int>()).y < canvas.getLocalPoint(b, juce::Point<int>()).y;
            });

        return found;
    }
}

bool GuiScrollGroup::isOutsideCategories(juce::Point<int> canvasPoint) const
{
    auto& canvas = const_cast<juce::Component&>(static_cast<const juce::Component&>(contentCanvas));

    for (auto* cat : collectCategories(canvas)) {
        const auto label = canvas.getLocalArea(cat->getParentComponent(), cat->getBounds());
        const auto backdrop = canvas.getLocalArea(cat->getParentComponent(), cat->backdropBounds());

        if (label.contains(canvasPoint) || backdrop.contains(canvasPoint)) return false;
    }

    return true;
}

void GuiScrollGroup::showCategoryMenu(std::vector<GuiChecklistMenu::Action> leading)
{
    auto cats = collectCategories(contentCanvas);

    if (cats.empty()) {
        if (!leading.empty()) GuiChecklistMenu::show({}, {}, {}, std::move(leading));

        return;
    }

    std::vector<GuiChecklistMenu::Check> checks;

    // 開き具合を変えたら並べ直す。エディタを閉じたあとに押されたら (枠が消えていれば) 何もしない
    juce::Component::SafePointer<GuiScrollGroup> self(this);
    GuiEditorHost* editor = &ctx.editor;

    auto relayout = [self, editor] { if (self != nullptr) editor->resized(); };

    for (auto* cat : cats) {
        juce::Component::SafePointer<GuiCategoryLabel> safe(cat);

        checks.push_back({
            .name = cat->getCaption(),
            .isOn = [safe] { return safe != nullptr && safe->isDetailVisible(); },
            .set = [safe, relayout](bool on) {
                if (safe == nullptr) return;

                safe->setDetailVisible(on);
                safe->repaint();

                relayout();
                },
            });
    }

    std::vector<juce::Component::SafePointer<GuiCategoryLabel>> all;

    for (auto* cat : cats) all.emplace_back(cat);

    auto setAll = [all, relayout](bool on) {
        for (auto& cat : all) {
            if (cat == nullptr) continue;

            cat->setDetailVisible(on);
            cat->repaint();
        }

        relayout();
        };

    // 見出しの右クリックから出すときは、見出しの名前を重ねて出さない
    const auto title = leading.empty() ? getText() : juce::String();

    GuiChecklistMenu::show(title, std::move(checks), {
        { I18n::pick(u8"すべての区分を開く", u8"Open all sections"), [setAll] { setAll(true); } },
        { I18n::pick(u8"すべての区分を閉じる", u8"Close all sections"), [setAll] { setAll(false); } },
        }, std::move(leading));
}

void flushPendingValues(juce::Component& root)
{
    // 先に集めてから届ける。届けると画面が組み替わることがある
    std::vector<juce::Component::SafePointer<juce::Component>> targets;

    std::function<void(juce::Component&)> collect = [&](juce::Component& c) {
        if (dynamic_cast<GuiSlider*>(&c) != nullptr || dynamic_cast<GuiComboBox*>(&c) != nullptr) targets.emplace_back(&c);

        for (auto* child : c.getChildren()) collect(*child);
    };

    collect(root);

    for (auto& target : targets)
    {
        if (auto* slider = dynamic_cast<GuiSlider*>(target.getComponent())) slider->flushToAttachment();
        else if (auto* combo = dynamic_cast<GuiComboBox*>(target.getComponent())) combo->flushToAttachment();
    }
}
