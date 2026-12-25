#include "./GuiColorFile.h"

#include "./GuiColor.h"
#include "../Io/ParamFile.h"

namespace GuiColorFile
{
	bool saveAll(const juce::File& file)
	{
		auto* colours = new juce::DynamicObject();

		for (const auto& kv : GuiColor::registry()) colours->setProperty(kv.first, kv.second->get().toDisplayString(true));

		auto* root = new juce::DynamicObject();

		root->setProperty("format", format);
		root->setProperty("version", version);
		root->setProperty("colors", juce::var(colours));

		// 名前が決まっているので、書き出す形の設定に関わらず JSON で書く
		return file.replaceWithText(juce::JSON::toString(juce::var(root)));
	}

	bool applyColours(const juce::var& colours)
	{
		const auto* object = colours.getDynamicObject();

		if (object == nullptr) return false;

		bool applied = false;

		for (const auto& kv : GuiColor::registry())
		{
			const auto text = object->getProperty(kv.first).toString();

			// 手で書き換えて壊れた値は飛ばす (透明な黒になってしまうため)
			if (text.isEmpty() || !text.containsOnly("0123456789abcdefABCDEF")) continue;

			GuiColor::setColour(kv.first, juce::Colour::fromString(text));
			applied = true;
		}

		return applied;
	}

	bool apply(const juce::File& file)
	{
		const auto root = Io::readValueFrom(file);

		if (root["format"].toString() != format) return false;

		return applyColours(root["colors"]);
	}

	void applyAtStartup(const juce::File& folder, const juce::File& settings)
	{
		const auto file = folder.getChildFile(startupName);

		if (file.existsAsFile()) apply(file);
		else if (folder.isDirectory()) saveAll(file);

		if (settings.existsAsFile() && !Io::isLegacyFile(settings)) applyColours(Io::readValueFrom(settings)["colors"]);
	}

	void applyOnce(juce::AudioProcessor::WrapperType wrapper, const juce::File& folder, const juce::File& settings)
	{
		// テストや道具から直に作られたときは、ユーザーのフォルダーへ触らない
		if (wrapper == juce::AudioProcessor::wrapperType_Undefined) return;

		static bool done = false;

		if (done) return;

		done = true;
		applyAtStartup(folder, settings);
	}
}
