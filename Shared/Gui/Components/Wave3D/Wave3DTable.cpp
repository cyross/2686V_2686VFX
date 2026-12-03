#include "./Wave3DTable.h"

#include <algorithm>
#include <cmath>

#include "./Wave3DMath.h"
#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Synth/PcmToneTable.h"
#include "Shared/Processor/AdpcmPlus/ProcessorAdpcmPlusKeys.h"
#include "Shared/Processor/Wavetable/ProcessorWtKeys.h"
#include "Shared/Processor/Wt2/ProcessorWt2Keys.h"
#include "Shared/Processor/WtPlus/ProcessorWtPlusKeys.h"

namespace
{
	using Source = Wave3DTable::Source;

	bool isMod(Source source)
	{
		return source == Source::wtPitchMod || source == Source::wtAmpMod
			|| source == Source::wt2PitchMod || source == Source::wt2AmpMod;
	}

	juce::String modPrefix(Source source)
	{
		return (source == Source::wtPitchMod || source == Source::wtAmpMod) ? WtPrKey::prefix : Wt2PrKey::prefix;
	}

	bool isAmp(Source source)
	{
		return source == Source::wtAmpMod || source == Source::wt2AmpMod;
	}

	// 変調波形の置き場所の鍵 (PITCH はチャンネルの頭、AMP はそれに尻尾を足したもの)
	juce::String modWaveKey(Source source)
	{
		return modPrefix(source) + (isAmp(source) ? CPK::WtAmpMod::waveStoreSuffix : juce::String());
	}

	// 鳴らしている変調波形のスロットのパラメータ
	juce::String modSlotParam(Source source)
	{
		return modPrefix(source) + (isAmp(source) ? CPK::WtAmpMod::waveSlot : CPK::WtMod::waveSlot);
	}

	juce::String adpcmPlusSlotPrefix(int slot)
	{
		return AdpcmPlusPrKey::prefix + CPK::AdpcmPlus::slot + juce::String(slot);
	}
}

juce::String Wave3DTable::name(Source source)
{
	switch (source)
	{
	case Source::wtPlus: return "WT+";
	case Source::wtPitchMod: return "WT PITCH MOD";
	case Source::wtAmpMod: return "WT AMP MOD";
	case Source::wt2PitchMod: return "WT2 PITCH MOD";
	case Source::wt2AmpMod: return "WT2 AMP MOD";
	case Source::adpcmPlus: return "ADPCM+";
	default: return {};
	}
}

bool GuiWave3DTable::available(Source source) const
{
	if (source == Source::wtPlus) return ctx.audioProcessor.wtPlusWaveSlotsForView() != nullptr;

	if (isMod(source)) return ctx.apvts.getParameter(modSlotParam(source)) != nullptr;

	if (source == Source::adpcmPlus)
	{
		double rate = 0.0;

		return ctx.audioProcessor.adpcmPlusSampleForView(0, rate) != nullptr;
	}

	return false;
}

bool GuiWave3DTable::anyAvailable() const
{
	for (int i = 0; i < Wave3DTable::sourceCount; ++i)
		if (available((Source)i)) return true;

	return false;
}

Wave3DTable::Source GuiWave3DTable::firstAvailable() const
{
	for (int i = 0; i < Wave3DTable::sourceCount; ++i)
		if (available((Source)i)) return (Source)i;

	return Source::wtPlus;
}

int GuiWave3DTable::currentFrom(const juce::String& paramId, int count) const
{
	if (auto* value = ctx.apvts.getRawParameterValue(paramId))
		return juce::jlimit(0, count - 1, (int)std::lround(value->load()));

	return 0;
}

const Wave3DTable::Slots& GuiWave3DTable::collect(Source source, int points)
{
	m_slots.current = 0;
	m_slots.rows.clear();

	if (!available(source)) return m_slots;

	if (source == Source::wtPlus) collectWtPlus(points);
	else if (isMod(source)) collectMod(modWaveKey(source), modSlotParam(source), points);
	else if (source == Source::adpcmPlus) collectAdpcmPlus(points);

	return m_slots;
}

void GuiWave3DTable::collectWtPlus(int points)
{
	const auto& slots = *ctx.audioProcessor.wtPlusWaveSlotsForView();

	m_slots.current = currentFrom(WtPlusPrKey::prefix + CPK::Wt::slot, Global::WtPlus::slots);

	for (const auto& slot : slots)
		m_slots.rows.push_back(slot.data.empty() ? std::vector<float>() : Wave3DMath::resample(slot.data, points));
}

void GuiWave3DTable::collectMod(const juce::String& waveKey, const juce::String& slotParam, int points)
{
	m_slots.current = currentFrom(slotParam, Global::WtMod::slots);
	m_slots.rows.assign((size_t)Global::WtMod::slots, {});

	const auto it = ctx.audioProcessor.modWaveSlots.find(waveKey);

	if (it == ctx.audioProcessor.modWaveSlots.end()) return;

	for (int i = 0; i < Global::WtMod::slots; ++i)
	{
		const auto& slot = it->second[(size_t)i];

		if (!slot.hasData) continue;

		m_slots.rows[(size_t)i] = Wave3DMath::resample(std::vector<float>(slot.data.begin(), slot.data.end()), points);
	}
}

void GuiWave3DTable::collectAdpcmPlus(int points)
{
	namespace Fit = CPV::Pcm::ToneFit;

	constexpr int count = Global::AdpcmPlus::slots;

	m_slots.current = currentFrom(AdpcmPlusPrKey::prefix + CPK::AdpcmPlus::slot, count);
	m_pcmKeys.resize((size_t)count);
	m_pcmRows.resize((size_t)count);

	const auto paramOf = [this](const juce::String& id, float fallback) {
		auto* value = ctx.apvts.getRawParameterValue(id);

		return value != nullptr ? value->load() : fallback;
	};

	for (int i = 0; i < count; ++i)
	{
		double rate = 0.0;
		const auto* sample = ctx.audioProcessor.adpcmPlusSampleForView(i, rate);
		const auto prefix = adpcmPlusSlotPrefix(i);

		PcmKey key;

		if (sample != nullptr && !sample->empty())
		{
			const size_t total = sample->size();

			// 区間は鳴らすときと同じに切り出す (P.OFFSET はミリ秒、P.RATIO は残りの割合)
			const double offsetMs = paramOf(prefix + CPK::pcmOffset, 0.0f);
			const double ratio = paramOf(prefix + CPK::pcmRatio, 1.0f);
			const bool tone = paramOf(prefix + CPK::pcmTone, 0.0f) > 0.5f;
			const int fit = (int)std::lround(paramOf(prefix + CPK::pcmToneFit, (float)Fit::initial));

			key.data = sample->data();
			key.size = total;
			key.start = std::min((size_t)std::max(0.0, offsetMs / 1000.0 * rate), total - 1);
			key.length = std::min(total - key.start, (size_t)std::max(1.0, (double)(total - key.start) * ratio));
			key.fit = (tone && PcmToneTable::usesTable(fit)) ? fit : -1;
			key.points = points;
		}

		if (key == m_pcmKeys[(size_t)i] && (key.data == nullptr || !m_pcmRows[(size_t)i].empty()))
		{
			m_slots.rows.push_back(m_pcmRows[(size_t)i]);
			continue;
		}

		m_pcmKeys[(size_t)i] = key;

		std::vector<float> row;

		if (key.data != nullptr)
		{
			if (key.fit >= 0)
			{
				// 音色モードで鳴らすときの表そのもの
				std::vector<float> table;

				PcmToneTable::build(key.fit, std::vector<float>(key.data + key.start, key.data + key.start + key.length), table);

				row = Wave3DMath::resample(table, points);
			}
			else
			{
				// 区間全体を 1 周期へ間引く
				row.resize((size_t)points);

				for (int k = 0; k < points; ++k)
					row[(size_t)k] = key.data[key.start + std::min(key.length - 1, (size_t)((double)k * (double)key.length / (double)points))];
			}
		}

		m_pcmRows[(size_t)i] = row;
		m_slots.rows.push_back(std::move(row));
	}
}
