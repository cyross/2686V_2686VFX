#include "./GuiColorTheme.h"

#include <cmath>

namespace GuiColorTheme
{
	namespace
	{
		// 黒い文字を載せる地は、これより暗くしない (オフブラックとの対比が約 5.8)
		constexpr float brightFloor = 0.25f;

		// 地が明るいか暗いかの境
		constexpr float middle = 0.18f;

		// 色みがあるとみなす、RGB の最大と最小の差
		constexpr int chromaFloor = 20;

		// 色相と濃さを決めて、狙った明るさになる色を探す
		juce::Colour withLuminance(float hue, float saturation, float target)
		{
			float lo = 0.0f, hi = 1.0f;

			for (int i = 0; i < 16; ++i)
			{
				const float mid = (lo + hi) * 0.5f;

				(luminance(juce::Colour::fromHSL(hue, saturation, mid, 1.0f)) < target ? lo : hi) = mid;
			}

			return juce::Colour::fromHSL(hue, saturation, (lo + hi) * 0.5f, 1.0f);
		}

		bool isChromatic(juce::Colour c)
		{
			const int hi = juce::jmax(c.getRed(), c.getGreen(), c.getBlue());
			const int lo = juce::jmin(c.getRed(), c.getGreen(), c.getBlue());

			return hi - lo >= chromaFloor;
		}

		// 役目は名前の末尾で見分ける
		struct Role
		{
			bool text = false;       // 文字
			bool surface = false;    // 文字や絵を載せる地
			bool line = false;       // 枠や区切りの線
			bool distinct = false;   // 並べて見分ける色 (オペレーターの番号、制御点)
		};

		Role roleOf(const juce::String& id)
		{
			const auto leaf = id.fromLastOccurrenceOf(".", false, false);
			Role r;

			r.text = leaf.contains("Text") || leaf == "Fg" || leaf == "defaultFgColor";
			r.line = !r.text && (leaf.contains("Border") || leaf.contains("Frame") || leaf.contains("Outline") || leaf.contains("Divider"));
			r.surface = !r.text && !r.line && (leaf.contains("Bg") || leaf.contains("Backdrop") || leaf.contains("Board") || leaf.contains("Band")
				|| leaf == "Trough" || leaf == "Shade" || id.startsWith("Tab.") || id.startsWith("FxGroup.")
				|| id.contains("ResetBtn") || id.contains("Nudge") || id.startsWith("MulRatio.") || id.startsWith("SsgSwButtons."));
			r.distinct = id.startsWith("AlgRouting.Op") || id.startsWith("CurveGraph.") || id.startsWith("LevelMeter.");

			return r;
		}

		// 明るい地を、その色相でいちばん鮮やかな明るさ (HSL の真ん中) へ近づけたときの明るさ
		float vividLuminance(float hue, float lum)
		{
			const float pure = luminance(juce::Colour::fromHSL(hue, 1.0f, 0.5f, 1.0f));

			return juce::jmax(brightFloor, juce::jmin(lum, pure + (lum - pure) * 0.3f));
		}

		juce::Colour towardsHue(const Theme& t, const Role& role, juce::Colour c)
		{
			float lum = luminance(c);
			float hue = t.hue, saturation = 0.0f;

			if (isChromatic(c))
			{
				// 元の色相の違いを少しだけ残し、区分どうしを見分けられるようにする
				float diff = c.getHue() - t.hue;

				diff -= std::round(diff);
				hue = t.hue + diff * (role.distinct ? 0.3f : 0.1f);
				hue -= std::floor(hue);
				saturation = t.vivid ? 1.0f : juce::jlimit(0.45f, 0.8f, c.getSaturationHSL());

				// 明るいままだと白に近づいて色みが見えない。地は少し沈めて色を出す
				if (role.surface && lum >= brightFloor) lum = t.vivid ? vividLuminance(hue, lum) : juce::jmax(brightFloor, lum * 0.7f);
			}
			else
			{
				saturation = role.text ? 0.25f : t.vivid ? 0.9f : 0.45f;
			}

			return withLuminance(hue, saturation, lum);
		}

		// 色みのある明るい地を、その色相でいちばん鮮やかな明るさへ近づける
		juce::Colour vivid(const Role& role, juce::Colour c)
		{
			if (!isChromatic(c) || role.text) return c;

			const float hue = c.getHue();
			const float lum = luminance(c);

			return withLuminance(hue, 1.0f, role.surface && lum >= brightFloor ? vividLuminance(hue, lum) : lum);
		}

		// 明るいものはより明るく、暗いものはより暗く。暗い地の上の線は、暗くせず見えるようにする
		float spread(const Role& role, juce::Colour c, float amount)
		{
			const float lum = luminance(c);

			if (lum >= middle) return 1.0f - (1.0f - lum) * (1.0f - amount);
			if (isChromatic(c) && !role.surface && !role.text) return juce::jmax(0.4f, lum);

			return lum * (1.0f - amount);
		}

		juce::Colour highContrast(const Role& role, const juce::String& id, juce::Colour c)
		{
			const float lum = luminance(c);

			if (id == "Editor.defaultBg") return juce::Colours::black;

			if (role.line) return juce::Colours::white.withAlpha(juce::jmax(0.8f, c.getFloatAlpha()));

			if (role.text) return isChromatic(c) ? withLuminance(c.getHue(), 1.0f, juce::jmax(0.6f, lum)).withAlpha(1.0f)
				: (lum >= middle ? juce::Colours::white : juce::Colours::black).withAlpha(juce::jmax(0.85f, c.getFloatAlpha()));

			// 半透明の地は、下が透けて文字が読みにくくならないように濃くする
			const float alpha = role.surface && lum < middle && c.getFloatAlpha() < 1.0f ? juce::jmin(1.0f, c.getFloatAlpha() * 1.7f) : c.getFloatAlpha();

			if (!isChromatic(c)) return (lum >= middle ? withLuminance(0.0f, 0.0f, spread(role, c, 0.7f)) : juce::Colours::black).withAlpha(alpha);

			return withLuminance(c.getHue(), 1.0f, role.surface && lum < middle ? lum * 0.5f : juce::jmax(0.45f, lum)).withAlpha(alpha);
		}

		juce::Colour nearest(const std::vector<juce::Colour>& from, const std::function<float(juce::Colour)>& distance)
		{
			auto best = from.front();

			for (const auto& c : from) if (distance(c) < distance(best)) best = c;

			return best;
		}

		juce::Colour toSystem(const Theme& t, const Role& role, juce::Colour c)
		{
			const float lum = luminance(c);

			if (!isChromatic(c))
				return nearest(t.neutrals, [lum](juce::Colour n) { return std::abs(std::sqrt(luminance(n)) - std::sqrt(lum)); });

			const auto hueGap = [&c](juce::Colour a) {
				const float d = a.getHue() - c.getHue();

				return std::abs(d - std::round(d));
			};
			const auto accent = nearest(t.accents, hueGap);
			const float own = luminance(accent);

			// そのままで読めるなら、決められた色を変えずに使う
			if (role.surface && lum < middle) return own <= 0.12f ? accent : withLuminance(accent.getHue(), accent.getSaturationHSL(), juce::jmin(lum, 0.12f));

			const float floor = role.text ? 0.4f : role.surface ? brightFloor : 0.15f;

			return own >= floor ? accent : withLuminance(accent.getHue(), accent.getSaturationHSL(), floor);
		}

		juce::Colour toWebSafe(juce::Colour c)
		{
			const auto step = [](juce::uint8 v) { return (juce::uint8)(juce::roundToInt(v / 51.0f) * 51); };

			return { step(c.getRed()), step(c.getGreen()), step(c.getBlue()) };
		}

		std::vector<Theme> make()
		{
			const auto rgb = [](juce::uint32 v) { return juce::Colour(0xff000000u | v); };
			const auto list = [&rgb](std::initializer_list<juce::uint32> values) {
				std::vector<juce::Colour> out;

				for (auto v : values) out.push_back(rgb(v));

				return out;
			};

			// OS の差し色を、つまみ・選択・進み具合へ使う
			const auto accented = [&rgb](juce::uint32 back, juce::uint32 panel, juce::uint32 bar, juce::uint32 mark) {
				return std::map<juce::String, juce::Colour>{
					{ "Editor.defaultBg", rgb(back) },
					{ "ParamBrowser.PanelBg", rgb(panel) }, { "Edit.DialogBg", rgb(panel) },
					{ "GenWave.WindowBg", rgb(panel) }, { "Wave3D.WindowBg", rgb(panel) },
					{ "Slider.Bar", rgb(bar) }, { "Slider.Track", rgb(bar) },
					{ "Hover.TitleTint", rgb(mark) }, { "Category.MarkerOpen", rgb(mark) },
					{ "GenWave.WindowControlAccent", rgb(mark) }, { "GenWave.Progress", rgb(mark) }, { "Loading.Bar", rgb(mark) },
				};
			};

			// メニューとコンボボックスの一覧。どちらも同じ色にする
			const auto addMenu = [&rgb](std::map<juce::String, juce::Colour>& to, juce::uint32 bg, juce::uint32 selectedBg,
				juce::uint32 selectedText, juce::uint32 border, juce::uint32 disabled) {
				to["PopupMenu.Bg"] = to["ComboBox.PopupBg"] = rgb(bg);
				to["PopupMenu.SelectedBg"] = to["ComboBox.PopupSelectedBg"] = rgb(selectedBg);
				to["PopupMenu.SelectedText"] = to["ComboBox.PopupSelectedText"] = rgb(selectedText);
				to["PopupMenu.Border"] = to["ComboBox.PopupBorder"] = rgb(border);
				to["PopupMenu.Separator"] = rgb(border);
				to["PopupMenu.TextDisabled"] = rgb(disabled);
			};

			// 標準のボタンの、押しているあいだの地と、ボタン・コンボボックスの縁
			const auto addButton = [&rgb](std::map<juce::String, juce::Colour>& to, juce::uint32 down, juce::uint32 border) {
				to["TextButton.BgDown"] = rgb(down);
				to["TextButton.Border"] = to["ComboBox.Border"] = rgb(border);
			};

			std::vector<Theme> out;

			out.push_back({ .name = "vivid", .vivid = true });

			{
				// デスクトップの青緑。元の 008080 では白い文字の対比が足りないので、少し沈める
				auto fixed = accented(0x006868, 0x000080, 0x000080, 0x000080);

				// 帯は灰の溝に紺、枠の見出しは紺に白い文字
				fixed["Slider.Trough"] = rgb(0xc0c0c0);
				fixed["Group.TitleBg"] = rgb(0x000080);
				fixed["Group.TitleBgIdle"] = rgb(0x606060);
				fixed["Group.TitleBgFoldedHover"] = rgb(0x0000ff);
				fixed["Group.TitleText"] = rgb(0xffffff);
				fixed["ToggleButton.Track"] = rgb(0x808080);
				fixed["GenWave.Progress"] = rgb(0x00ffff);
				fixed["GenWave.CycleBgOn"] = rgb(0x00ffff);
				fixed["Loading.Bar"] = rgb(0x00ffff);
				fixed["TextButton.Bg"] = rgb(0xc0c0c0);

				// 選んでいる項目は紺に白い文字
				addMenu(fixed, 0xc0c0c0, 0x000080, 0xffffff, 0x808080, 0x606060);
				addButton(fixed, 0x909090, 0x808080);
				out.push_back({ .name = "win95_sys",
					.accents = list({ 0xff0000, 0xffff00, 0x00ff00, 0x00ffff, 0x0000ff, 0xff00ff }),
					.neutrals = list({ 0x000000, 0x808080, 0xc0c0c0, 0xffffff }), .fixed = std::move(fixed) });
			}

			auto win11 = accented(0x202020, 0x2c2c2c, 0x60cdff, 0x60cdff);
			auto mac = accented(0x1e1e1e, 0x282828, 0x0a84ff, 0x0a84ff);

			addMenu(win11, 0xf3f3f3, 0x60cdff, 0x000000, 0x9e9e9e, 0x767676);
			addButton(win11, 0xd0d0d0, 0xc8c8c8);
			addMenu(mac, 0xececec, 0x0064d8, 0xffffff, 0x8e8e93, 0x75757a);
			addButton(mac, 0xcacacf, 0xc7c7cc);

			out.push_back({ .name = "win11_sys",
				.accents = list({ 0xff99a4, 0xf7630c, 0xfce100, 0x6ccb5f, 0x00b7c3, 0x60cdff, 0x0078d4, 0xb4a0ff, 0xe3008c }),
				.neutrals = list({ 0x000000, 0x202020, 0x2c2c2c, 0x9e9e9e, 0xf3f3f3, 0xffffff }),
				.fixed = std::move(win11) });

			out.push_back({ .name = "mac_sys",
				.accents = list({ 0xff3b30, 0xff9500, 0xffcc00, 0x28cd41, 0x00c7be, 0x55bef0, 0x007aff, 0x5856d6, 0xaf52de, 0xff2d55 }),
				.neutrals = list({ 0x000000, 0x1e1e1e, 0x282828, 0x8e8e93, 0xececec, 0xffffff }),
				.fixed = std::move(mac) });

			out.push_back({ .name = "web", .webSafe = true });

			const std::pair<const char*, float> hues[] = {
				{ "red", 0.0f }, { "blue", 215.0f }, { "green", 130.0f }, { "yellow", 52.0f }, { "pink", 330.0f }, { "purple", 275.0f },
			};

			for (const auto& [name, degrees] : hues) out.push_back({ .name = name, .hue = degrees / 360.0f });
			for (const auto& [name, degrees] : hues) out.push_back({ .name = juce::String("vivid_") + name, .hue = degrees / 360.0f, .vivid = true });

			// 明るい面の上に載る線と字なので、背景に合わせて白くせず、暗くする
			std::map<juce::String, juce::Colour> clear, plain;

			addMenu(clear, 0xffffff, 0x0000a0, 0xffffff, 0x000000, 0x595959);
			addButton(clear, 0xb0b0b0, 0x000000);
			addMenu(plain, 0xffffff, 0x000000, 0xffffff, 0x000000, 0x595959);
			addButton(plain, 0xb0b0b0, 0x000000);

			out.push_back({ .name = "high_contrast", .contrast = true, .fixed = std::move(clear) });
			out.push_back({ .name = "monochrome", .grey = true });
			out.push_back({ .name = "mono", .grey = true, .contrast = true, .fixed = std::move(plain) });

			return out;
		}
	}

	float luminance(juce::Colour c)
	{
		const auto linear = [](float v) { return v <= 0.03928f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); };

		return 0.2126f * linear(c.getFloatRed()) + 0.7152f * linear(c.getFloatGreen()) + 0.0722f * linear(c.getFloatBlue());
	}

	const std::vector<Theme>& all()
	{
		static const std::vector<Theme> themes = make();

		return themes;
	}

	juce::Colour colourFor(const Theme& t, const juce::String& id, juce::Colour c)
	{
		if (id.startsWith("Palette.") || c.isTransparent()) return c;

		const auto role = roleOf(id);
		const auto alpha = c.getAlpha();

		if (const auto it = t.fixed.find(id); it != t.fixed.end()) return it->second;
		if (t.grey) return withLuminance(0.0f, 0.0f, t.contrast ? spread(role, c, 0.75f) : luminance(c)).withAlpha(alpha);
		if (t.contrast) return highContrast(role, id, c);
		if (t.webSafe) return toWebSafe(c).withAlpha(alpha);
		if (!t.accents.empty()) return toSystem(t, role, c).withAlpha(alpha);

		if (t.hue >= 0.0f) c = towardsHue(t, role, c);
		else if (t.vivid) c = vivid(role, c);

		return c.withAlpha(alpha);
	}
}
