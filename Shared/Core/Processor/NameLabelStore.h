#pragma once

#include <JuceHeader.h>

#include <map>
#include <optional>

#include "../Const/ConstGlobal.h"
#include "./ProcessorKeys.h"

// ============================================================================
// 識別用ラベル (4.5.0)
// ============================================================================
// オペレーター・RHYTHM のパッド・WT+ / ADPCM+ のスロット・WT AMP / PITCH MOD の
// 波形スロットに付ける名前。見分けるための字だけで、音には影響しない。
//
// 文字列なのでオートメーションのパラメータ (APVTS) にはせず、プロセッサがここに
// 持って state とプリセットへ書く。
//
// 持つのは付けたものだけ。鍵が無ければ、そのまとまりの初期の名前 (パッドは BD・SD
// など、ほかは空) になる。
namespace NameLabel
{
	// パラメータファイルとプリセットで使う名前
	inline const juce::String fileKey = "NAME_LABEL";

	// チャンネル自体のラベルの名前。ほかのラベルとは分けて書く
	inline const juce::String channelFileKey = "CHANNEL_LABEL";
	inline const juce::String channelTail = "_CHANNEL_LABEL";

	// 長すぎる名前は、書き出しと画面のために切る
	inline constexpr int maxLength = 64;

	// ひとまとまりのラベル。同じ名前が重なっていないかは、この中で見る
	struct Group
	{
		juce::String head;             // 鍵の頭。後ろに番号 (0〜) が付く
		int count = 0;
		int firstNumber = 0;           // 画面に出す番号の始まり
		juce::StringArray defaults;    // 付けていないときの名前。無ければ空
		bool numberAlways = false;     // 名前が空でも「N:」の形で出すか
		bool single = false;           // 1 つだけのもの。番号を付けず、head をそのまま鍵にする

		juce::String key(int index) const { return single ? head : head + juce::String(index); }
		juce::String defaultName(int index) const { return defaults[index]; }
	};

	// ---- まとまりごとの鍵。パラメータの ID と同じ綴りにしてある
	inline juce::String opKey(const juce::String& channel, int index) { return channel + CPK::op + juce::String(index); }
	inline juce::String rhythmPadKey(int index) { return "RHYTHM_PAD" + juce::String(index); }
	inline juce::String wtPlusSlotKey(int index) { return "WTPLUS_SLOT" + juce::String(index); }
	inline juce::String adpcmPlusSlotKey(int index) { return "ADPCMP_SLOT" + juce::String(index); }

	// WT AMP / PITCH MOD。waveKey は波形の置き場を引く鍵 (modWavePaths)
	inline juce::String modWaveHead(const juce::String& waveKey) { return waveKey + "_WAVE"; }
	inline juce::String modWaveKey(const juce::String& waveKey, int slot) { return modWaveHead(waveKey) + juce::String(slot); }

	inline Group ops(const juce::String& channel, int count) { return { channel + CPK::op, count, 1, {}, true }; }

	inline Group rhythmPads(int count)
	{
		return { "RHYTHM_PAD", count, 1, { "BD", "SD", "RIM", "TOM", "CYMBAL", "HI-HAT", "PERC1", "PERC2" }, true };
	}

	inline Group wtPlusSlots() { return { "WTPLUS_SLOT", Global::WtPlus::slots, 0, {}, false }; }
	inline Group adpcmPlusSlots() { return { "ADPCMP_SLOT", Global::AdpcmPlus::slots, 0, {}, false }; }
	inline Group modWaves(const juce::String& waveKey) { return { modWaveHead(waveKey), Global::WtMod::slots, 0, {}, false }; }

	// チャンネル自体のラベル。チャンネルに 1 つだけ (code は "OPNA" のようなパラメータの頭)
	inline Group channel(const juce::String& code) { return { code + channelTail, 1, 0, {}, false }; }

	inline bool isChannelKey(const juce::String& key) { return key.endsWith(channelTail + "0"); }

	// ファイルの名前を持つラベル (波形メモリ・エフェクト・FX の順番・区分)。
	// scope はどこのものか ("OPNA_"・"OPNA_OP2_" など。鍵の頭にだけ付く)、name はファイルに書く名前の頭
	struct Slot
	{
		static inline const juce::String labelTail = "_LABEL";
		static inline const juce::String fileTail = "_FILENAME";

		juce::String scope;
		juce::String name;

		juce::String labelKey() const { return scope + name + labelTail; }
		juce::String fileKey() const { return scope + name + fileTail; }

		Group group() const { return { labelKey(), 1, 0, {}, false, true }; }
	};

	inline const juce::String categoryHead = "CATEGORY_";

	inline Slot waveMemory(const juce::String& code) { return { code + "_", "WT_CUSTOM" }; }
	inline Slot effect() { return { "FX_", "EFFECT" }; }
	inline Slot fxOrder() { return { "FX_", "FX_ORDER" }; }

	// ファイルの名前を持つラベルの鍵か (チャンネルのラベルの鍵は番号で終わるので、ここには入らない)
	inline bool isFileLabelKey(const juce::String& key) { return key.endsWith(Slot::labelTail) || key.endsWith(Slot::fileTail); }

	// オペレーターのラベルの鍵か (OPNA_OP2 など。その下の波形 OPNA_OP2_WAVE1 は違う)
	inline bool isOpKey(const juce::String& key)
	{
		const int at = key.lastIndexOf(CPK::op);

		if (at < 0) return false;

		const auto rest = key.substring(at + CPK::op.length());

		return rest.isNotEmpty() && rest.containsOnly("0123456789");
	}

	// 1 行の短い文字にそろえる
	inline juce::String clean(const juce::String& text)
	{
		return text.replaceCharacters("\r\n\t", "   ").trim().substring(0, maxLength).trim();
	}

	// ファイルの名前は切らない (吹き出しに拡張子まで出す)
	inline juce::String cleanFor(const juce::String& key, const juce::String& text)
	{
		return key.endsWith(Slot::fileTail) ? text.replaceCharacters("\r\n\t", "   ").trim() : clean(text);
	}
}

// ラベルの置き場。変わったら ChangeBroadcaster で画面へ知らせる。
//
// DAW はほかのスレッドで state を差し替えることがあるので、中身は鍵を掛けて触る。
class NameLabelStore : public juce::ChangeBroadcaster
{
public:
	using Map = std::map<juce::String, juce::String>;

	// 付けてある名前。付けていなければ空の optional
	std::optional<juce::String> find(const juce::String& key) const
	{
		const juce::ScopedLock sl(m_lock);

		auto it = m_labels.find(key);

		return it == m_labels.end() ? std::nullopt : std::optional<juce::String>(it->second);
	}

	juce::String get(const NameLabel::Group& group, int index) const
	{
		return find(group.key(index)).value_or(group.defaultName(index));
	}

	// 画面に出す形。「N: ラベル」。スロットは名前が空なら番号だけ
	juce::String text(const NameLabel::Group& group, int index) const
	{
		const auto number = juce::String(index + group.firstNumber);
		const auto label = get(group, index);

		if (label.isEmpty()) return group.numberAlways ? number + ":" : number;

		return number + ": " + label;
	}

	// アルゴリズムの図とマトリックスの吹き出しに出す形。「N: ラベル」。名前が空なら番号だけ
	juce::String tipText(const NameLabel::Group& group, int index) const
	{
		const auto number = juce::String(index + group.firstNumber);
		const auto label = get(group, index);

		return label.isEmpty() ? number : number + ": " + label;
	}

	// 同じまとまりの、ほかの番号に同じ名前があるか。空どうしは重なりとみなさない
	bool isUsedByOther(const NameLabel::Group& group, int index, const juce::String& label) const
	{
		if (label.isEmpty()) return false;

		for (int i = 0; i < group.count; ++i)
		{
			if (i != index && get(group, i) == label) return true;
		}

		return false;
	}

	void set(const juce::String& key, const juce::String& label) { assign(key, NameLabel::cleanFor(key, label)); }

	// 付けていない (初期の名前の) 状態へ戻す
	void reset(const juce::String& key) { assign(key, std::nullopt); }

	void assign(const juce::String& key, const std::optional<juce::String>& label)
	{
		{
			const juce::ScopedLock sl(m_lock);

			auto it = m_labels.find(key);

			if (label.has_value())
			{
				if (it != m_labels.end() && it->second == *label) return;

				m_labels[key] = *label;
			}
			else
			{
				if (it == m_labels.end()) return;

				m_labels.erase(it);
			}
		}

		notify();
	}

	// head で始まる鍵のもの
	Map withHead(const juce::String& head) const
	{
		const juce::ScopedLock sl(m_lock);

		Map out;

		for (const auto& [key, label] : m_labels)
		{
			if (key.startsWith(head)) out[key] = label;
		}

		return out;
	}

	// head で始まる鍵のものを、まとめて入れ替える
	void replaceHead(const juce::String& head, const Map& labels)
	{
		{
			const juce::ScopedLock sl(m_lock);

			std::erase_if(m_labels, [&head](const auto& item) { return item.first.startsWith(head); });

			for (const auto& [key, label] : labels) m_labels[key] = label;
		}

		notify();
	}

	// チャンネル・オペレーター・区分などのラベルだけを消す。波形のラベルは波形と一緒に消えるので触らない。
	// code は "OPNA_" のようなチャンネルの頭。空なら全部
	void resetChannel(const juce::String& code = {})
	{
		{
			const juce::ScopedLock sl(m_lock);

			std::erase_if(m_labels, [&code](const auto& item) {
				return item.first.startsWith(code)
					&& (NameLabel::isOpKey(item.first) || NameLabel::isChannelKey(item.first) || NameLabel::isFileLabelKey(item.first));
			});
		}

		notify();
	}

	void replaceAll(Map labels)
	{
		{
			const juce::ScopedLock sl(m_lock);

			m_labels = std::move(labels);
		}

		notify();
	}

	// ---- state とプリセット
	// <NAME_LABEL OPNA_OP0="..." RHYTHM_PAD2="..."/> の形で書く。1 つも付けていなくても
	// 要素は書く (要素が無いのは、ラベルが無かったころのもの)。
	// チャンネルのラベルは <CHANNEL_LABEL OPNA="..." SSG="..."/> に分ける
	void write(juce::XmlElement& xml) const
	{
		const juce::ScopedLock sl(m_lock);

		auto* element = xml.createNewChildElement(NameLabel::fileKey);

		auto* channels = xml.createNewChildElement(NameLabel::channelFileKey);

		for (const auto& [key, label] : m_labels)
		{
			if (NameLabel::isChannelKey(key)) channels->setAttribute(key.upToLastOccurrenceOf(NameLabel::channelTail, false, false), label);
			else element->setAttribute(key, label);
		}
	}

	// 取り出して xml からは外す (APVTS へ渡さないため)。書かれていなければ空の optional
	static std::optional<Map> take(juce::XmlElement& xml)
	{
		Map labels;

		if (auto* channels = xml.getChildByName(NameLabel::channelFileKey))
		{
			for (int i = 0; i < channels->getNumAttributes(); ++i)
			{
				labels[NameLabel::channel(channels->getAttributeName(i)).key(0)] = NameLabel::clean(channels->getAttributeValue(i));
			}

			xml.removeChildElement(channels, true);
		}

		auto* element = xml.getChildByName(NameLabel::fileKey);

		if (element == nullptr) return std::nullopt;

		for (int i = 0; i < element->getNumAttributes(); ++i)
		{
			labels[element->getAttributeName(i)] = NameLabel::cleanFor(element->getAttributeName(i), element->getAttributeValue(i));
		}

		xml.removeChildElement(element, true);

		return labels;
	}

private:
	Map m_labels;
	juce::CriticalSection m_lock;

	// 画面のスレッドならその場で、ほかのスレッドならあとで知らせる
	void notify()
	{
		if (juce::MessageManager::existsAndIsCurrentThread()) sendSynchronousChangeMessage();
		else sendChangeMessage();
	}
};
