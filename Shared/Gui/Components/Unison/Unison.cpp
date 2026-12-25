#include "./Unison.h"

#include "../FileLabel/FileLabel.h"
#include "Shared/Core/Editor/EditorParamBrowserText.h"

#include "Shared/Core/Gui/GuiRefresh.h"

#include "../../../Core/Io/ParamFile.h"

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "Shared/Core/Const/ConstGlobal.h"
#include "../../../Core/Const/ConstFileValues.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat unisonFormat{ "unison", 1 };
}

void GuiComponentUnison::setupComponent(juce::Component& parent, const juce::String& code, int &tabOrder)
{
    cat.setupSwCategory({
        .parent = parent,
        .title = juce::String("") + "UNISON/HARMONY",
        .enableChangeDetailVisible = true
        });

    voices.setup({ .parent = parent, .id = code + CPK::Unison::voices, .title = "VOICES", .isReset = true });
    voices.setWantsKeyboardFocus(true);
    voices.setExplicitFocusOrder(++tabOrder);

    detune.setupComponent(parent, code + CPK::Unison::detune, "DETUNE", tabOrder, std::nullopt);

    detuneButtons.setupComponent(parent, detune.getSlider(), tabOrder);

    spread.setup({ .parent = parent, .id = code + CPK::Unison::spread, .title = "SPREAD", .isReset = true });
    spread.setWantsKeyboardFocus(true);
    spread.setExplicitFocusOrder(++tabOrder);

    // 疑似高速アルペジオ
    arpSeparator.setupComponent(parent);

    arpEnable.setup({ .parent = parent, .id = code + CPK::Unison::arpEnable, .title = "Arpeggio", .isReset = true });
    arpEnable.setWantsKeyboardFocus(true);
    arpEnable.setExplicitFocusOrder(++tabOrder);

    arpFreq.setup({ .parent = parent, .id = code + CPK::Unison::arpFreq, .title = "AR.FREQ", .isReset = true });
    arpFreq.setWantsKeyboardFocus(true);
    arpFreq.setExplicitFocusOrder(++tabOrder);

    arpSmooth.setup({ .parent = parent, .id = code + CPK::Unison::arpSmooth, .title = "Arp Smooth", .isReset = true });
    arpSmooth.setWantsKeyboardFocus(true);
    arpSmooth.setExplicitFocusOrder(++tabOrder);

    // ボイス単位の設定。0〜7 を切り替えて編集する。
    // ボイス0 (元の音) は 3.6.3 で対象に入れた。
    paraSeparator.setupComponent(parent);

    paramCode = code;

    targetVoice.setup({ .parent = parent, .title = "VOICES", .isReset = false });
    targetVoice.setRange(0.0, (double)(Global::unisonVoices - 1), 1.0);
    targetVoice.setNumDecimalPlacesToDisplay(0);
    targetVoice.setWantsKeyboardFocus(true);
    targetVoice.setExplicitFocusOrder(++tabOrder);

    paraDistance.setup({ .parent = parent, .title = "P-SPREAD", .isReset = false });
    paraDistance.setWantsKeyboardFocus(true);
    paraDistance.setExplicitFocusOrder(++tabOrder);

    paraDetune.setupComponent(parent, "", "P-DETUNE", tabOrder, std::nullopt, std::nullopt, false);

    // DT と同じ補正ボタン群。スライダー参照経由で値を動かすので、
    // 対象ボイスを切り替えても常に現在の束縛先へ反映される。
    paraDetuneButtons.setupComponent(parent, paraDetune.getSlider(), tabOrder);

    targetVoice.onValueChange = [this] { rebindParaSliders(); };
    targetVoice.setValue(1, juce::sendNotification);

    // パターン (4.5.0)。組が変わったら、ボイス単位のつまみを出し直す
    arpToggle.setupComponent(parent, "ARPEGGIO", tabOrder);
    paraToggle.setupComponent(parent, "PARA-PARAM", tabOrder);

    patternParts.setupComponent(parent, code + EnvPattern::unison, tabOrder);
    patternParts.onPatternChange = [this] { rebindParaSliders(); };


    // onValueChange は値が変わらないと呼ばれないため、初期束縛はここで明示的に行う
    rebindParaSliders();
}

void GuiComponentUnison::rebindParaSliders()
{
    const juce::String no = juce::String((int)targetVoice.getValue());

    paraDistance.rebind(paramCode + CPK::Unison::paraDistance + no);
    paraDetune.getSlider().rebind(paramCode + CPK::Unison::paraDetune + no);
}

// ボイス単位の設定はスライダーに1組しか束縛されていないため、
// 保存・読込・コピーでは APVTS から全ボイス分を直接読み書きする。
// voiceIndex はボイスの番号 (0〜7)。
float GuiComponentUnison::getParaValue(const juce::String& key, int voiceIndex)
{
    auto* v = ctx.apvts.getRawParameterValue(paramCode + key + juce::String(voiceIndex));
    return (v != nullptr) ? v->load() : 0.0f;
}

void GuiComponentUnison::setParaValue(const juce::String& key, int voiceIndex, float value)
{
    if (auto* p = ctx.apvts.getParameter(paramCode + key + juce::String(voiceIndex)))
    {
        p->setValueNotifyingHost(p->convertTo0to1(value));
    }
}

void GuiComponentUnison::layoutComponent(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .component = &cat });

    bool visible = cat.isDetailVisible();


    // パターン (4.5.0)

    patternParts.setPartsVisible(visible);

    voices.setVisibleWithLabel(visible);
    detune.setVisibleWithLabel(visible);
    detuneButtons.setVisibles(visible && detune.isVisibleNudge());
    spread.setVisibleWithLabel(visible);

    // まとまりを隠しても、上の区切り線は残す (4.5.0)
    const bool arp = visible && arpToggle.isShown();
    const bool para = visible && paraToggle.isShown();

    arpSeparator.setVisible(visible);
    arpEnable.setVisible(arp);
    arpFreq.setVisibleWithLabel(arp);
    arpSmooth.setVisible(arp);
    arpToggle.setVisible(visible);
    paraSeparator.setVisible(visible);
    targetVoice.setVisibleWithLabel(para);
    paraDistance.setVisibleWithLabel(para);
    paraDetune.setVisibleWithLabel(para);
    paraDetuneButtons.setVisibles(para && paraDetune.isVisibleNudge());
    paraToggle.setVisible(visible);

    if (visible)
    {
        layoutMain({ .mainRect = rect, .label = &voices.label, .component = &voices });
        layoutMain({ .mainRect = rect, .label = &spread.label, .component = &spread });
        detune.layoutComponent(rect);
        if (detune.isVisibleNudge()) detuneButtons.layoutComponent(rect);
        // 出し入れのボタンは区切り線の下・中身の上
        arpSeparator.layoutComponent(rect);

        arpToggle.layoutComponent(rect);

        if (arp) {
            layoutMain({ .mainRect = rect, .component = &arpEnable });
            layoutMain({ .mainRect = rect, .label = &arpFreq.label, .component = &arpFreq });
            layoutMain({ .mainRect = rect, .component = &arpSmooth });
        }

        paraSeparator.layoutComponent(rect);

        paraToggle.layoutComponent(rect);

        if (para) {
            layoutMain({ .mainRect = rect, .label = &targetVoice.label, .component = &targetVoice });
            layoutMain({ .mainRect = rect, .label = &paraDistance.label, .component = &paraDistance });
            paraDetune.layoutComponent(rect);
            if (paraDetune.isVisibleNudge()) paraDetuneButtons.layoutComponent(rect);
        }

        // パターン (4.5.0)。区分の一番下
        patternParts.layoutComponent(rect);

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}
void GuiComponentUnison::copyParams(CopyUnison& copyObj) {
    copyObj.voices = voices.getValue();
    copyObj.detune = detune.getValue();
    copyObj.spread = spread.getValue();
    copyObj.arpEnable = arpEnable.getToggleState();
    copyObj.arpFreq = arpFreq.getValue();
    copyObj.arpSmooth = arpSmooth.getToggleState();

    for (int i = 0; i < Global::unisonVoices; ++i) {
        copyObj.paraDistance[i] = getParaValue(CPK::Unison::paraDistance, i);
        copyObj.paraDetune[i] = (int)getParaValue(CPK::Unison::paraDetune, i);
    }
}

void GuiComponentUnison::pasteParams(CopyUnison& copyObj) {
    voices.setValue(copyObj.voices, juce::sendNotification);
    detune.setValue(copyObj.detune, juce::sendNotification);
    spread.setValue(copyObj.spread, juce::sendNotification);
    arpEnable.setToggleState(copyObj.arpEnable, juce::sendNotification);
    arpFreq.setValue(copyObj.arpFreq, juce::sendNotification);
    arpSmooth.setToggleState(copyObj.arpSmooth, juce::sendNotification);

    for (int i = 0; i < Global::unisonVoices; ++i) {
        setParaValue(CPK::Unison::paraDistance, i, copyObj.paraDistance[i]);
        setParaValue(CPK::Unison::paraDetune, i, (float)copyObj.paraDetune[i]);
    }
}

void GuiComponentUnison::importParams()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    ctx.editor.openParamBrowser(ctx.audioProcessor.defaultUnisonParamDir,
        { EditorGuiText::ParamBrowser::kindUnison },
        [this](const juce::File& file) { applyParamsFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiComponentUnison::applyParamsFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;

    CategoryLabel::LoadScope label(cat, file, unisonFormat.name);

    // 次回のダイアログ用にディレクトリを保存
    ctx.audioProcessor.defaultUnisonParamDir = file.getParentDirectory().getFullPathName();

    // 3.0.0 より前のファイルは、当時の処理で読み込んでから
    // 新しい形式へ書き出す。並び順を写し直すと取り違えるので、
    // 読み込みは当時のものをそのまま使う。
    if (Io::isLegacyFile(file)) {
        juce::StringArray lines;

        file.readLines(lines);

        int index = 0;

        {
            // 読み終えてからまとめて描き直す
            GuiRefresh::Batch batch;

            setImportingParams(lines, index);
        }

        // 単体のファイルは入れ子にせず、そのまま中身として書く
        Io::ParamWriter writer(unisonFormat);

        writeParams(writer, Io::ParamKey::values);
        writer.hoist(Io::ParamKey::values);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, unisonFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    // チャンネルファイルの中に入る形と同じ中身にしてある
    readParams(*reader, "unison");
}

void GuiComponentUnison::exportParams()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    ctx.editor.openParamBrowserToSave(ctx.audioProcessor.defaultUnisonParamDir,
        { EditorGuiText::ParamBrowser::kindUnison }, Io::Extension::UnisonParam,
        [this](const juce::File& file) { writeParamsFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiComponentUnison::writeParamsFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    ctx.audioProcessor.defaultUnisonParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(unisonFormat);

    writeParams(writer, "unison");

    CategoryLabel::write(cat, writer, file);
    writer.writeTo(file);
}

void GuiComponentUnison::setImportingParams(juce::StringArray& lines, int& index) {
    voices.setValue(lines[index++].getIntValue(), juce::sendNotification);
    detune.setValue(lines[index++].getIntValue(), juce::sendNotification);
    spread.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // アルペジオは後から追加した項目で、チャンネルパラメータの末尾に置いている。
    // 旧フォーマットのファイルにはこの3行が無いため、足りなければ既定値のままにする。
    if (index + 2 >= lines.size()) return;

    arpEnable.setToggleState(lines[index++].getIntValue() != 0, juce::sendNotification);
    arpFreq.setValue(lines[index++].getIntValue(), juce::sendNotification);
    arpSmooth.setToggleState(lines[index++].getIntValue() != 0, juce::sendNotification);

    // ボイス単位の設定も後から追加したため、無ければ既定値のままにする。
    // この形式にはボイス1〜7だけが並ぶ (ボイス0は 3.6.3 で足した)。
    if (index + (Global::unisonVoices - 1) * 2 - 1 >= lines.size()) return;

    for (int i = 1; i < Global::unisonVoices; ++i) {
        setParaValue(CPK::Unison::paraDistance, i, lines[index++].getFloatValue());
        setParaValue(CPK::Unison::paraDetune, i, (float)lines[index++].getIntValue());
    }
}

juce::String GuiComponentUnison::getExportedParams() {
    juce::String content = "";

    content += juce::String(voices.getValue()) + "\n";
    content += juce::String(detune.getValue()) + "\n";
    content += juce::String(spread.getValue(), Global::floatDecimalPlaces) + "\n";
    content += juce::String(arpEnable.getToggleState() ? 1 : 0) + "\n";
    content += juce::String(arpFreq.getValue()) + "\n";
    content += juce::String(arpSmooth.getToggleState() ? 1 : 0) + "\n";

    for (int i = 1; i < Global::unisonVoices; ++i) {
        content += juce::String(getParaValue(CPK::Unison::paraDistance, i), Global::floatDecimalPlaces) + "\n";
        content += juce::String((int)getParaValue(CPK::Unison::paraDetune, i)) + "\n";
    }

    return content;
}

// ボイスごとの設定は並びとして持つ。名前に番号を混ぜずに済み、
// 書かれていないボイスは今の値のままになる。
//
// 並び (paraVoices) の 1 つ目はボイス1。ボイス0 (元の音) は 3.6.3 で
// 足したもので、並びをずらさないよう mainVoice として別に持つ。
void GuiComponentUnison::readParams(const Io::ParamReader& reader, const juce::String& key)
{
    auto r = reader.child(key);

    voices.setValue(r.getInt("voices", (int)voices.getValue()), juce::sendNotification);
    detune.setValue(r.getInt("detune", (int)detune.getValue()), juce::sendNotification);
    spread.setValue(r.getFloat("spread", (float)spread.getValue()), juce::sendNotification);

    arpEnable.setToggleState(r.getBool("arpEnable", arpEnable.getToggleState()), juce::sendNotification);
    arpFreq.setValue(r.getInt("arpFreq", (int)arpFreq.getValue()), juce::sendNotification);
    arpSmooth.setToggleState(r.getBool("arpSmooth", arpSmooth.getToggleState()), juce::sendNotification);

    auto readVoice = [this](const Io::ParamReader& voice, int i) {
        setParaValue(CPK::Unison::paraDistance, i,
            voice.getFloat("distance", getParaValue(CPK::Unison::paraDistance, i)));
        setParaValue(CPK::Unison::paraDetune, i,
            (float)voice.getInt("detune", (int)getParaValue(CPK::Unison::paraDetune, i)));
    };

    readVoice(r.child("mainVoice"), 0);

    for (int i = 1; i < Global::unisonVoices; ++i) {
        readVoice(r.arrayItem("paraVoices", i - 1), i);
    }
}

void GuiComponentUnison::writeParams(Io::ParamWriter& writer, const juce::String& key)
{
    auto w = writer.child(key);

    w.set("voices", (int)voices.getValue());
    w.set("detune", (int)detune.getValue());
    w.set("spread", (float)spread.getValue());

    w.set("arpEnable", arpEnable.getToggleState());
    w.set("arpFreq", (int)arpFreq.getValue());
    w.set("arpSmooth", arpSmooth.getToggleState());

    auto writeVoice = [this](Io::ParamWriter voice, int i) {
        voice.set("distance", getParaValue(CPK::Unison::paraDistance, i));
        voice.set("detune", (int)getParaValue(CPK::Unison::paraDetune, i));
    };

    writeVoice(w.child("mainVoice"), 0);

    for (int i = 1; i < Global::unisonVoices; ++i) {
        writeVoice(w.arrayItem("paraVoices", i - 1), i);
    }
}
