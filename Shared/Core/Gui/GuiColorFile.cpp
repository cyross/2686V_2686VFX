#include "./GuiColorFile.h"

#include "./GuiColor.h"
#include "./GuiColorTheme.h"
#include "../Io/ParamFile.h"

namespace
{
	const juce::Identifier generatedKey("generated");

	// 書いた色の印。名前と値を並べたもののハッシュ
	juce::String stampOf(const juce::var& colours)
	{
		juce::String all;

		if (const auto* object = colours.getDynamicObject())
			for (const auto& p : object->getProperties()) all << p.name.toString() << "=" << p.value.toString() << ";";

		return juce::String::toHexString(all.hashCode64());
	}

	juce::String textFor(const GuiColorFile::ColourOf& colourOf)
	{
		auto* colours = new juce::DynamicObject();
		const juce::var held(colours);

		for (const auto& kv : GuiColor::registry())
			colours->setProperty(kv.first, colourOf(kv.first, kv.second->defaultColour()).toDisplayString(true));

		auto* root = new juce::DynamicObject();
		const juce::var out(root);

		root->setProperty("format", GuiColorFile::format);
		root->setProperty("version", GuiColorFile::version);
		root->setProperty(generatedKey, stampOf(held));
		root->setProperty("colors", held);

		// 名前が決まっているので、書き出す形の設定に関わらず JSON で書く
		return juce::JSON::toString(out);
	}

	// 無ければ書く。手を付けられていないものは、中身が変わったときだけ書き直す
	void refresh(const juce::File& file, const GuiColorFile::ColourOf& colourOf)
	{
		if (file.existsAsFile() && !GuiColorFile::isUntouched(file)) return;

		const auto text = textFor(colourOf);

		if (file.existsAsFile() && file.loadFileAsString() == text) return;

		file.replaceWithText(text);
	}

	juce::Colour defaultOf(const juce::String&, juce::Colour colour) { return colour; }
}

namespace GuiColorFile
{
	juce::Colour parseColour(const juce::String& text)
	{
		const auto colour = juce::Colour::fromString(text);

		return text.trim().length() <= 6 ? colour.withAlpha((juce::uint8)0xff) : colour;
	}

	bool saveAll(const juce::File& file)
	{
		return saveAll(file, [](const juce::String& id, juce::Colour) { return GuiColor::registry().at(id)->get(); });
	}

	bool saveAll(const juce::File& file, const ColourOf& colourOf)
	{
		return file.replaceWithText(textFor(colourOf));
	}

	bool isUntouched(const juce::File& file)
	{
		const auto root = Io::readValueFrom(file);
		const auto stamp = root[generatedKey].toString();

		return stamp.isNotEmpty() && stamp == stampOf(root["colors"]);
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

			GuiColor::setColour(kv.first, parseColour(text));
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

		GuiColor::ensureDefaults();

		if (folder.isDirectory()) refresh(file, defaultOf);
		if (file.existsAsFile()) apply(file);

		if (settings.existsAsFile() && !Io::isLegacyFile(settings)) applyColours(Io::readValueFrom(settings)["colors"]);
	}

	void writeThemes(const juce::File& folder)
	{
		if (!folder.isDirectory()) return;

		GuiColor::ensureDefaults();

		refresh(folder.getChildFile("default_colors" + extension), defaultOf);

		for (const auto& theme : GuiColorTheme::all())
			refresh(folder.getChildFile(theme.name + extension), [&theme](const juce::String& id, juce::Colour c) { return GuiColorTheme::colourFor(theme, id, c); });
	}

	void applyOnce(juce::AudioProcessor::WrapperType wrapper, const juce::File& folder, const juce::File& settings, const juce::String& themes)
	{
		// テストや道具から直に作られたときは、ユーザーのフォルダーへ触らない
		if (wrapper == juce::AudioProcessor::wrapperType_Undefined) return;

		static bool done = false;

		if (done) return;

		done = true;
		applyAtStartup(folder, settings);

		if (juce::File::isAbsolutePath(themes)) writeThemes(juce::File(themes));
	}
}
