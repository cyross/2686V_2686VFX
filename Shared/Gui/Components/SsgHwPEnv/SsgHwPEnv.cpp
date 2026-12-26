#include "./SsgHwPEnv.h"

#include "../FileLabel/FileLabel.h"
#include "Shared/Core/Editor/EditorParamBrowserText.h"

#include "Shared/Core/Gui/GuiRefresh.h"

#include "../../../Core/Io/ParamFile.h"

#include "../WavePreview/WavePreviewSource.h"

#include "Shared/Effect/Envelope/Pitch/SsgHw/EnvSsgHw.h"

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "Shared/Core/Const/ConstGlobal.h"
#include "../SsgHwEnv/SsgHwEnvItems.h"
#include "../../../Core/Const/ConstFileValues.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat ssgHwPEnvFormat{ "ssgHwPEnv", 1 };
}

void GuiComponentSsgHwPEnv::setupComponent(juce::Component& parent, const juce::String& code, int &tabOrder,
    GuiColor::Ref categoryBg)
{
    cat.setupCategory({
        .parent = parent,
        .title = juce::String("") + "SSG HW PITCH ENV",
        .enableChangeDetailVisible = true
        }, categoryBg);

    envEnableButton.setup({ .parent = parent, .id = code + CPK::SsgHwPEnv::enable, .title = "Enable", .isReset = true});
    envEnableButton.setWantsKeyboardFocus(true);
    envEnableButton.setExplicitFocusOrder(++tabOrder);

    // 波形の折り返しで生じる段差は、ピッチだとそのまま音程の飛びになる。
    // 出力を鈍らせて和らげるスイッチ
    smoothEnableButton.setup({ .parent = parent, .id = code + CPK::SsgHwPEnv::smooth, .title = "Smooth", .isReset = true });
    smoothEnableButton.setWantsKeyboardFocus(true);
    smoothEnableButton.setExplicitFocusOrder(++tabOrder);

    hwEnvSeparator.setupComponent(parent);

    shapeSelector.setup({ .parent = parent, .id = code + CPK::SsgHwPEnv::shape, .title = "SHAPE", .items = SsgHwEnvItems::shapes(), .isReset = true});
    shapeSelector.setWantsKeyboardFocus(true);
    shapeSelector.setExplicitFocusOrder(++tabOrder);

    periodSlider.setup({ .parent = parent, .id = code + CPK::SsgHwPEnv::period, .title = "PERIOD", .isReset = true});
    periodSlider.setWantsKeyboardFocus(true);
    periodSlider.setExplicitFocusOrder(++tabOrder);

    // 入れると PERIOD の代わりに VALUE (実機の設定値 Te) で決める
    valueToggle.setup({ .parent = parent, .id = code + CPK::SsgHwPEnv::valueOn, .title = "Use VALUE", .isReset = true });
    valueToggle.setWantsKeyboardFocus(true);
    valueToggle.setExplicitFocusOrder(++tabOrder);

    valueSlider.setupComponent(parent, code + CPK::SsgHwPEnv::value, "VALUE", tabOrder, std::nullopt);
    valueNudge.setupComponent(parent, valueSlider.getSlider(), GuiComponentValueNudge::envValueRows(), tabOrder);

    // MIN と MAX は追い越せない。追い越したときは「相手を押す」形にする。
    // 自分へ書き戻すとドラッグ中にマウスと値の押し合いになり、
    // つまみが動かせなくなる。
    //
    // setValue は同期で onValueChange を呼び返すので、押した相手から
    // 戻ってくる 1 回は弾く。
    minSlider.setupComponent(parent, code + CPK::SsgHwPEnv::min, "MIN", tabOrder, [this] {
        if (isClampingRange) return;

        const juce::ScopedValueSetter<bool> guard(isClampingRange, true);

        if (minSlider.getValue() > maxSlider.getValue()) {
            maxSlider.setValue(minSlider.getValue(), juce::sendNotification);
        }

        updatePreview();
        }, labelFont);

    minButtons.setupComponent(parent, minSlider.getSlider(), tabOrder, labelFont);

    maxSlider.setupComponent(parent, code + CPK::SsgHwPEnv::max, "MAX", tabOrder, [this] {
        if (isClampingRange) return;

        const juce::ScopedValueSetter<bool> guard(isClampingRange, true);

        if (maxSlider.getValue() < minSlider.getValue()) {
            minSlider.setValue(maxSlider.getValue(), juce::sendNotification);
        }

        updatePreview();
        }, labelFont);

    maxButtons.setupComponent(parent, maxSlider.getSlider(), tabOrder, labelFont);

    preview.setup(parent, GuiColor::WavePreview::PitchEnv);

    auto refreshPreview = [this] { updatePreview(); };

    shapeSelector.onChange = refreshPreview;
    smoothEnableButton.onStateChange = refreshPreview;

    // ホールドと部分再生。もう止まる形を選んでいるときは
    // ホールドの側だけ閉じる。
    waveHold.setupComponent(parent, code + CPK::SsgHwPEnv::holdPrefix, tabOrder,
        WaveHoldUnit::Cent, [this] { this->updatePreview(); });
    waveHold.useShowHide(parent, tabOrder);

    updatePreview();

    // Enable の入り切りは、押したときだけでなく TARGET の切り替えや
    // プリセットの読み込みでも変わる。どこから変わっても追えるよう、
    // 押したときではなく状態の変化を受ける。
    envEnableButton.watchToggle([this] { applyActive(); });

    // PERIOD と VALUE のどちらが効いているかで、押せる方を切り替える
    valueToggle.watchToggle([this] { applyActive(); });

    // パターン (4.5.0)。組が変わったら形の絵を描き直す
    patternParts.setupComponent(parent, code + EnvPattern::ssgHwPEnv, tabOrder);
    patternParts.onPatternChange = [this] { updatePreview(); };

    applyActive();
}

// 束縛先を丸ごと差し替える。
//
// 同じ部品を並べる代わりに 1 つだけ置き、TARGET で指し先を切り替える
// ための口。setup で組んだ見た目はそのままに、APVTS への繋ぎだけを
// 張り替える。
void GuiComponentSsgHwPEnv::rebind(const juce::String& code)
{
    envEnableButton.rebind(code + CPK::SsgHwPEnv::enable);
    smoothEnableButton.rebind(code + CPK::SsgHwPEnv::smooth);
    shapeSelector.rebind(code + CPK::SsgHwPEnv::shape);
    periodSlider.rebind(code + CPK::SsgHwPEnv::period);
    valueToggle.rebind(code + CPK::SsgHwPEnv::valueOn);
    valueSlider.getSlider().rebind(code + CPK::SsgHwPEnv::value);
    minSlider.getSlider().rebind(code + CPK::SsgHwPEnv::min);
    maxSlider.getSlider().rebind(code + CPK::SsgHwPEnv::max);

    waveHold.rebind(code + CPK::SsgHwPEnv::holdPrefix);

    updatePreview();

    patternParts.rebind(code + EnvPattern::ssgHwPEnv);
}

void GuiComponentSsgHwPEnv::layoutComponent(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .component = &cat });

    bool visible = cat.isDetailVisible();


    // パターン (4.5.0)

    patternParts.setPartsVisible(visible);

    envEnableButton.setVisible(visible);
    smoothEnableButton.setVisible(visible);
    preview.setVisible(visible);
    hwEnvSeparator.setVisible(visible);
    shapeSelector.setVisibleWithLabel(visible);
    periodSlider.setVisibleWithLabel(visible);
    valueToggle.setVisible(visible);
    valueSlider.setVisibleWithLabel(visible);
    valueNudge.setVisibles(visible && valueSlider.isVisibleNudge());
    minSlider.setVisibleWithLabel(visible);
    minButtons.setVisibles(visible && minSlider.isVisibleNudge());
    maxSlider.setVisibleWithLabel(visible);
    maxButtons.setVisibles(visible && maxSlider.isVisibleNudge());
    waveHold.setVisibles(visible);

    if (visible)
    {
        layoutMain({ .mainRect = rect, .component = &envEnableButton });
        hwEnvSeparator.layoutComponent(rect);
        layoutMain({ .mainRect = rect, .label = &shapeSelector.label, .component = &shapeSelector, .rowHeight = 13 });
        layoutMain({ .mainRect = rect, .label = &periodSlider.label, .component = &periodSlider, .rowHeight = 13 });
        layoutMain({ .mainRect = rect, .component = &valueToggle, .rowHeight = 13 });
        valueSlider.layoutComponent(rect, 13);
        if (valueSlider.isVisibleNudge()) valueNudge.layoutComponent(rect);
        minSlider.layoutComponent(rect, 13);
        if (minSlider.isVisibleNudge()) minButtons.layoutComponent(rect, 13);
        maxSlider.layoutComponent(rect, 13);
        if (maxSlider.isVisibleNudge()) maxButtons.layoutComponent(rect, 13);
        layoutMain({ .mainRect = rect, .component = &smoothEnableButton });

        preview.setBounds(rect.removeFromTop(GuiWavePreview::defaultHeight));
        rect.removeFromTop(2);

        // ホールドと部分再生
        waveHold.layoutComponent(rect);

        // パターン (4.5.0)。区分の一番下
        patternParts.layoutComponent(rect);

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiComponentSsgHwPEnv::layoutComponentRow(juce::Rectangle<int>& rect)
{
    layoutRowCategory({ .rowRect = rect, .component = &cat });

    bool visible = cat.isDetailVisible();


    // パターン (4.5.0)

    patternParts.setPartsVisible(visible);

    envEnableButton.setVisible(visible);
    smoothEnableButton.setVisible(visible);
    preview.setVisible(visible);
    hwEnvSeparator.setVisible(visible);
    shapeSelector.setVisibleWithLabel(visible);
    periodSlider.setVisibleWithLabel(visible);
    valueToggle.setVisible(visible);
    valueSlider.setVisibleWithLabel(visible);
    valueNudge.setVisibles(visible && valueSlider.isVisibleNudge());
    minSlider.setVisibleWithLabel(visible);
    minButtons.setVisibles(visible && minSlider.isVisibleNudge());
    maxSlider.setVisibleWithLabel(visible);
    maxButtons.setVisibles(visible && maxSlider.isVisibleNudge());
    waveHold.setVisibles(visible);

    if (visible)
    {
        layoutRow({ .rowRect = rect, .component = &envEnableButton });
        hwEnvSeparator.layoutComponent(rect);
        layoutRow({ .rowRect = rect, .label = &shapeSelector.label, .component = &shapeSelector, .rowHeight = 13 });
        layoutRow({ .rowRect = rect, .label = &periodSlider.label, .component = &periodSlider, .rowHeight = 13 });
        layoutRow({ .rowRect = rect, .component = &valueToggle, .rowHeight = 13 });
        valueSlider.layoutComponentRow(rect, 13);
        if (valueSlider.isVisibleNudge()) valueNudge.layoutComponentRow(rect);
        minSlider.layoutComponentRow(rect, 12);
        if (minSlider.isVisibleNudge()) minButtons.layoutComponentRow(rect, 12);
        maxSlider.layoutComponentRow(rect, 12);
        if (maxSlider.isVisibleNudge()) maxButtons.layoutComponentRow(rect, 12);
        layoutRow({ .rowRect = rect, .component = &smoothEnableButton });

        preview.setBounds(rect.removeFromTop(GuiWavePreview::defaultHeight));
        rect.removeFromTop(2);

        // ホールドと部分再生
        waveHold.layoutComponentRow(rect);

        // パターン (4.5.0)。区分の一番下
        patternParts.layoutComponent(rect);

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiComponentSsgHwPEnv::setEnabled(bool enabled) {
    outerEnabled = enabled;

    cat.setEnabled(enabled);

    applyActive();
}

// 効いていないつまみは押せなくする。触れてしまうと、動かしたのに
// 音が変わらない、という形で迷う。
void GuiComponentSsgHwPEnv::applyActive() {
    const bool active = outerEnabled && !isCategoryBypassed();

    envEnableButton.setEnabled(outerEnabled);

    // トグルは止めずに薄くする。止めると、そのあいだに来た値を捨ててしまう。
    smoothEnableButton.setEnabled(outerEnabled);
    smoothEnableButton.setDimmed(!active);

    hwEnvSeparator.setEnabled(active);
    shapeSelector.setEnabledWithLabel(active);
    // PERIOD と VALUE は、効いている方だけ押せる
    const bool useValue = valueToggle.getToggleState();

    periodSlider.setEnabledWithLabel(active && !useValue);
    valueToggle.setEnabled(outerEnabled);
    valueToggle.setDimmed(!active);
    valueSlider.setEnabledWithLabel(active && useValue);
    valueNudge.setEnables(active && useValue);
    minSlider.setEnabled(active);
    minButtons.setEnables(active);
    maxSlider.setEnabled(active);
    maxButtons.setEnables(active);
    preview.setEnabled(active);
    waveHold.setEnables(active);

    // パターンも区分の設定のうち。区分を切っている (Enable 切・Bypass 入) ときは押せなくする
    patternParts.setPartsEnabled(outerEnabled, active);
}

void GuiComponentSsgHwPEnv::copyParams(CopyPEnvSsgHw& copyObj) {
    copyObj.enable = envEnableButton.getToggleState();
    copyObj.shape = shapeSelector.getSelectedItemIndex();
    copyObj.period = periodSlider.getValue();
    copyObj.valueOn = valueToggle.getToggleState();
    copyObj.value = (int)valueSlider.getValue();
    copyObj.min = (int)minSlider.getValue();
    copyObj.max = (int)maxSlider.getValue();
    copyObj.smooth = smoothEnableButton.getToggleState();
}

void GuiComponentSsgHwPEnv::pasteParams(CopyPEnvSsgHw& copyObj) {
    envEnableButton.setToggleState(copyObj.enable, juce::sendNotification);
    shapeSelector.setSelectedItemIndex(copyObj.shape, juce::sendNotification);
    periodSlider.setValue(copyObj.period, juce::sendNotification);
    valueToggle.setToggleState(copyObj.valueOn, juce::sendNotification);
    valueSlider.setValue(copyObj.value, juce::sendNotification);
    minSlider.setValue((float)copyObj.min, juce::sendNotification);
    maxSlider.setValue((float)copyObj.max, juce::sendNotification);
    smoothEnableButton.setToggleState(copyObj.smooth, juce::sendNotification);
}

void GuiComponentSsgHwPEnv::importParams()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    ctx.editor.openParamBrowser(ctx.audioProcessor.defaultSsgHwEnvParamDir,
        { EditorGuiText::ParamBrowser::kindSsgHwPEnv },
        [this](const juce::File& file) { applyParamsFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiComponentSsgHwPEnv::applyParamsFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;

    CategoryLabel::LoadScope label(cat, file, ssgHwPEnvFormat.name);

    // 次回のダイアログ用にディレクトリを保存
    ctx.audioProcessor.defaultSsgHwEnvParamDir = file.getParentDirectory().getFullPathName();

    auto reader = Io::ParamReader::open(file, ssgHwPEnvFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    // チャンネルファイルの中に入る形と同じ中身にしてある
    readParams(*reader, "ssgHwPEnv");
}

void GuiComponentSsgHwPEnv::exportParams()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    ctx.editor.openParamBrowserToSave(ctx.audioProcessor.defaultSsgHwEnvParamDir,
        { EditorGuiText::ParamBrowser::kindSsgHwPEnv }, Io::Extension::SsgHwPEnvParam,
        [this](const juce::File& file) { writeParamsFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiComponentSsgHwPEnv::writeParamsFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    ctx.audioProcessor.defaultSsgHwEnvParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(ssgHwPEnvFormat);

    writeParams(writer, "ssgHwPEnv");

    CategoryLabel::write(cat, writer, file);
    writer.writeTo(file);
}

// 3.1.0 で足したものなので、3.0.0 より前の並び順のファイルには入っていない。
// 読み込みの位置がずれないよう、ここでは何も進めずに既定値のままにする。
void GuiComponentSsgHwPEnv::setImportingParams(juce::StringArray& lines, int& index) {
    juce::ignoreUnused(lines, index);
}

void GuiComponentSsgHwPEnv::readParams(const Io::ParamReader& reader, const juce::String& key)
{
    auto r = reader.child(key);

    envEnableButton.setToggleState(r.getBool("envEnable", envEnableButton.getToggleState()), juce::sendNotification);
    shapeSelector.setSelectedItemIndex(r.getInt("shape", shapeSelector.getSelectedItemIndex()), juce::sendNotification);
    periodSlider.setValue(r.getFloat("period", (float)periodSlider.getValue()), juce::sendNotification);
    valueToggle.setToggleState(r.getBool("valueEnable", valueToggle.getToggleState()), juce::sendNotification);
    valueSlider.setValue(r.getInt("value", (int)valueSlider.getValue()), juce::sendNotification);
    minSlider.setValue((float)r.getInt("min", (int)minSlider.getValue()), juce::sendNotification);
    maxSlider.setValue((float)r.getInt("max", (int)maxSlider.getValue()), juce::sendNotification);
    smoothEnableButton.setToggleState(r.getBool("smoothEnable", smoothEnableButton.getToggleState()), juce::sendNotification);
    waveHold.readParams(r);
}

juce::String GuiComponentSsgHwPEnv::getExportedParams() {
    juce::String content = "";

    content += juce::String(envEnableButton.getToggleState() ? 1 : 0) + "\n";
    content += juce::String(shapeSelector.getSelectedItemIndex()) + "\n";
    content += juce::String(periodSlider.getValue()) + "\n";
    content += juce::String((int)minSlider.getValue()) + "\n";
    content += juce::String((int)maxSlider.getValue()) + "\n";
    content += juce::String(smoothEnableButton.getToggleState() ? 1 : 0) + "\n";

    return content;
}

void GuiComponentSsgHwPEnv::writeParams(Io::ParamWriter& writer, const juce::String& key)
{
    auto w = writer.child(key);

    w.set("envEnable", envEnableButton.getToggleState());
    w.set("shape", shapeSelector.getSelectedItemIndex());
    w.set("period", (float)periodSlider.getValue());
    w.set("valueEnable", valueToggle.getToggleState());
    w.set("value", (int)valueSlider.getValue());
    w.set("min", (int)minSlider.getValue());
    w.set("max", (int)maxSlider.getValue());
    w.set("smoothEnable", smoothEnableButton.getToggleState());
    waveHold.writeParams(w);
}

// 選んだ Shape を実際のエンベロープで走らせ、折れ線にして渡す。
// 描画のたびに計算すると重いので、値が変わったときだけここを通す。
void GuiComponentSsgHwPEnv::updatePreview()
{
    // 読み込み中は溜めておき、読み終えてから 1 度だけ作り直す
    if (GuiRefresh::defer(this, [this] { updatePreview(); })) return;

    // もともと 1 周で止まる形を選んでいるときは、ホールドを閉じる
    waveHold.setHoldAvailable(!isSsgHwShapeHolding(shapeSelector.getSelectedItemIndex()));

    // セント値は上下に振れるので、0 を中央にして描く
    preview.setPoints(
        WavePreviewSource::ssgHwPEnv(
            shapeSelector.getSelectedItemIndex(),
            (int)minSlider.getValue(),
            (int)maxSlider.getValue(),
            smoothEnableButton.getToggleState(),
            waveHold.getParams()),
        true);
}
