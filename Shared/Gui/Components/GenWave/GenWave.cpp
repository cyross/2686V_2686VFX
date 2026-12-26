#include "./GenWave.h"

#include "Shared/Core/Editor/EditorStageWaveText.h"
#include "Shared/Core/Editor/EditorWave3DText.h"
#include "Shared/Core/Gui/GuiColor.h"

GuiGenWave::GuiGenWave(const GuiContext& context) : ctx(context),
    m_touchWatch(context.apvts.processor, context.audioProcessor.undoManager, context.audioProcessor.paramTouches)
{
}

GuiGenWave::~GuiGenWave()
{
    m_windows.clear();
    m_wave3d = nullptr;
}

void GuiGenWave::setup(juce::Component& parent)
{
    parent.addAndMakeVisible(*this);

    title.setText(EditorGuiText::StageWave::panelTitle, juce::dontSendNotification);
    title.setJustificationType(juce::Justification::centred);
    GuiColor::bind(title, juce::Label::textColourId, GuiColor::Label::Text);
    addAndMakeVisible(title);

    // 3D 波形表示は緑、生成過程プレビューは赤。MIDI ランプの右の写しも同じ
    const auto style = [](juce::TextButton& b, GuiColor::Ref bg) {
        GuiColor::bind(b, juce::TextButton::buttonColourId, bg);
        GuiColor::bind(b, juce::TextButton::textColourOffId, GuiColor::GenWave::GenerateText);
        GuiColor::bind(b, juce::TextButton::textColourOnId, GuiColor::GenWave::GenerateText);
    };

    for (auto* b : { &openBtn, &stageShortBtn }) {
        style(*b, GuiColor::GenWave::StageOpenBg);
        b->setTooltip(EditorGuiText::StageWave::openTooltip);
        b->onClick = [this] { openAnotherWindow(); };
    }

    for (auto* b : { &closeAllBtn, &closeAllShortBtn }) {
        style(*b, GuiColor::GenWave::StageOpenBg);
        b->setTooltip(EditorGuiText::StageWave::closeAllTooltip);
        b->onClick = [this] { setWindowOpen(false); };
    }

    for (auto* b : { &wave3dBtn, &wave3dShortBtn }) {
        style(*b, GuiColor::GenWave::Wave3DOpenBg);
        b->setTooltip(EditorGuiText::Wave3D::openTooltip);
        b->onClick = [this] { setWave3DOpen(!isWave3DOpen()); };
    }

    addAndMakeVisible(wave3dBtn);
    addAndMakeVisible(openBtn);
    addAndMakeVisible(closeAllBtn);

    openBtn.setButtonText(EditorGuiText::StageWave::open);
    closeAllBtn.setButtonText(EditorGuiText::StageWave::closeAll);

    wave3dShortBtn.setButtonText(EditorGuiText::Wave3D::openShort);
    stageShortBtn.setButtonText(EditorGuiText::StageWave::openShort);
    closeAllShortBtn.setButtonText(EditorGuiText::StageWave::closeAllShort);

    // エディタにはあとからタブのページが重なるので、写しは常に上に置く (下に隠れると押せない)
    for (auto* b : { &wave3dShortBtn, &stageShortBtn, &closeAllShortBtn }) {
        b->setAlwaysOnTop(true);
        parent.addAndMakeVisible(*b);
    }

    updateButton();
}

void GuiGenWave::layout(int x, int y, int width)
{
    setBounds(x, y, width, totalHeight);
}

void GuiGenWave::resized()
{
    title.setBounds(0, separatorGap, getWidth(), labelHeight);
    // 上が 3D 波形表示、下が生成過程プレビュー (4.5.0 で入れ替えた)
    wave3dBtn.setBounds(0, separatorGap + labelHeight + gap, getWidth(), buttonHeight);
    openBtn.setBounds(0, wave3dBtn.getBottom() + gap, getWidth(), buttonHeight);
    closeAllBtn.setBounds(0, openBtn.getBottom() + gap, getWidth(), buttonHeight);
}

void GuiGenWave::layoutShortcuts(int lampRight, int y, int height)
{
    int x = lampRight + shortcutGap;

    wave3dShortBtn.setBounds(x, y, shortcutWidth, height);
    x += shortcutWidth + shortcutGap;
    stageShortBtn.setBounds(x, y, shortcutWidth, height);
    x += shortcutWidth + shortcutGap;
    closeAllShortBtn.setBounds(x, y, shortcutWidth, height);
}

void GuiGenWave::setShortcutsVisible(bool visible)
{
    wave3dShortBtn.setVisible(visible);
    stageShortBtn.setVisible(visible);
    closeAllShortBtn.setVisible(visible);
}

// 見出しの上に横の区切り線 (オフホワイト) を引く。上下に separatorPad の余裕
void GuiGenWave::paint(juce::Graphics& g)
{
    g.setColour(GuiColor::GenWave::GroupDivider);
    g.fillRect(0, separatorPad, getWidth(), separatorHeight);
}

void GuiGenWave::setWindowOpen(bool open)
{
    if (!open)
    {
        m_windows.clear();
        updateButton();
        return;
    }

    if (isWindowOpen()) m_windows.back()->toFront(true);
    else openAnotherWindow();
}

void GuiGenWave::openAnotherWindow()
{
    juce::Component::SafePointer<GuiGenWave> safe(this);

    // タイトルの通し番号。開いているあいだは変えず、全部閉じたら 1 へ戻る
    const int number = m_windows.empty() ? 1 : m_windows.back()->number() + 1;

    auto window = std::make_unique<GuiStageWaveWindow>(ctx, number, std::function<void()>{});
    auto* opened = window.get();

    // 閉じるボタンからは、窓を捨てる前に呼び出し元を抜けるよう、後で閉じる
    opened->onClose = [safe, opened] {
        juce::MessageManager::callAsync([safe, opened] {
            if (safe != nullptr) safe->closeWindow(opened);
        });
    };

    // どれかの窓で設定を変えたら、ほかの窓も揃える
    opened->content().onSettingsChanged = [this, opened] {
        for (auto& other : m_windows) {
            if (other.get() != opened) other->content().adoptSettings(opened->content());
        }
    };

    auto* last = m_windows.empty() ? nullptr : m_windows.back().get();

    // 前の窓に重ならないよう、少しずらして開く
    if (last != nullptr)
    {
        opened->setBounds(last->getBounds().translated(windowStep, windowStep).constrainedWithin(
            juce::Desktop::getInstance().getDisplays().getDisplayForRect(last->getBounds())->userArea));
    }

    m_windows.push_back(std::move(window));

    opened->setVisible(true);
    opened->toFront(true);

    // 1 つめは、触った履歴があればすぐ作る (自動生成が入っているとき)。2 つめからは前の窓と同じものを見せる
    if (last == nullptr) opened->content().generateOnOpen();
    else opened->content().adoptAll(last->content());

    updateButton();
}

void GuiGenWave::closeWindow(const GuiStageWaveWindow* window)
{
    // 待っているあいだに「全閉」で消えていることがある (番地を比べるだけで、中は見ない)
    std::erase_if(m_windows, [window](const auto& w) { return w.get() == window; });

    updateButton();
}

void GuiGenWave::setWave3DOpen(bool open)
{
    if (open == isWave3DOpen()) {
        if (open) m_wave3d->toFront(true);

        return;
    }

    if (open)
    {
        juce::Component::SafePointer<GuiGenWave> safe(this);

        // 閉じるボタンからは、窓を捨てる前に呼び出し元を抜けるよう、後で閉じる
        m_wave3d = std::make_unique<GuiWave3DWindow>(ctx, [safe] {
            juce::MessageManager::callAsync([safe] {
                if (safe != nullptr) safe->setWave3DOpen(false);
            });
        });

        m_wave3d->setVisible(true);
        m_wave3d->toFront(true);
    }
    else
    {
        m_wave3d = nullptr;
    }

    updateButton();
}

void GuiGenWave::requestGenerate()
{
    setWindowOpen(true);

    for (auto& window : m_windows) window->content().requestGenerate();
}

void GuiGenWave::updateButton()
{
    closeAllBtn.setEnabled(isWindowOpen());
    closeAllShortBtn.setEnabled(isWindowOpen());
    wave3dBtn.setButtonText(isWave3DOpen() ? EditorGuiText::Wave3D::close : EditorGuiText::Wave3D::open);
}
