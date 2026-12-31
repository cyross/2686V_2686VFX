#include "./AmpEnv.h"

#include "../FileLabel/FileLabel.h"
#include "Shared/Core/Gui/GuiGraphValues.h"
#include "Shared/Core/Editor/EditorParamBrowserText.h"

#include "Shared/Core/Gui/GuiRefresh.h"

#include "../../../Core/Io/ParamFile.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat ampEnvFormat{ "ampEnv", 1 };
}

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "Shared/Core/Const/ConstGlobal.h"
#include "../../../Core/Const/ConstFileValues.h"

void GuiComponentAmpEnv::setupComponent(juce::Component& parent, const juce::String& code, int &tabOrder,
    const juce::String& bypassText, bool withAttackLevel)
{
    liveCode = code;
    hasAttackLevel = withAttackLevel;

	cat.setupSwAmpCategory({
        .parent = parent,
        .title = juce::String("") + "AMP ENV",
        .enableChangeDetailVisible = true
        });

    bypass.setup({ .parent = parent, .id = code + CPK::adsr + CPK::bypass, .title = bypassText, .isReset = true });
    bypass.setWantsKeyboardFocus(true);
    bypass.setExplicitFocusOrder(++tabOrder);

	separator1.setupComponent(parent);

	startLevel.setup({ .parent = parent, .id = code + CPK::Adsr::stl, .title = "STL", .isReset = true });
	startLevel.setWantsKeyboardFocus(true);
	startLevel.setExplicitFocusOrder(++tabOrder);

	attack.setup({ .parent = parent, .id = code + CPK::Adsr::ar, .title = "AR", .isReset = true });
	attack.setWantsKeyboardFocus(true);
	attack.setExplicitFocusOrder(++tabOrder);

	decay.setup({ .parent = parent, .id = code + CPK::Adsr::dr, .title = "DR", .isReset = true });
	decay.setWantsKeyboardFocus(true);
	decay.setExplicitFocusOrder(++tabOrder);

	sustain.setup({ .parent = parent, .id = code + CPK::Adsr::sl, .title = "SL", .isReset = true });
	sustain.setWantsKeyboardFocus(true);
	sustain.setExplicitFocusOrder(++tabOrder);

	sustainSteps.setupComponent(parent, { &sustain }, tabOrder);

	release.setup({ .parent = parent, .id = code + CPK::Adsr::rr, .title = "RR", .isReset = true });
	release.setWantsKeyboardFocus(true);
	release.setExplicitFocusOrder(++tabOrder);

	endLevelEnable.setup({ .parent = parent, .id = code + CPK::Adsr::endlEnable, .title = "Use Endl", .isReset = true });
	endLevelEnable.setWantsKeyboardFocus(true);
	endLevelEnable.setExplicitFocusOrder(++tabOrder);

	endLevel.setup({ .parent = parent, .id = code + CPK::Adsr::endl, .title = "ENDL", .isReset = true });
	endLevel.setWantsKeyboardFocus(true);
	endLevel.setExplicitFocusOrder(++tabOrder);

	separator2.setupComponent(parent);

	kor.setup({ .parent = parent, .id = code + CPK::Adsr::kor, .title = "KOR", .isReset = true });
	kor.setWantsKeyboardFocus(true);
	kor.setExplicitFocusOrder(++tabOrder);

	if (hasAttackLevel) {
		alSeparator.setupComponent(parent);
		alToggle.setupComponent(parent, "AL", tabOrder);

		alEnable.setup({ .parent = parent, .id = code + CPK::Adsr::alEnable, .title = "USE AL", .isReset = true });
		alEnable.setWantsKeyboardFocus(true);
		alEnable.setExplicitFocusOrder(++tabOrder);

		attackLevel.setup({ .parent = parent, .id = code + CPK::Adsr::al, .title = "AL", .isReset = true });
		attackLevel.setWantsKeyboardFocus(true);
		attackLevel.setExplicitFocusOrder(++tabOrder);

		alEnable.watchToggle([this] { applyActive(); });
	}

	// 札の入り切りは、押したときだけでなく TARGET の切り替えや
	// プリセットの読み込みでも変わる。どこから変わっても追えるよう、
	// 押したときではなく状態の変化を受ける。
	bypass.watchToggle([this] { applyActive(); });
	endLevelEnable.watchToggle([this] { applyActive(); });

	applyActive();
}

// 束縛先を丸ごと差し替える。
//
// 同じ部品を並べる代わりに 1 つだけ置き、TARGET で指し先を切り替える
// ための口。setup で組んだ見た目はそのままに、APVTS への繋ぎだけを
// 張り替える。
void GuiComponentAmpEnv::rebind(const juce::String& code)
{
    liveCode = code;

    bypass.rebind(code + CPK::adsr + CPK::bypass);
    startLevel.rebind(code + CPK::Adsr::stl);
    attack.rebind(code + CPK::Adsr::ar);
    decay.rebind(code + CPK::Adsr::dr);
    sustain.rebind(code + CPK::Adsr::sl);
    release.rebind(code + CPK::Adsr::rr);
    endLevelEnable.rebind(code + CPK::Adsr::endlEnable);
    endLevel.rebind(code + CPK::Adsr::endl);
    kor.rebind(code + CPK::Adsr::kor);

    if (hasAttackLevel) {
        alEnable.rebind(code + CPK::Adsr::alEnable);
        attackLevel.rebind(code + CPK::Adsr::al);
    }
}

void GuiComponentAmpEnv::layoutComponent(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .component = &cat });

    bool visible = cat.isDetailVisible();

	bypass.setVisible(visible);
	separator1.setVisible(visible);
	startLevel.setVisibleWithLabel(visible);
	attack.setVisibleWithLabel(visible);
	decay.setVisibleWithLabel(visible);
	sustain.setVisibleWithLabel(visible);
	sustainSteps.setVisibleWithLabel(visible);
	release.setVisibleWithLabel(visible);
	endLevelEnable.setVisible(visible);
	endLevel.setVisibleWithLabel(visible);
	separator2.setVisible(visible);
	kor.setVisible(visible);

	const bool alShown = visible && hasAttackLevel && alToggle.isShown();

	alSeparator.setVisible(visible && hasAttackLevel);
	alToggle.setVisible(visible && hasAttackLevel);
	alEnable.setVisible(alShown);
	attackLevel.setVisibleWithLabel(alShown);

    if (visible)
    {
		layoutMain({ .mainRect = rect, .component = &bypass });
		separator1.layoutComponent(rect);
		layoutMain({ .mainRect = rect, .label = &startLevel.label, .component = &startLevel });
		layoutMain({ .mainRect = rect, .label = &attack.label, .component = &attack });
        layoutMain({ .mainRect = rect, .label = &decay.label, .component = &decay });
		layoutMain({ .mainRect = rect, .label = &sustain.label, .component = &sustain });
		sustainSteps.layoutComponent(rect);
		layoutMain({ .mainRect = rect, .label = &release.label, .component = &release });
		layoutMain({ .mainRect = rect, .component = &endLevelEnable });
		layoutMain({ .mainRect = rect, .label = &endLevel.label, .component = &endLevel });
		separator2.layoutComponent(rect);
		layoutMain({ .mainRect = rect, .component = &kor });

		if (hasAttackLevel) {
			alSeparator.layoutComponent(rect);
			alToggle.layoutComponent(rect);

			if (alShown) {
				layoutMain({ .mainRect = rect, .component = &alEnable });
				layoutMain({ .mainRect = rect, .label = &attackLevel.label, .component = &attackLevel });
			}
		}

		rect.removeFromTop(CoreGuiValue::Category::gapBelow);
	}
}

void GuiComponentAmpEnv::layoutComponentRow(juce::Rectangle<int>& rect)
{
	layoutMainCategory({ .mainRect = rect, .component = &cat });

	bool visible = cat.isDetailVisible();

	bypass.setVisible(visible);
	startLevel.setVisibleWithLabel(visible);
	attack.setVisibleWithLabel(visible);
	decay.setVisibleWithLabel(visible);
	sustain.setVisibleWithLabel(visible);
	sustainSteps.setVisibleWithLabel(visible);
	release.setVisibleWithLabel(visible);
	endLevelEnable.setVisible(visible);
	endLevel.setVisibleWithLabel(visible);
	kor.setVisible(visible);

	const bool alShown = visible && hasAttackLevel && alToggle.isShown();

	alSeparator.setVisible(visible && hasAttackLevel);
	alToggle.setVisible(visible && hasAttackLevel);
	alEnable.setVisible(alShown);
	attackLevel.setVisibleWithLabel(alShown);

	if (visible)
	{
		layoutRow({ .rowRect = rect, .component = &bypass });
		layoutRow({ .rowRect = rect, .label = &startLevel.label, .component = &startLevel });
		layoutRow({ .rowRect = rect, .label = &attack.label, .component = &attack });
		layoutRow({ .rowRect = rect, .label = &decay.label, .component = &decay });
		layoutRow({ .rowRect = rect, .label = &sustain.label, .component = &sustain });
		sustainSteps.layoutComponentRow(rect);
		layoutRow({ .rowRect = rect, .label = &release.label, .component = &release });
		layoutRow({ .rowRect = rect, .component = &endLevelEnable });
		layoutRow({ .rowRect = rect, .label = &endLevel.label, .component = &endLevel });
		layoutRow({ .rowRect = rect, .component = &kor });

		if (hasAttackLevel) {
			alSeparator.layoutComponent(rect);
			alToggle.layoutComponentRow(rect);

			if (alShown) {
				layoutRow({ .rowRect = rect, .component = &alEnable });
				layoutRow({ .rowRect = rect, .label = &attackLevel.label, .component = &attackLevel });
			}
		}

		rect.removeFromTop(CoreGuiValue::Category::gapBelow);
	}
}

// 効いていないつまみは押せなくする。触れてしまうと、動かしたのに
// 音が変わらない、という形で迷う。
//
// Bypass が入っていれば札のほかをすべて止め、ENDL は Use Endl が
// 切れていても止める。
void GuiComponentAmpEnv::applyActive() {
	const bool active = outerEnabled && !bypass.getToggleState();
	const bool endl = active && endLevelEnable.getToggleState();

	bypass.setEnabled(outerEnabled);

	separator1.setEnabled(active);
	startLevel.setEnabledWithLabel(active);
	attack.setEnabledWithLabel(active);
	decay.setEnabledWithLabel(active);
	sustain.setEnabledWithLabel(active);
	sustainSteps.setEnabledWithLabel(active);
	release.setEnabledWithLabel(active);

	// トグルは止めずに薄くする。止めると、そのあいだに来た値を捨ててしまう。
	endLevelEnable.setEnabled(outerEnabled);
	endLevelEnable.setDimmed(!active);
	endLevel.setEnabledWithLabel(endl);

	separator2.setEnabled(active);
	kor.setEnabled(outerEnabled);
	kor.setDimmed(!active);

	// AL も ENDL と同じく、USE AL を止めずに薄くし、AL は USE AL が入っているときだけ動かせる
	if (hasAttackLevel) {
		alSeparator.setEnabled(active);
		alToggle.setEnabled(outerEnabled);
		alEnable.setEnabled(outerEnabled);
		alEnable.setDimmed(!active);
		attackLevel.setEnabledWithLabel(active && alEnable.getToggleState());
	}
}

void GuiComponentAmpEnv::setupGraph(std::function<void()> repaintGraph) {
	bypass.onStateChange = repaintGraph;
	startLevel.onValueChange = repaintGraph;
	attack.onValueChange = repaintGraph;
	decay.onValueChange = repaintGraph;
	sustain.onValueChange = repaintGraph;
	release.onValueChange = repaintGraph;
	endLevel.onValueChange = repaintGraph;
	endLevelEnable.onStateChange = repaintGraph;
	kor.onStateChange = repaintGraph;

	if (hasAttackLevel) {
		alEnable.onStateChange = repaintGraph;
		attackLevel.onValueChange = repaintGraph;
	}
}

void GuiComponentAmpEnv::updateGraph(GuiEnvelopeGraph& graph, CurveCore* p_curveCore, bool isCurveMode, int posIdx) {
	graph.updateBypass(bypass.getToggleState());

	// つまみが出している値と幅を、そのまま束にして渡す。
	GuiEnvelopeGraph::AmpEnvValues v;

	v.stl = (float)startLevel.getValue();
	v.ar = (float)attack.getValue();
	v.dr = (float)decay.getValue();
	v.sl = (float)sustain.getValue();
	v.rr = (float)release.getValue();

	v.stlMax = (float)startLevel.getMaximum();
	v.arMax = (float)attack.getMaximum();
	v.drMax = (float)decay.getMaximum();
	v.slMax = (float)sustain.getMaximum();
	v.rrMax = (float)release.getMaximum();

	v.kor = kor.getToggleState();
	v.endlEnable = endLevelEnable.getToggleState();
	v.endl = (float)endLevel.getValue();

	v.alEnable = hasAttackLevel && alEnable.getToggleState();
	v.al = hasAttackLevel ? (float)attackLevel.getValue() : 1.0f;

	graph.updateAmpEnv(
		v,
		p_curveCore,
		isCurveMode,
		posIdx
	);
	graph.setLiveSource(GuiGraphValues::liveOf(ctx.audioProcessor.stepTables, liveCode + LiveKey::ampEnv), ctx.audioProcessor.envLiveRate());
}

void GuiComponentAmpEnv::setEnabled(bool enabled) {
	outerEnabled = enabled;

	applyActive();
}

void GuiComponentAmpEnv::copyParams(CopyEnvAmpAdsr& copyObj) {
	copyObj.bypass = bypass.getToggleState();
	copyObj.ar = attack.getValue();
	copyObj.dr = decay.getValue();
	copyObj.sl = sustain.getValue();
	copyObj.rr = release.getValue();
	copyObj.endl = endLevel.getValue();
	copyObj.endlEnable = endLevelEnable.getToggleState();
	copyObj.stl = startLevel.getValue();
	copyObj.kor = kor.getToggleState();
	copyObj.alEnable = hasAttackLevel && alEnable.getToggleState();
	copyObj.al = hasAttackLevel ? (float)attackLevel.getValue() : 1.0f;
}

void GuiComponentAmpEnv::pasteParams(CopyEnvAmpAdsr& copyObj) {
	bypass.setToggleState(copyObj.bypass, juce::sendNotification);
	attack.setValue(copyObj.ar, juce::sendNotification);
	decay.setValue(copyObj.dr, juce::sendNotification);
	sustain.setValue(copyObj.sl, juce::sendNotification);
	release.setValue(copyObj.rr, juce::sendNotification);
	endLevel.setValue(copyObj.endl, juce::sendNotification);
	endLevelEnable.setToggleState(copyObj.endlEnable, juce::sendNotification);
	startLevel.setValue(copyObj.stl, juce::sendNotification);
	kor.setToggleState(copyObj.kor, juce::sendNotification);

	if (hasAttackLevel) {
		alEnable.setToggleState(copyObj.alEnable, juce::sendNotification);
		attackLevel.setValue(copyObj.al, juce::sendNotification);
	}
}

void GuiComponentAmpEnv::importParams()
{
	// ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
	// 読めるのはこの区分だけなので、ほかは選べない。
	ctx.editor.openParamBrowser(ctx.audioProcessor.defaultAmpEnvParamDir,
		{ EditorGuiText::ParamBrowser::kindAmpEnv },
		[this](const juce::File& file) { applyParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiComponentAmpEnv::applyParamFile(const juce::File& file)
{
	if (!file.existsAsFile()) return;

	CategoryLabel::LoadScope label(cat, file, ampEnvFormat.name);

	// 次回のダイアログ用にディレクトリを保存
	ctx.audioProcessor.defaultAmpEnvParamDir = file.getParentDirectory().getFullPathName();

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
		Io::ParamWriter writer(ampEnvFormat);

		writeParams(writer, Io::ParamKey::values);
		writer.hoist(Io::ParamKey::values);

		Io::writeConverted(file, writer);

		return;
	}

	auto reader = Io::ParamReader::open(file, ampEnvFormat);

	if (!reader.has_value()) return;

	// 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
	// 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
	GuiRefresh::Batch batch;

	bypass.setToggleState(reader->getBool("bypass", bypass.getToggleState()), juce::sendNotification);
	startLevel.setValue(reader->getFloat("startLevel", (float)startLevel.getValue()), juce::sendNotification);
	attack.setValue(reader->getFloat("attack", (float)attack.getValue()), juce::sendNotification);
	decay.setValue(reader->getFloat("decay", (float)decay.getValue()), juce::sendNotification);
	sustain.setValue(reader->getFloat("sustain", (float)sustain.getValue()), juce::sendNotification);
	release.setValue(reader->getFloat("release", (float)release.getValue()), juce::sendNotification);
	endLevel.setValue(reader->getFloat("endLevel", (float)endLevel.getValue()), juce::sendNotification);
	endLevelEnable.setToggleState(reader->getBool("endLevelEnable", endLevelEnable.getToggleState()), juce::sendNotification);
	kor.setToggleState(reader->getBool("kor", kor.getToggleState()), juce::sendNotification);

	// AL (4.5.0)。前のファイルには無いので、今の値のまま
	if (hasAttackLevel) {
		alEnable.setToggleState(reader->getBool("attackLevelEnable", alEnable.getToggleState()), juce::sendNotification);
		attackLevel.setValue(reader->getFloat("attackLevel", (float)attackLevel.getValue()), juce::sendNotification);
	}
}

void GuiComponentAmpEnv::exportParams()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    ctx.editor.openParamBrowserToSave(ctx.audioProcessor.defaultAmpEnvParamDir,
        { EditorGuiText::ParamBrowser::kindAmpEnv }, Io::Extension::AmpEnvParam,
        [this](const juce::File& file) { writeParamsFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiComponentAmpEnv::writeParamsFile(const juce::File& file)
{
    if (file == juce::File{}) return;

	// 次回のダイアログ用にディレクトリを保存
	ctx.audioProcessor.defaultAmpEnvParamDir = file.getParentDirectory().getFullPathName();

	Io::ParamWriter writer(ampEnvFormat);

	writer.set("bypass", bypass.getToggleState());
	writer.set("startLevel", (float)startLevel.getValue());
	writer.set("attack", (float)attack.getValue());
	writer.set("decay", (float)decay.getValue());
	writer.set("sustain", (float)sustain.getValue());
	writer.set("release", (float)release.getValue());
	writer.set("endLevel", (float)endLevel.getValue());
	writer.set("endLevelEnable", endLevelEnable.getToggleState());
	writer.set("kor", kor.getToggleState());

	if (hasAttackLevel) {
		writer.set("attackLevelEnable", alEnable.getToggleState());
		writer.set("attackLevel", (float)attackLevel.getValue());
	}

	CategoryLabel::write(cat, writer, file);
	writer.writeTo(file);
}

void GuiComponentAmpEnv::setImportingParams(juce::StringArray& lines, int& index) {
	bypass.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
	startLevel.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	attack.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	decay.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	sustain.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	release.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	kor.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
}

void GuiComponentAmpEnv::readParams(const Io::ParamReader& reader, const juce::String& key)
{
    auto r = reader.child(key);

	bypass.setToggleState(r.getBool("bypass", bypass.getToggleState()), juce::sendNotification);
	startLevel.setValue(r.getFloat("startLevel", (float)startLevel.getValue()), juce::sendNotification);
	attack.setValue(r.getFloat("attack", (float)attack.getValue()), juce::sendNotification);
	decay.setValue(r.getFloat("decay", (float)decay.getValue()), juce::sendNotification);
	sustain.setValue(r.getFloat("sustain", (float)sustain.getValue()), juce::sendNotification);
	release.setValue(r.getFloat("release", (float)release.getValue()), juce::sendNotification);
	endLevel.setValue(r.getFloat("endLevel", (float)endLevel.getValue()), juce::sendNotification);
	endLevelEnable.setToggleState(r.getBool("endLevelEnable", endLevelEnable.getToggleState()), juce::sendNotification);
	kor.setToggleState(r.getBool("kor", kor.getToggleState()), juce::sendNotification);

	if (hasAttackLevel) {
		alEnable.setToggleState(r.getBool("attackLevelEnable", alEnable.getToggleState()), juce::sendNotification);
		attackLevel.setValue(r.getFloat("attackLevel", (float)attackLevel.getValue()), juce::sendNotification);
	}
}

juce::String GuiComponentAmpEnv::getExportedParams() {
	juce::String content = "";

	content += juce::String(bypass.getToggleState() ? 1 : 0) + "\n";
	content += juce::String(startLevel.getValue(), Global::floatDecimalPlaces) + "\n";
	content += juce::String(attack.getValue(), Global::floatDecimalPlaces) + "\n";
	content += juce::String(decay.getValue(), Global::floatDecimalPlaces) + "\n";
	content += juce::String(sustain.getValue(), Global::floatDecimalPlaces) + "\n";
	content += juce::String(release.getValue(), Global::floatDecimalPlaces) + "\n";
	content += juce::String(kor.getToggleState() ? 1 : 0) + "\n";

	return content;
}

void GuiComponentAmpEnv::writeParams(Io::ParamWriter& writer, const juce::String& key)
{
    auto w = writer.child(key);

	w.set("bypass", bypass.getToggleState());
	w.set("startLevel", (float)startLevel.getValue());
	w.set("attack", (float)attack.getValue());
	w.set("decay", (float)decay.getValue());
	w.set("sustain", (float)sustain.getValue());
	w.set("release", (float)release.getValue());
	w.set("endLevel", (float)endLevel.getValue());
	w.set("endLevelEnable", endLevelEnable.getToggleState());
	w.set("kor", kor.getToggleState());

	if (hasAttackLevel) {
		w.set("attackLevelEnable", alEnable.getToggleState());
		w.set("attackLevel", (float)attackLevel.getValue());
	}
}
