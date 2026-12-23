#pragma once

#include <array>
#include <cmath>
#include <optional>

#include <JuceHeader.h>

#include "./ParamFile.h"
#include "../Const/ConstFileValues.h"
#include "../Processor/ProcessorKeys.h"

// ============================================================================
// MIDI 区分のファイル (4.5.0)
// ============================================================================
// 「インポート」「エクスポート」のファイル (*.midiParam.json / .yaml) と、起動時に
// 読む標準設定ファイル (midi_std.params.json) は中身が同じ。
//
// MIDI の設定は音源によらず 1 組だけなので、画面の部品を通さず APVTS へ直に
// 読み書きする。起動時 (画面が無い) と、ボタンを押したときで同じものを使える。
namespace MidiParamFile
{
	inline const Io::ParamFormat format{ "midi", 1 };

	struct Item
	{
		juce::String key;     // ファイルの中の名前
		juce::String paramId;
		bool isToggle;
	};

	inline const std::array<Item, 4>& items()
	{
		static const std::array<Item, 4> table{ {
			{ "monoMode", CPK::Midi::monoMode, true },
			{ "useVelocity", CPK::Midi::useVelocity, true },
			{ "fixedVelocity", CPK::Midi::fixedVelocity, false },
			{ "pitchResetOnLegato", CPK::Midi::pitchResetOnLegato, true },
		} };

		return table;
	}

	// ファイルに書かれた値。書かれていなければ空
	inline std::optional<float> valueIn(const Io::ParamReader& reader, const Item& item)
	{
		if (!reader.keys().contains(item.key)) return std::nullopt;

		const float value = item.isToggle ? (reader.getBool(item.key) ? 1.0f : 0.0f) : reader.getFloat(item.key);

		return std::isfinite(value) ? std::optional<float>(value) : std::nullopt;
	}

	// 読んで反映する。書かれていない項目は今の値のまま。読めなければ false
	inline bool load(const juce::File& file, juce::AudioProcessorValueTreeState& apvts, bool tellIfLegacy)
	{
		const auto reader = Io::ParamReader::open(file, format, tellIfLegacy);

		if (!reader.has_value()) return false;

		// 1 回の Undo でまとめて戻せるようにする
		if (apvts.undoManager != nullptr) apvts.undoManager->beginNewTransaction();

		for (const auto& item : items())
		{
			const auto value = valueIn(*reader, item);
			auto* param = apvts.getParameter(item.paramId);

			if (!value.has_value() || param == nullptr) continue;

			param->beginChangeGesture();
			param->setValueNotifyingHost(param->convertTo0to1(*value));
			param->endChangeGesture();
		}

		return true;
	}

	inline Io::ParamWriter writerFor(const juce::AudioProcessorValueTreeState& apvts)
	{
		Io::ParamWriter writer(format);

		for (const auto& item : items())
		{
			const float value = apvts.getRawParameterValue(item.paramId)->load();

			if (item.isToggle) writer.set(item.key, value >= 0.5f);
			else writer.set(item.key, value);
		}

		return writer;
	}

	inline bool save(const juce::File& file, const juce::AudioProcessorValueTreeState& apvts)
	{
		return writerFor(apvts).writeTo(file);
	}

	// ------------------------------------------------------------------------
	// 標準設定ファイル
	// ------------------------------------------------------------------------
	// テストが、使っている人の標準設定を読んだり上書きしたりしないように差し替える置き場。
	// 空なら pluginDir を使う
	inline juce::File& standardDirectoryForTests()
	{
		static juce::File directory;

		return directory;
	}

	inline juce::File standardFile(const juce::File& pluginDir)
	{
		const auto& forTests = standardDirectoryForTests();

		return (forTests == juce::File() ? pluginDir : forTests).getChildFile("midi_std.params.json");
	}

	// 名前が .json と決まっているので、設定ファイルの形式の選択によらず JSON で書く
	inline bool saveStandard(const juce::File& pluginDir, const juce::AudioProcessorValueTreeState& apvts)
	{
		return writerFor(apvts).writeTo(standardFile(pluginDir), Io::FileFormat::json);
	}

	inline bool loadStandard(const juce::File& pluginDir, juce::AudioProcessorValueTreeState& apvts, bool tellIfLegacy)
	{
		return load(standardFile(pluginDir), apvts, tellIfLegacy);
	}

	// 起動したとき。標準設定ファイルがあれば当てる。Undo で当てる前へ戻らないようにする
	inline void applyAtStartup(const juce::File& pluginDir, juce::AudioProcessorValueTreeState& apvts)
	{
		if (!loadStandard(pluginDir, apvts, false)) return;

		apvts.copyState(); // 値を state へ移し切ってから、履歴を消す

		if (apvts.undoManager != nullptr) apvts.undoManager->clearUndoHistory();
	}

	// スタンドアロンの起動時だけ、標準設定を前回の状態より優先するための印。
	//
	// スタンドアロンは起動すると前回の終了時の状態を読み戻す。そこには MIDI の設定も
	// 必ず入っているので、そのままでは標準設定が 2 回目の起動から効かない。
	// 読み戻しは画面を作る前に 1 度だけ走るので、最初の状態を読むか、画面を作るまでを
	// 起動時とみなす。あとから読むプリセットや状態は、書かれている MIDI の設定が優先。
	class StandaloneStartup
	{
	public:
		explicit StandaloneStartup(juce::AudioProcessor::WrapperType wrapper)
			: m_starting(wrapper == juce::AudioProcessor::wrapperType_Standalone)
		{
		}

		// 状態を読んだあと
		void stateLoaded(const juce::File& pluginDir, juce::AudioProcessorValueTreeState& apvts)
		{
			if (m_starting) applyAtStartup(pluginDir, apvts);

			m_starting = false;
		}

		// 画面を作るとき
		void editorCreated() { m_starting = false; }

	private:
		bool m_starting;
	};

	// プリセットや DAW の状態を読む前。MIDI の設定が書かれていればそちらを使い、
	// 書かれていない項目だけを標準設定で埋める
	inline void fillMissing(const juce::File& pluginDir, juce::XmlElement& state, const juce::AudioProcessorValueTreeState& apvts)
	{
		std::optional<Io::ParamReader> reader;

		for (const auto& item : items())
		{
			auto* child = state.getChildByAttribute(Io::StateKey::id, item.paramId);

			if (child != nullptr && child->getStringAttribute(Io::StateKey::value).isNotEmpty()) continue;

			// ほとんどの状態には全部書かれているので、要るときだけ開く
			if (!reader.has_value()) reader = Io::ParamReader::open(standardFile(pluginDir), format, false);
			if (!reader.has_value()) return;

			const auto value = valueIn(*reader, item);
			const auto* param = apvts.getParameter(item.paramId);

			if (!value.has_value() || param == nullptr) continue;

			if (child == nullptr)
			{
				child = state.createNewChildElement(Io::StateKey::param);
				child->setAttribute(Io::StateKey::id, item.paramId);
			}

			child->setAttribute(Io::StateKey::value,
				juce::var((double)param->convertFrom0to1(param->convertTo0to1(*value))).toString());
		}
	}
}
