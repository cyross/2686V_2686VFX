#pragma once

#include <JuceHeader.h>

#include <cmath>
#include <map>
#include <functional>
#include <utility>
#include <vector>

namespace GuiColor {
	// ============================================================================
	// パステル調 (4.5.0)
	// ============================================================================
	// 色相を変えずに、淡く・明るく・不透明にする。タブ・テキストボタン・区分名の地はどれも
	// これを通し、文字はオフブラックで載せる。もともと淡い色はほとんど変わらない。
	//
	// 青や紫は同じ淡さでも暗く見えるので、文字との明るさの比が 4.5 を超えるまで、さらに淡くする。
	inline juce::Colour pastel(juce::Colour c)
	{
		float hue = 0.0f, saturation = 0.0f, value = 0.0f;

		c.getHSB(hue, saturation, value);

		const auto linear = [](float v) { return v <= 0.03928f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); };
		const auto luminance = [&linear](juce::Colour x) {
			return 0.2126f * linear(x.getFloatRed()) + 0.7152f * linear(x.getFloatGreen()) + 0.0722f * linear(x.getFloatBlue());
		};

		// 文字の色との対比が 4.6 になる、いちばん暗い地。オフブラックを #010405 へ濃くする前の
		// #39423F で決めた明るさのまま。淡さを変えないため (今の文字ではさらに読みやすい)
		const float darkest = 4.6f * (luminance(juce::Colour::fromRGB(0x39, 0x42, 0x3F)) + 0.05f) - 0.05f;

		saturation = juce::jmin(saturation, 0.38f);
		value = 0.8f + 0.2f * value;

		auto out = juce::Colour::fromHSV(hue, saturation, value, 1.0f);

		while (luminance(out) < darkest && saturation > 0.0f)
		{
			saturation = juce::jmax(0.0f, saturation - 0.02f);
			out = juce::Colour::fromHSV(hue, saturation, value, 1.0f);
		}

		return out;
	}

	// ============================================================================
	// 差し替えられる色
	// ============================================================================
	// 色は SETTINGS から変えられるようにするため、定数ではなく Entry で持つ。
	//
	// juce::Colour への変換演算子があるので、参照する側はこれまでどおり
	// 名前を書くだけでよい。明るさや透明度を変えて使うときだけ get() を挟む。
	class Entry
	{
		// 既定値は色そのものではなく「作り方」で持つ。
		//
		// juce::Colour の引数付きコンストラクタが constexpr ではないため、
		// juce::Colours の中身はプログラムが始まってから順に作られる。
		// 既定値をここで値として書くと、まだ作られていない色や、まだ
		// 作られていない別の Entry を写してしまうことがある。写した先は
		// 黒なので、色を変えても黒いままという形で表に出る。
		//
		// 作るのを最初に使うときまで遅らせれば、この順番に左右されない。
		// 触るのは画面を描くときだけなので、遅らせた初期化が重なる心配は
		// 無い。
		using Maker = juce::Colour (*)();

		Maker m_make;

		mutable juce::Colour m_default;
		mutable juce::Colour m_current;
		mutable bool m_ready = false;

		void ensure() const
		{
			if (m_ready) return;

			// 先に立てておく。別の Entry を参照している場合に、
			// 万一の循環でここへ戻ってきても止まらなくなるのを防ぐ。
			m_ready = true;

			m_default = m_make();
			m_current = m_default;
		}
	public:
		Entry(const char* id, Maker make);

		operator juce::Colour() const { return get(); }

		// 明るさや透明度を変えて使いたいときは、いったん色として取り出す
		juce::Colour get() const { ensure(); return m_current; }

		juce::Colour defaultColour() const { ensure(); return m_default; }

		void set(juce::Colour colour) { ensure(); m_current = colour; }
		void reset() { ensure(); m_current = m_default; }
	};

	// 名前 → 実体。COLORS タブで一覧したり、設定を読み書きしたりするのに使う。
	//
	// 静的初期化の順番に左右されないよう、表は関数の中に置く。Entry は
	// 各翻訳単位で作られる前にこの関数を通るので、必ず出来上がっている。
	std::map<juce::String, Entry*>& registry();

	// 色が変わったことを画面へ知らせる。エディタが受けて全体を描き直す。
	juce::ChangeBroadcaster& changeBroadcaster();

	// 名前で引いて差し替える。無い名前は何もしない。
	void setColour(const juce::String& id, juce::Colour colour);
	void resetColour(const juce::String& id);

	// すべての色の既定値を、いまのうちに作っておく。既定値はほかの色を写して作るものがあり、
	// 元の色を変えたあとに作ると、変えた色が既定値になってしまう。setColour の前に必ず通る
	void ensureDefaults();
	void resetAllColours();

	// 色を部品へ焼き付けている場所のための道具。
	//
	// paint の中で色を読んでいる場所は、描き直すだけで新しい色になる。
	// けれど setColour で JUCE 側の色 ID へ写している場所は、写した
	// ときの値が残るので描き直しても変わらない。そういう場所は
	// これを持たせて、色が変わったら写し直す。
	//
	// 色 ID へ写すだけなら、これを持たせるより下の bind を使う。
	class Refresher : private juce::ChangeListener
	{
		std::function<void()> m_apply;
	public:
		explicit Refresher(std::function<void()> apply);
		~Refresher() override;
	private:
		void changeListenerCallback(juce::ChangeBroadcaster*) override
		{
			if (m_apply) m_apply();
		}
	};

	// 部品が抱えておく色。
	//
	// juce::Colour で抱えると、抱えたときの値のまま残り、色を変えても古い色で描き続ける。
	// こちらは「どの色か」を覚え、使うたびに今の色を返す。名前の無い色はそのまま持つ。
	class Ref
	{
		const Entry* m_entry = nullptr;
		juce::Colour m_colour;
		float m_darker = 0.0f;
	public:
		Ref() = default;
		Ref(const Entry& entry) : m_entry(&entry) {}
		Ref(juce::Colour colour) : m_colour(colour) {}

		juce::Colour get() const
		{
			const auto colour = m_entry != nullptr ? m_entry->get() : m_colour;

			return m_darker > 0.0f ? colour.darker(m_darker) : colour;
		}

		operator juce::Colour() const { return get(); }

		bool isTransparent() const { return get().isTransparent(); }

		// 今の色をもとに暗くする
		Ref darker(float amount) const { auto out = *this; out.m_darker = amount; return out; }

		bool operator==(const Ref&) const = default;
	};

	// 部品の色 ID へ色を写し、色が変わるたびに写し直す。component.setColour の代わりに使う。
	// 部品が消えれば忘れる
	void bind(juce::Component& component, int colourId, const Ref& colour);

	// 色に付いている名前を返す。名前の付いていない色は #RRGGBBAA で返す。
	// 名前として扱うのは Palette 以下のものだけで、部品ごとの割り当ては含めない。
	juce::String describe(juce::Colour colour);

	// 名前の付いた色の一覧 (表示名 → 色)。COLORS タブの選択肢に使う。
	std::vector<std::pair<juce::String, juce::Colour>> namedColours();

	// JUCE が持っている色名。こちらで付けた名前とは分けて扱う。
	const std::vector<std::pair<juce::String, juce::Colour>>& juceColours();

	// ============================================================================
	// 色の名前
	// ============================================================================
	// テーマは「80 年代・90 年代・チップチューンを意識したレトロモダン」。
	//
	// 各部品はここで名前を付けた色だけを参照し、juce::Colours の値を直接
	// 書かないこと。あとから SETTINGS タブで差し替えられるようにするため、
	// 色の実体はこのファイルの外へ散らさない。
	namespace Palette {
		// 真っ白・真っ黒は画面が硬くなるので、少し濁らせた白黒を使う。
		inline Entry OffWhite{ "Palette.OffWhite", []() -> juce::Colour { return juce::Colour::fromRGB(0xF5, 0xF5, 0xF5); } };
		inline Entry OffBlack{ "Palette.OffBlack", []() -> juce::Colour { return juce::Colour::fromRGB(0x01, 0x04, 0x05); } };

		// 初音ミクの髪留めやイヤホンを参照した差し色と、それに合わせる黒。
		// カテゴリの開閉スイッチで使う。
		inline Entry MikuPink{ "Palette.MikuPink", []() -> juce::Colour { return juce::Colour::fromRGB(0xFF, 0x33, 0x99); } };
		inline Entry MikuBlack{ "Palette.MikuBlack", []() -> juce::Colour { return juce::Colours::black; } };

		// 面と背景の境目を締める線と、部品の右下へ落とす影。
		inline Entry BorderGray{ "Palette.BorderGray", []() -> juce::Colour { return juce::Colours::grey.withAlpha(0.3f); } };
		inline Entry ShadowGray{ "Palette.ShadowGray", []() -> juce::Colour { return juce::Colours::grey.withAlpha(0.5f); } };

		// 青を 8 割ぶん白へ寄せた淡い青。スライダーのバーと、
		// ダイアログの OK ボタンで同じ色を共有する。
		inline Entry SliderBarBlue{ "Palette.SliderBarBlue", []() -> juce::Colour { return juce::Colours::blue.interpolatedWith(juce::Colours::white, 0.8f); } };
		inline Entry DialogOkBackBlue{ "Palette.DialogOkBackBlue", []() -> juce::Colour { return SliderBarBlue; } };

		// ------------------------------------------------------------------
		// 実機由来の色
		// ------------------------------------------------------------------
		// 当時の機種の筐体やラベルから採った色。UI の既定では使わないが、
		// 色をカスタマイズするときの選択肢として名前を与えておく。
		// 行末のコメントは画面に出す表示名。
		namespace Retro {
			inline Entry P66mk2Body{ "Palette.Retro.P66mk2Body", []() -> juce::Colour { return juce::Colour::fromRGB(0xB0, 0xB9, 0xBE); } }; // P66mk2 Body    PC-6601mk2 の筐体色
			inline Entry P66mk2Label{ "Palette.Retro.P66mk2Label", []() -> juce::Colour { return juce::Colour::fromRGB(0x61, 0x68, 0x70); } }; // P66mk2 Label   PC-6601mk2 のラベル背景色
			inline Entry P66mk2Key{ "Palette.Retro.P66mk2Key", []() -> juce::Colour { return juce::Colour::fromRGB(0xB6, 0xB1, 0x94); } }; // P66mk2 Key     PC-6601mk2 のキー色
			inline Entry P66mk2FncKey{ "Palette.Retro.P66mk2FncKey", []() -> juce::Colour { return juce::Colour::fromRGB(0x5D, 0x58, 0x52); } }; // P66mk2 FncKey  PC-6601mk2 のファンクションキー色
			inline Entry Pc88Ma2Hd{ "Palette.Retro.Pc88Ma2Hd", []() -> juce::Colour { return juce::Colour::fromRGB(0xF7, 0xA1, 0x0C); } }; // 88MA2 2HD    88MA2 の「2HD」ラベル背景色
			inline Entry Pc98FBody2{ "Palette.Retro.Pc98FBody2", []() -> juce::Colour { return juce::Colour::fromRGB(0x47, 0x42, 0x3E); } }; // 98F Body2    98F の筐体に入っていた灰色
			inline Entry Pc98RxBody{ "Palette.Retro.Pc98RxBody", []() -> juce::Colour { return juce::Colour::fromRGB(0xB1, 0xB2, 0xAB); } }; // 98RX Body    98RX21 の筐体色
			inline Entry Pc98RxLogo{ "Palette.Retro.Pc98RxLogo", []() -> juce::Colour { return juce::Colour::fromRGB(0x36, 0x35, 0x39); } }; // 98RX Logo    98RX21 のロゴ色
			inline Entry MdGold{ "Palette.Retro.MdGold", []() -> juce::Colour { return juce::Colour::fromRGB(0xD0, 0xA6, 0x70); } }; // MD Gold        MD の「16-BIT」の文字色
			inline Entry MdBody2{ "Palette.Retro.MdBody2", []() -> juce::Colour { return juce::Colour::fromRGB(0x9E, 0x2B, 0x58); } }; // MD Body2       MD の差し色のマゼンタ
			inline Entry MdSwitch{ "Palette.Retro.MdSwitch", []() -> juce::Colour { return juce::Colour::fromRGB(0x00, 0x68, 0xAB); } }; // MD Switch      MD のスイッチの青
			inline Entry PceLogo{ "Palette.Retro.PceLogo", []() -> juce::Colour { return juce::Colour::fromRGB(0xFF, 0x5C, 0x42); } }; // PCE Logo       PCE のロゴのオレンジ
			inline Entry PceBody2{ "Palette.Retro.PceBody2", []() -> juce::Colour { return juce::Colour::fromRGB(0x65, 0x64, 0x64); } }; // PCE Body2      PCE のコントローラーの灰色
			inline Entry PceBody{ "Palette.Retro.PceBody", []() -> juce::Colour { return juce::Colour::fromRGB(0xE8, 0xE7, 0xE4); } }; // PCE Body       初代 PCE の筐体の白
			inline Entry FcLabel{ "Palette.Retro.FcLabel", []() -> juce::Colour { return juce::Colour::fromRGB(0xCF, 0x29, 0x37); } }; // FC Label       初代 FC のレバーやカバーの赤
			inline Entry FcGold{ "Palette.Retro.FcGold", []() -> juce::Colour { return juce::Colour::fromRGB(0xD1, 0xB6, 0x8C); } }; // FC Gold        初代 FC のロゴの金
			inline Entry GbScrOn{ "Palette.Retro.GbScrOn", []() -> juce::Colour { return juce::Colour::fromRGB(0x33, 0x52, 0x3A); } }; // GB SCR ON      初代 GB の液晶 (点灯)
			inline Entry GbScrOff{ "Palette.Retro.GbScrOff", []() -> juce::Colour { return juce::Colour::fromRGB(0x89, 0x97, 0x28); } }; // GB SCR OFF     初代 GB の液晶 (消灯)
			inline Entry TownsBody{ "Palette.Retro.TownsBody", []() -> juce::Colour { return juce::Colour::fromRGB(0x45, 0x4E, 0x5C); } }; // TOWNS Body     初代 TOWNS の筐体色
			inline Entry TownsLogo{ "Palette.Retro.TownsLogo", []() -> juce::Colour { return juce::Colour::fromRGB(0x34, 0x81, 0x78); } }; // TOWNS Logo     初代 TOWNS のロゴ
		};

		// ------------------------------------------------------------------
		// キャラクター由来の色
		// ------------------------------------------------------------------
		// 作者の個人的なイメージで付けた色。公式の設定とは関係が無いので、
		// 画面に出すときは必ずその旨のただし書きを添えること。
		namespace Chara {
			inline Entry MikuTurquoise{ "Palette.Chara.MikuTurquoise", []() -> juce::Colour { return juce::Colour::fromRGB(0x90, 0xCB, 0xCB); } }; // Miku Turquoise 初音ミクの髪色
			inline Entry RinOrange{ "Palette.Chara.RinOrange", []() -> juce::Colour { return juce::Colour::fromRGB(0xEB, 0xA2, 0x39); } }; // Rin Orange     鏡音リンのイメージカラー
			inline Entry LenYellow{ "Palette.Chara.LenYellow", []() -> juce::Colour { return juce::Colour::fromRGB(0xF6, 0xD9, 0x57); } }; // Len Yellow     鏡音レンのイメージカラー
			inline Entry LukaPink{ "Palette.Chara.LukaPink", []() -> juce::Colour { return juce::Colour::fromRGB(0xC3, 0xA1, 0x9E); } }; // Luka Pink      巡音ルカの髪色
			inline Entry LukaBrown{ "Palette.Chara.LukaBrown", []() -> juce::Colour { return juce::Colour::fromRGB(0x58, 0x38, 0x30); } }; // Luka Brown     巡音ルカの腕章の色
			inline Entry LukaGold{ "Palette.Chara.LukaGold", []() -> juce::Colour { return juce::Colour::fromRGB(0xC1, 0xAC, 0x60); } }; // Luka Gold      巡音ルカのブーツの色
			inline Entry MeikoRed{ "Palette.Chara.MeikoRed", []() -> juce::Colour { return juce::Colour::fromRGB(0xBA, 0x2B, 0x3C); } }; // MEIKO Red      MEIKO のイメージカラー
			inline Entry KaitoBlue{ "Palette.Chara.KaitoBlue", []() -> juce::Colour { return juce::Colour::fromRGB(0x38, 0x3F, 0x8B); } }; // KAITO Blue     KAITO のイメージカラー
			inline Entry ZundaGreen{ "Palette.Chara.ZundaGreen", []() -> juce::Colour { return juce::Colour::fromRGB(0xB4, 0xF7, 0x42); } }; // Zunda Green    ずんだもんのイメージカラー
		};
	};

	inline Entry defaultFgColor{ "defaultFgColor", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.8f); } };
	inline Entry defaultBgColor{ "defaultBgColor", []() -> juce::Colour { return juce::Colours::transparentBlack; } };
	namespace Editor {
		inline Entry defaultBg{ "Editor.defaultBg", []() -> juce::Colour { return juce::Colour::fromFloatRGBA(0.15f, 0.15f, 0.15f, 1.0f); } };
		inline Entry wallpaperBg{ "Editor.wallpaperBg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.2f); } };
		inline Entry blurWallpaperBg{ "Editor.blurWallpaperBg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.5f); } };
	};
	namespace Group {
		inline Entry Text{ "Group.Text", []() -> juce::Colour { return defaultFgColor; } };
		inline Entry Bg{ "Group.Bg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.4f); } };
		inline Entry Border{ "Group.Border", []() -> juce::Colour { return defaultFgColor; } };

		// 見出しはカテゴリ見出しと同じく「明るい帯に黒文字」で出す。
		// ただしカテゴリの 3 色とは役割が違うので、色味を持たない明るい灰にして
		// 「区分ではなく入れ物」であることが分かるようにする。
		inline Entry TitleBg{ "Group.TitleBg", []() -> juce::Colour { return juce::Colours::lightgrey.brighter(0.3f); } };
		inline Entry TitleText{ "Group.TitleText", []() -> juce::Colour { return juce::Colours::black; } };

		// 見出しを「いまは休んでいる」と見せるときの帯。2686VFX のキーアサインで、
		// 割り当てた鍵盤が押されていない区分に使う。押されると TitleBg へ戻る。
		inline Entry TitleBgIdle{ "Group.TitleBgIdle", []() -> juce::Colour { return juce::Colours::grey; } };

		// 畳んだ枠の見出しにマウスが乗ったときの帯 (4.3.0)。明るい黄色にして、
		// 押せば開くことが灰の帯の中で目に付くようにする
		inline Entry TitleBgFoldedHover{ "Group.TitleBgFoldedHover", []() -> juce::Colour { return juce::Colour::fromRGB(0xFF, 0xF1, 0x76); } };
	};

	// ==========================================================
	// 枠をすべて開く「<>」・すべて閉じる「><」のボタン (4.3.0)
	// ==========================================================
	// 開くほうが緑、閉じるほうが青。並んでいても取り違えないようにする
	namespace GroupFoldBtn {
		inline Entry OpenBg{ "GroupFoldBtn.OpenBg", []() -> juce::Colour { return pastel(juce::Colour(0xff006400)); } };   // darkgreen
		inline Entry CloseBg{ "GroupFoldBtn.CloseBg", []() -> juce::Colour { return pastel(juce::Colour(0xff00008b)); } }; // darkblue
		inline Entry Text{ "GroupFoldBtn.Text", []() -> juce::Colour { return Palette::OffBlack; } };
	};

	// ==========================================================
	// 区分の中のまとまりを出し入れするボタン (4.5.0)
	// ==========================================================
	// 隠しているあいだの「SHOW xxx」は明るく白っぽいライトブルーに黒い文字で目に付くように、
	// 出しているあいだの「HIDE xxx」は少し紫に寄せた淡い青にする
	namespace ShowHide {
		inline Entry ShowBg{ "ShowHide.ShowBg", []() -> juce::Colour { return juce::Colour::fromRGB(0xD8, 0xEC, 0xFF); } };
		inline Entry ShowText{ "ShowHide.ShowText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry HideBg{ "ShowHide.HideBg", []() -> juce::Colour { return pastel(juce::Colour::fromRGB(0x0E, 0x16, 0x4A)); } };
		inline Entry HideText{ "ShowHide.HideText", []() -> juce::Colour { return Palette::OffBlack; } };
	};

	// ==========================================================
	// 押せる見出しにマウスが乗ったとき (4.3.0)
	// ==========================================================
	// 区分の見出しと、畳める枠の見出しの帯を、この色へ少し寄せて描く。
	// 見出しの地はどれも明るいので、明るくするより差し色を混ぜるほうが見て分かる
	namespace Hover {
		inline Entry TitleTint{ "Hover.TitleTint", []() -> juce::Colour { return Palette::MikuPink; } };

		// 地の色へ TitleTint を混ぜる割合
		inline constexpr float titleTintAmount = 0.35f;

		// 部品 (テキストボタン・コンボボックス・トグルボタン・スライダー・
		// テキストエディタ) にマウスが乗ったときの地と枠。決まった色へは変えず、
		// 元の色から作る。暗い色は明るく、明るい色は少し暗くし、
		// 透けている色は少し濃くする。枠は地より強く変える。
		inline juce::Colour shifted(juce::Colour c, float brighten, float darken, float alphaGain)
		{
			auto out = c.getPerceivedBrightness() > 0.75f ? c.darker(darken) : c.brighter(brighten);

			if (c.getFloatAlpha() < 1.0f) out = out.withAlpha(juce::jmin(1.0f, c.getFloatAlpha() + alphaGain));

			return out;
		}

		inline juce::Colour face(juce::Colour c) { return shifted(c, 0.4f, 0.2f, 0.2f); }
		inline juce::Colour border(juce::Colour c) { return shifted(c, 0.8f, 0.4f, 0.4f); }
	};

	// ==========================================================
	// TARGET の枠
	// ==========================================================
	// 上に並ぶ小さな絵を 1 枚ずつ囲う線。TARGET が指しているものだけ
	// 濃くして、今どれを触っているのかが分かるようにする。
	namespace TargetFrame {
		inline Entry Border{ "TargetFrame.Border", []() -> juce::Colour { return juce::Colours::grey.withAlpha(0.4f); } };
		inline Entry Active{ "TargetFrame.Active", []() -> juce::Colour { return juce::Colours::orange; } };
	};

	// ==========================================================
	// TARGET の帯の板
	// ==========================================================
	// 操作面の一番上の帯 (TARGET・名前・映すものの切り替え) の背後へ敷く板。
	// 壁紙が明るいと文字が読めなくなるので、カテゴリの板より一段濃くする。
	namespace TargetRow {
		inline Entry Bg{ "TargetRow.Bg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.65f); } };
		inline Entry Border{ "TargetRow.Border", []() -> juce::Colour { return juce::Colours::grey.withAlpha(0.4f); } };
	};

	namespace Separator {
		// 白のベタ線は主張が強すぎるので、カテゴリの板と同じくらいまで落とす
		inline Entry Line{ "Separator.Line", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.45f); } };
	};

	namespace LevelMeter {
		// レベルメーター (4.4.0)。壁紙と UI のあいだに描くので、上の文字が読めるよう透かす。
		// 描き方ごとに分けてあり、COLORS タブでそれぞれ変えられる。L / R の柱は Lr の下で別に変えられる

		// LED。低いところは緑、上へ行くと黄色、てっぺんは赤 (昔のグラフィックイコライザーの並び)
		namespace Led {
			inline Entry Low{ "LevelMeter.Led.Low", []() -> juce::Colour { return juce::Colours::lime.withAlpha(0.45f); } };
			inline Entry Mid{ "LevelMeter.Led.Mid", []() -> juce::Colour { return juce::Colours::yellow.withAlpha(0.5f); } };
			inline Entry High{ "LevelMeter.Led.High", []() -> juce::Colour { return juce::Colours::red.withAlpha(0.55f); } };
			inline Entry Off{ "LevelMeter.Led.Off", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.06f); } };
			inline Entry Peak{ "LevelMeter.Led.Peak", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.7f); } };
		};

		// バー。下から上へ色を移す
		namespace Bar {
			inline Entry Low{ "LevelMeter.Bar.Low", []() -> juce::Colour { return juce::Colours::lime.withAlpha(0.45f); } };
			inline Entry Mid{ "LevelMeter.Bar.Mid", []() -> juce::Colour { return juce::Colours::yellow.withAlpha(0.5f); } };
			inline Entry High{ "LevelMeter.Bar.High", []() -> juce::Colour { return juce::Colours::red.withAlpha(0.55f); } };
			inline Entry Peak{ "LevelMeter.Bar.Peak", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.7f); } };
		};

		// 線。線と、その下の塗り
		namespace Line {
			inline Entry Stroke{ "LevelMeter.Line.Stroke", []() -> juce::Colour { return juce::Colours::turquoise.withAlpha(0.7f); } };
			inline Entry Fill{ "LevelMeter.Line.Fill", []() -> juce::Colour { return juce::Colours::turquoise.withAlpha(0.15f); } };
			inline Entry Peak{ "LevelMeter.Line.Peak", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.7f); } };
		};

		// 80s-90s 01。青い丸い LED を縦に並べ、灯ったものはにじませる
		namespace Retro01 {
			inline Entry Dot{ "LevelMeter.Retro01.Dot", []() -> juce::Colour { return juce::Colour::fromRGB(0x5A, 0x6B, 0xFF).withAlpha(0.8f); } };
			inline Entry Glow{ "LevelMeter.Retro01.Glow", []() -> juce::Colour { return juce::Colour::fromRGB(0x30, 0x30, 0xFF).withAlpha(0.25f); } };
			inline Entry Off{ "LevelMeter.Retro01.Off", []() -> juce::Colour { return juce::Colour::fromRGB(0x30, 0x40, 0xA0).withAlpha(0.18f); } };
			inline Entry Peak{ "LevelMeter.Retro01.Peak", []() -> juce::Colour { return juce::Colour::fromRGB(0xB0, 0xC0, 0xFF).withAlpha(0.9f); } };
		};

		// 80s-90s 02。カーオーディオの液晶のような、奥へすぼまる縞の柱。根元は桃色、上は水色
		namespace Retro02 {
			inline Entry Top{ "LevelMeter.Retro02.Top", []() -> juce::Colour { return juce::Colour::fromRGB(0x9F, 0xE8, 0xFF).withAlpha(0.6f); } };
			inline Entry Bottom{ "LevelMeter.Retro02.Bottom", []() -> juce::Colour { return juce::Colour::fromRGB(0xFF, 0x66, 0xCC).withAlpha(0.55f); } };
			inline Entry Grid{ "LevelMeter.Retro02.Grid", []() -> juce::Colour { return juce::Colour::fromRGB(0x9F, 0xE8, 0xFF).withAlpha(0.12f); } };
			inline Entry Peak{ "LevelMeter.Retro02.Peak", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.8f); } };
		};

		// 80s-90s 03。蛍光表示管 (VFD) の横長の段。柱のあいだに点線の目盛り
		namespace Retro03 {
			inline Entry Segment{ "LevelMeter.Retro03.Segment", []() -> juce::Colour { return juce::Colour::fromRGB(0xB8, 0xFF, 0xEE).withAlpha(0.65f); } };
			inline Entry Glow{ "LevelMeter.Retro03.Glow", []() -> juce::Colour { return juce::Colour::fromRGB(0x60, 0xFF, 0xD0).withAlpha(0.15f); } };
			inline Entry Scale{ "LevelMeter.Retro03.Scale", []() -> juce::Colour { return juce::Colour::fromRGB(0xB8, 0xFF, 0xEE).withAlpha(0.35f); } };
			inline Entry Peak{ "LevelMeter.Retro03.Peak", []() -> juce::Colour { return juce::Colour::fromRGB(0xE0, 0xFF, 0xF8).withAlpha(0.85f); } };
		};

		// 80s-90s 04。細かな白い点を敷きつめた柱。両端に目盛りの点と、赤い印
		namespace Retro04 {
			inline Entry Dot{ "LevelMeter.Retro04.Dot", []() -> juce::Colour { return juce::Colour::fromRGB(0xF0, 0xF0, 0xF0).withAlpha(0.65f); } };
			inline Entry Off{ "LevelMeter.Retro04.Off", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.05f); } };
			inline Entry Scale{ "LevelMeter.Retro04.Scale", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.55f); } };
			inline Entry Mark{ "LevelMeter.Retro04.Mark", []() -> juce::Colour { return juce::Colours::red.withAlpha(0.8f); } };
			inline Entry Peak{ "LevelMeter.Retro04.Peak", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.9f); } };
		};

		// L / R の柱 (4.4.0)。スペクトラムとは別に変えられる。既定は同じ描き方のスペクトラムの色
		namespace Lr {
			namespace Led {
				inline Entry Low{ "LevelMeter.Lr.Led.Low", []() -> juce::Colour { return ::GuiColor::LevelMeter::Led::Low; } };
				inline Entry Mid{ "LevelMeter.Lr.Led.Mid", []() -> juce::Colour { return ::GuiColor::LevelMeter::Led::Mid; } };
				inline Entry High{ "LevelMeter.Lr.Led.High", []() -> juce::Colour { return ::GuiColor::LevelMeter::Led::High; } };
				inline Entry Off{ "LevelMeter.Lr.Led.Off", []() -> juce::Colour { return ::GuiColor::LevelMeter::Led::Off; } };
				inline Entry Peak{ "LevelMeter.Lr.Led.Peak", []() -> juce::Colour { return ::GuiColor::LevelMeter::Led::Peak; } };
			};

			namespace Bar {
				inline Entry Low{ "LevelMeter.Lr.Bar.Low", []() -> juce::Colour { return ::GuiColor::LevelMeter::Bar::Low; } };
				inline Entry Mid{ "LevelMeter.Lr.Bar.Mid", []() -> juce::Colour { return ::GuiColor::LevelMeter::Bar::Mid; } };
				inline Entry High{ "LevelMeter.Lr.Bar.High", []() -> juce::Colour { return ::GuiColor::LevelMeter::Bar::High; } };
				inline Entry Peak{ "LevelMeter.Lr.Bar.Peak", []() -> juce::Colour { return ::GuiColor::LevelMeter::Bar::Peak; } };
			};

			namespace Line {
				inline Entry Stroke{ "LevelMeter.Lr.Line.Stroke", []() -> juce::Colour { return ::GuiColor::LevelMeter::Line::Stroke; } };
				inline Entry Fill{ "LevelMeter.Lr.Line.Fill", []() -> juce::Colour { return ::GuiColor::LevelMeter::Line::Fill; } };
				inline Entry Peak{ "LevelMeter.Lr.Line.Peak", []() -> juce::Colour { return ::GuiColor::LevelMeter::Line::Peak; } };
			};

			namespace Retro01 {
				inline Entry Dot{ "LevelMeter.Lr.Retro01.Dot", []() -> juce::Colour { return ::GuiColor::LevelMeter::Retro01::Dot; } };
				inline Entry Glow{ "LevelMeter.Lr.Retro01.Glow", []() -> juce::Colour { return ::GuiColor::LevelMeter::Retro01::Glow; } };
				inline Entry Off{ "LevelMeter.Lr.Retro01.Off", []() -> juce::Colour { return ::GuiColor::LevelMeter::Retro01::Off; } };
				inline Entry Peak{ "LevelMeter.Lr.Retro01.Peak", []() -> juce::Colour { return ::GuiColor::LevelMeter::Retro01::Peak; } };
			};

			namespace Retro02 {
				inline Entry Top{ "LevelMeter.Lr.Retro02.Top", []() -> juce::Colour { return ::GuiColor::LevelMeter::Retro02::Top; } };
				inline Entry Bottom{ "LevelMeter.Lr.Retro02.Bottom", []() -> juce::Colour { return ::GuiColor::LevelMeter::Retro02::Bottom; } };
				inline Entry Peak{ "LevelMeter.Lr.Retro02.Peak", []() -> juce::Colour { return ::GuiColor::LevelMeter::Retro02::Peak; } };
			};

			namespace Retro03 {
				inline Entry Segment{ "LevelMeter.Lr.Retro03.Segment", []() -> juce::Colour { return ::GuiColor::LevelMeter::Retro03::Segment; } };
				inline Entry Glow{ "LevelMeter.Lr.Retro03.Glow", []() -> juce::Colour { return ::GuiColor::LevelMeter::Retro03::Glow; } };
				inline Entry Peak{ "LevelMeter.Lr.Retro03.Peak", []() -> juce::Colour { return ::GuiColor::LevelMeter::Retro03::Peak; } };
			};

			namespace Retro04 {
				inline Entry Dot{ "LevelMeter.Lr.Retro04.Dot", []() -> juce::Colour { return ::GuiColor::LevelMeter::Retro04::Dot; } };
				inline Entry Off{ "LevelMeter.Lr.Retro04.Off", []() -> juce::Colour { return ::GuiColor::LevelMeter::Retro04::Off; } };
				inline Entry Peak{ "LevelMeter.Lr.Retro04.Peak", []() -> juce::Colour { return ::GuiColor::LevelMeter::Retro04::Peak; } };
			};
		};
	};

	namespace EnvelopeGraph {
		// 線の色は波形プレビューと同じ体系。何のエンベロープかで分ける。
		inline Entry AmpLine{ "EnvelopeGraph.AmpLine", []() -> juce::Colour { return juce::Colours::turquoise.interpolatedWith(juce::Colours::white, 0.6f); } };
		inline Entry PitchLine{ "EnvelopeGraph.PitchLine", []() -> juce::Colour { return juce::Colours::blue.interpolatedWith(juce::Colours::white, 0.6f); } };

		// リリースだけは別物として読めるよう、テーマの差し色を当てる。
		inline Entry ReleaseLine{ "EnvelopeGraph.ReleaseLine", []() -> juce::Colour { return Palette::MikuPink; } };

		// 区間の切れ目に引く縦線。目盛りとして読めればよいので、
		// 本体より一段引いた白にして色数を増やさない。
		inline Entry PhaseLine{ "EnvelopeGraph.PhaseLine", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.35f); } };

		// PARAM ENV[256] の線 (4.3.0)。区分の見出しと同じダークブルーを、暗い下地で読めるよう白へ寄せる
		inline Entry ParamLine{ "EnvelopeGraph.ParamLine", []() -> juce::Colour { return juce::Colour(0xff00008b).interpolatedWith(juce::Colours::white, 0.55f); } };

		// 鍵を押しているあいだ保つ区間 (サスティン。4.3.0)。幅は時間ではなく決まった長さで描くので、
		// 時間で進む区間と見分けられるよう別の色にする
		inline Entry SustainLine{ "EnvelopeGraph.SustainLine", []() -> juce::Colour { return juce::Colours::lime.interpolatedWith(juce::Colours::white, 0.45f); } };

		// 鳴っている位置の縦線 (4.3.0)。線の色と紛れないよう、明るい黄色にする
		// 保っているあいだ (サスティン) の塗り (4.3.0)。縦線と同じ黄色を、線が透けて見える濃さで
		inline Entry LiveFill{ "EnvelopeGraph.LiveFill", []() -> juce::Colour { return juce::Colours::yellow.withAlpha(0.5f); } };

		inline Entry LiveLine{ "EnvelopeGraph.LiveLine", []() -> juce::Colour { return juce::Colours::yellow.withAlpha(0.85f); } };

		// START NOW のときの、STL の中抜きの丸の中 (4.3.0)。絵の下地と同じ黒
		inline Entry MarkerFill{ "EnvelopeGraph.MarkerFill", []() -> juce::Colour { return juce::Colours::black; } };

		// T SYNC の刻みを描くのに使ったテンポの文字 (4.3.0)。見出しより一段引いた白
		inline Entry TempoText{ "EnvelopeGraph.TempoText", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.6f); } };
	};

	namespace WavePreview {
		// 何を映しているかが色で分かるようにする。どれも白へ 6 割寄せた
		// 淡い色にして、暗い下地の上で刺さらないようにしてある。
		inline Entry Lfo{ "WavePreview.Lfo", []() -> juce::Colour { return juce::Colours::green.interpolatedWith(juce::Colours::white, 0.6f); } };
		inline Entry AmpEnv{ "WavePreview.AmpEnv", []() -> juce::Colour { return juce::Colours::turquoise.interpolatedWith(juce::Colours::white, 0.6f); } };
		inline Entry PitchEnv{ "WavePreview.PitchEnv", []() -> juce::Colour { return juce::Colours::blue.interpolatedWith(juce::Colours::white, 0.6f); } };
		inline Entry WaveMemory{ "WavePreview.WaveMemory", []() -> juce::Colour { return juce::Colours::yellow.interpolatedWith(juce::Colours::white, 0.6f); } };
		inline Entry AudioFile{ "WavePreview.AudioFile", []() -> juce::Colour { return juce::Colours::red.interpolatedWith(juce::Colours::white, 0.6f); } };

		// 波形を並べて出すときの目印。
		// 「いま鳴っているスロット」と「読み込み・消去の対象」は別物なので分ける。
		inline Entry ActiveSlot{ "WavePreview.ActiveSlot", []() -> juce::Colour { return juce::Colours::aqua; } };
		inline Entry ActiveSlotBg{ "WavePreview.ActiveSlotBg", []() -> juce::Colour { return juce::Colours::aqua.withAlpha(0.16f); } };
	};
	namespace Loading {
		// 待っている間、画面全体を覆う地。塗り潰すと今どこを見ていたか
		// 分からなくなるので、下がうっすら透けるくらいに留める。
		inline Entry Backdrop{ "Loading.Backdrop", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.6f); } };

		// 伸び縮みする 5 本の棒。暗い地の上で読めるよう、テーマの差し色を当てる。
		inline Entry Bar{ "Loading.Bar", []() -> juce::Colour { return Palette::MikuPink; } };

		// 進み具合を添える文字
		inline Entry Text{ "Loading.Text", []() -> juce::Colour { return Palette::OffWhite; } };

		// 中止ボタン。押すと途中で止まるだけで、壊すものではないので
		// 赤にはしない。
		inline Entry CancelBg{ "Loading.CancelBg", []() -> juce::Colour { return pastel(juce::Colours::grey.darker(0.3f)); } };
		inline Entry CancelText{ "Loading.CancelText", []() -> juce::Colour { return Palette::OffBlack; } };
	};

	namespace ParamBrowser {
		// 下の画面を覆う地。ローディングと同じ考え方で半透明の黒。
		inline Entry Backdrop{ "ParamBrowser.Backdrop", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.6f); } };

		inline Entry PanelBg{ "ParamBrowser.PanelBg", []() -> juce::Colour { return Editor::defaultBg; } };
		inline Entry Border{ "ParamBrowser.Border", []() -> juce::Colour { return Palette::BorderGray; } };
		inline Entry Text{ "ParamBrowser.Text", []() -> juce::Colour { return defaultFgColor; } };
		inline Entry HintText{ "ParamBrowser.HintText", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.45f); } };

		// 読めない区分の行。一覧には出すが選べないので、薄く描く。
		inline Entry DisabledText{ "ParamBrowser.DisabledText", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.25f); } };

		// フォルダの行。ファイルと見分けが付くよう、色を変える。
		// 名前は太字で描くので、地の暗さに負けないよう金を明るめにしてある。
		inline Entry FolderText{ "ParamBrowser.FolderText", []() -> juce::Colour { return Palette::Retro::FcGold.get().brighter(0.3f); } };

		// 今いるフォルダの行。一覧と見分けが付くよう、暗い青の地に載せる。
		inline Entry PathBg{ "ParamBrowser.PathBg", []() -> juce::Colour { return juce::Colour::fromRGB(0x14, 0x24, 0x5C); } };
		inline Entry PathText{ "ParamBrowser.PathText", []() -> juce::Colour { return Palette::OffWhite; } };

		// 検索の区画を囲む枠と、「検索」「名前」の見出し
		inline Entry SearchFrame{ "ParamBrowser.SearchFrame", []() -> juce::Colour { return Palette::OffWhite; } };
		inline Entry LabelText{ "ParamBrowser.LabelText", []() -> juce::Colour { return Palette::OffWhite; } };

		// 書き出すときの名前の行。検索の欄と取り違えないよう、暗い灰の札へ載せる。
		inline Entry SaveRowBg{ "ParamBrowser.SaveRowBg", []() -> juce::Colour { return juce::Colour::fromFloatRGBA(0.3f, 0.3f, 0.3f, 1.0f); } };

		// 初期フォルダへ戻るボタン。地は淡い緑、文字はオフブラック。
		inline Entry HomeBg{ "ParamBrowser.HomeBg", []() -> juce::Colour { return pastel(juce::Colours::darkgreen); } };
		inline Entry HomeText{ "ParamBrowser.HomeText", []() -> juce::Colour { return Palette::OffBlack; } };

		// 見出しの行。押すと並べ替えが変わるので、行とは地色を分ける。
		inline Entry HeaderBg{ "ParamBrowser.HeaderBg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.45f); } };
		inline Entry HeaderText{ "ParamBrowser.HeaderText", []() -> juce::Colour { return Palette::OffWhite; } };

		// 一行おきの地色と、選ばれている行
		inline Entry StripeBg{ "ParamBrowser.StripeBg", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.04f); } };
		inline Entry SelectedBg{ "ParamBrowser.SelectedBg", []() -> juce::Colour { return Palette::MikuPink.get().withAlpha(0.25f); } };

		// 打ち込む欄
		inline Entry FieldBg{ "ParamBrowser.FieldBg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.5f); } };
	};

	namespace GenWave {
		// 生成した波形の枠。リアルタイムのオシロと縦に並ぶので、
		// 線の色を変えて見分けが付くようにする。
		inline Entry Bg{ "GenWave.Bg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.5f); } };
		inline Entry Border{ "GenWave.Border", []() -> juce::Colour { return Palette::BorderGray; } };
		inline Entry Axis{ "GenWave.Axis", []() -> juce::Colour { return juce::Colours::yellow.withAlpha(0.35f); } };
		// 生成した音は L / M / R の 3 段で出す。チャンネルによっては
		// 左右が違う音になるため。色はリアルタイムのオシロと揃えてある。
		inline Entry LineL{ "GenWave.LineL", []() -> juce::Colour { return juce::Colours::blue.brighter(0.4f); } };
		inline Entry LineM{ "GenWave.LineM", []() -> juce::Colour { return juce::Colours::green.brighter(0.5f); } };
		inline Entry LineR{ "GenWave.LineR", []() -> juce::Colour { return juce::Colours::red.brighter(0.2f); } };
		// 「描画」の「2D (周波数)」の線 (4.5.0)。白に寄せた黄色
		inline Entry LineFrequency{ "GenWave.LineFrequency", []() -> juce::Colour { return juce::Colour(0xfffff3a6); } };

		// 10 秒のうち今どこを見ているかを示す帯
		inline Entry Progress{ "GenWave.Progress", []() -> juce::Colour { return Palette::MikuPink; } };

		// まだ作っていないときの案内
		inline Entry HintText{ "GenWave.HintText", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.5f); } };

		// 生成・再生成。地は淡い灰、文字はオフブラック。
		inline Entry GenerateBg{ "GenWave.GenerateBg", []() -> juce::Colour { return pastel(juce::Colours::grey.darker(0.3f)); } };
		inline Entry GenerateText{ "GenWave.GenerateText", []() -> juce::Colour { return Palette::OffBlack; } };

		// 窓を開け閉めするボタン (4.5.0)。3D 波形表示は淡い緑、生成過程プレビューは淡い赤。
		// MIDI ランプの右に置いた写し (3DV・過程) も同じ色
		inline Entry Wave3DOpenBg{ "GenWave.Wave3DOpenBg", []() -> juce::Colour { return pastel(juce::Colour(0xff1e4a2c)); } };
		inline Entry StageOpenBg{ "GenWave.StageOpenBg", []() -> juce::Colour { return juce::Colour(0xffa8a8ff); } };

		// 削除。作り直せるとはいえ捨てる操作なので赤。
		inline Entry DeleteBg{ "GenWave.DeleteBg", []() -> juce::Colour { return pastel(juce::Colours::red.darker(0.2f)); } };
		inline Entry DeleteText{ "GenWave.DeleteText", []() -> juce::Colour { return Palette::OffBlack; } };

		// 周期の切り替え。選ばれているものだけ差し色で塗る。
		inline Entry CycleBg{ "GenWave.CycleBg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.4f); } };
		inline Entry CycleBgOn{ "GenWave.CycleBgOn", []() -> juce::Colour { return Palette::MikuPink; } };
		inline Entry CycleText{ "GenWave.CycleText", []() -> juce::Colour { return defaultFgColor; } };
		inline Entry CycleTextOn{ "GenWave.CycleTextOn", []() -> juce::Colour { return Palette::MikuBlack; } };

		// 一時停止・シークバー・拡大率の段。地と枠は周期の切り替えと揃える。
		inline Entry ControlIcon{ "GenWave.ControlIcon", []() -> juce::Colour { return Palette::OffWhite; } };
		// 一時停止 / 再生のボタン。目に付くよう地をオフホワイト、記号をオフブラックにする。
		inline Entry PlayBg{ "GenWave.PlayBg", []() -> juce::Colour { return Palette::OffWhite; } };
		inline Entry PlayIcon{ "GenWave.PlayIcon", []() -> juce::Colour { return Palette::OffBlack; } };
		// 生成過程のプレビューで、区分 (キー・周期・テンポ・拍・小節など) のあいだに引く縦線
		inline Entry GroupDivider{ "GenWave.GroupDivider", []() -> juce::Colour { return Palette::OffWhite; } };
		// シークバーの進んだぶんと、コマの番号
		inline Entry SeekFill{ "GenWave.SeekFill", []() -> juce::Colour { return Palette::MikuPink.get().withAlpha(0.3f); } };
		inline Entry SeekText{ "GenWave.SeekText", []() -> juce::Colour { return Palette::OffWhite; } };

		// 生成中の波形の窓 (4.4.0)。窓の地・段の見出し・使わない段の「OFF」
		inline Entry WindowBg{ "GenWave.WindowBg", []() -> juce::Colour { return juce::Colour(0xff16161d); } };
		inline Entry RowText{ "GenWave.RowText", []() -> juce::Colour { return Palette::OffWhite; } };
		inline Entry OffText{ "GenWave.OffText", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.35f); } };
		// 窓の中の操作 (選択肢・数値の欄・チェック)。地・文字・縁・チェックの印とスライダーの差し色
		inline Entry WindowControlText{ "GenWave.WindowControlText", []() -> juce::Colour { return Palette::OffWhite; } };
		inline Entry WindowControlAccent{ "GenWave.WindowControlAccent", []() -> juce::Colour { return Palette::MikuPink; } };
	};

	namespace Wave3D {
		// 3D 波形表示 (4.5.0)。窓の地と、線を描く面
		inline Entry WindowBg{ "Wave3D.WindowBg", []() -> juce::Colour { return juce::Colour(0xff16161d); } };
		inline Entry PlotBg{ "Wave3D.PlotBg", []() -> juce::Colour { return juce::Colour(0xff0d0d12); } };
		// 線。奥ほど薄くする (手前が濃い)
		inline Entry Line{ "Wave3D.Line", []() -> juce::Colour { return juce::Colours::green.brighter(0.5f); } };
		// ウェーブテーブルの、いま鳴らしているスロット
		inline Entry CurrentSlot{ "Wave3D.CurrentSlot", []() -> juce::Colour { return Palette::MikuPink; } };
		// 軸と目盛り、その字
		inline Entry Axis{ "Wave3D.Axis", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.35f); } };
		inline Entry AxisText{ "Wave3D.AxisText", []() -> juce::Colour { return Palette::OffWhite; } };
		// 「ピーク値表示」の札の地と字、山と谷の印 (4.5.0)
		inline Entry PeakBg{ "Wave3D.PeakBg", []() -> juce::Colour { return juce::Colour(0xb0101018); } };
		inline Entry PeakText{ "Wave3D.PeakText", []() -> juce::Colour { return juce::Colour(0xfffff3a6); } };
		inline Entry PeakMark{ "Wave3D.PeakMark", []() -> juce::Colour { return juce::Colour(0xfffff3a6); } };

		// 生成過程プレビューの枠・ファイルブラウザーの行を「描画」で 3D にしたときの線・床・奥行きの字。
		// 枠の地は 2D と同じ GenWave.Bg
		inline Entry PreviewLine{ "Wave3D.PreviewLine", []() -> juce::Colour { return juce::Colours::green.brighter(0.5f); } };
		inline Entry PreviewAxis{ "Wave3D.PreviewAxis", []() -> juce::Colour { return juce::Colours::yellow.withAlpha(0.35f); } };
		inline Entry PreviewText{ "Wave3D.PreviewText", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.5f); } };
		// 「3D オシロ (周波数)」の線 (4.5.0)。白に寄せた黄色
		inline Entry PreviewFrequencyLine{ "Wave3D.PreviewFrequencyLine", []() -> juce::Colour { return juce::Colour(0xfffff3a6); } };
		// 線の上にカーソルを置いたときに出す値の札 (4.5.0)
		inline Entry HoverBg{ "Wave3D.HoverBg", []() -> juce::Colour { return juce::Colour(0xe0101018); } };
		inline Entry HoverBorder{ "Wave3D.HoverBorder", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.5f); } };
		inline Entry HoverText{ "Wave3D.HoverText", []() -> juce::Colour { return Palette::OffWhite; } };
	};

	namespace WaveFile {
		// 波形メモリの読み込みボタン。WT と WT2 を見分けられるよう、
		// 白に寄せた淡い色で塗り分ける。文字はボタンの既定 (オフブラック)。
		inline Entry LoadWtBg{ "WaveFile.LoadWtBg", []() -> juce::Colour { return juce::Colour::fromRGB(0xD4, 0xEA, 0xFF); } };
		inline Entry LoadWt2Bg{ "WaveFile.LoadWt2Bg", []() -> juce::Colour { return juce::Colour::fromRGB(0xD6, 0xF5, 0xD6); } };

		// WT / WT2 の波形ファイルの読み書き。読むほうは淡い黄、書くほうは淡い青。
		inline Entry ImportBg{ "WaveFile.ImportBg", []() -> juce::Colour { return juce::Colour::fromRGB(0xFF, 0xF6, 0xC4); } };
		inline Entry ExportBg{ "WaveFile.ExportBg", []() -> juce::Colour { return juce::Colour::fromRGB(0xD4, 0xEA, 0xFF); } };
	};

	namespace ScrollBar {
		inline Entry Thumb{ "ScrollBar.Thumb", []() -> juce::Colour { return juce::Colours::darkgrey; } };
	};
	namespace Label {
		inline Entry Text{ "Label.Text", []() -> juce::Colour { return defaultFgColor; } };
		inline Entry CategoryText{ "Label.CategoryText", []() -> juce::Colour { return juce::Colours::yellow; } };

		// スライダーやセレクタの左に出るラベルの地色。
		// 行がひと続きの帯に見えるようにするためのものなので、
		// 文字が読みにくくならない程度にごく薄く敷く。
		inline Entry RowBg{ "Label.RowBg", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.08f); } };
	};
	// ============================================================================
	// タブの色
	// ============================================================================
	// 音源の系統ごとに色を分ける。どのタブがどれを使うかは各プラグインの
	// GuiLF が決める。タブの並びはプラグインごとに違うため。
	//
	// 値は juce::Colours の定数と同じものを数値で書いてある。名前で
	// 書くと、まだ作られていない色を読む危険があるため。
	namespace Tab
	{
		inline Entry Fm{ "Tab.Fm", []() -> juce::Colour { return pastel(juce::Colour(0xff006400)); } };            // darkgreen
		inline Entry Ssg{ "Tab.Ssg", []() -> juce::Colour { return pastel(juce::Colour(0xff00008b)); } };          // darkblue
		inline Entry Wt{ "Tab.Wt", []() -> juce::Colour { return pastel(juce::Colour(0xff00ced1)); } };            // darkturquoise
		inline Entry Pcm{ "Tab.Pcm", []() -> juce::Colour { return pastel(juce::Colour(0xff663399)); } };          // rebeccapurple
		inline Entry Beep{ "Tab.Beep", []() -> juce::Colour { return pastel(juce::Colour(0xff00008b)); } };        // darkblue
		inline Entry Advanced{ "Tab.Advanced", []() -> juce::Colour { return pastel(juce::Colour(0xff8b0000)); } };// darkred
		inline Entry Utility{ "Tab.Utility", []() -> juce::Colour { return pastel(juce::Colour(0xffb8860b)); } };  // darkgoldenrod
		inline Entry Other{ "Tab.Other", []() -> juce::Colour { return pastel(juce::Colour(0xff555555)); } };      // darkgrey
	}

	namespace Category {
		// 80〜90 年代を意識したレトロモダン。文字は黒、背景はカテゴリ色。
		inline Entry Text{ "Category.Text", []() -> juce::Colour { return juce::Colours::black; } };

		// 黒い文字を載せるので、素の色より明るくして陰にならないようにする。
		// そのうえで白との中間まで退かせ、彩度を落とす。見出しは画面に多数
		// 並ぶため、鮮やかなままだと中身より目立ってしまう。
		// 色の役割 (ハード / ソフト / その他) は色相で残る。
		inline Entry HwBg{ "Category.HwBg", []() -> juce::Colour { return juce::Colours::yellow.brighter(0.5f).interpolatedWith(juce::Colours::white, 0.5f); } };
		inline Entry SwBg{ "Category.SwBg", []() -> juce::Colour { return juce::Colours::aqua.brighter(0.5f).interpolatedWith(juce::Colours::white, 0.5f); } };

		// ソフトウェア区分の内訳。数が増えて水色ひと色では見分けが付かなく
		// なったので、役割ごとに色相を分ける。明るさの落とし方は他の区分と
		// 同じにしてあり、並んだときに浮かない。
		//
		// 音量にかかわるもの (AMP ENV / SSG SW AMP ENV / WT AMP MOD など)
		inline Entry SwAmpBg{ "Category.SwAmpBg", []() -> juce::Colour { return juce::Colours::blue.brighter(0.5f).interpolatedWith(juce::Colours::white, 0.5f); } };

		// 音程にかかわるもの (PITCH ENV / SSG SW PITCH ENV / WT PITCH MOD など)
		inline Entry SwPitchBg{ "Category.SwPitchBg", []() -> juce::Colour { return juce::Colours::turquoise.brighter(0.5f).interpolatedWith(juce::Colours::white, 0.5f); } };

		// TAP AMP / PITCH SEQUENCER (4.3.0)。鍵を押すたびに段を進める区分は、
		// 時間で動くエンベロープの区分と見分けられるよう、色の組を変える。
		// 音量がシアン、音程が白寄りの紫
		inline Entry TapAmpBg{ "Category.TapAmpBg", []() -> juce::Colour { return pastel(juce::Colour(0xff00ffff).interpolatedWith(juce::Colours::white, 0.35f)); } };      // cyan
		inline Entry TapPitchBg{ "Category.TapPitchBg", []() -> juce::Colour { return juce::Colour(0xff9370db).interpolatedWith(juce::Colours::white, 0.4f); } }; // mediumpurple

		// パラメータを動かす区分 (PARAM ENV[256] / TAP PARAM SEQUENCER。4.3.0)。
		// 白寄りのダークブルー
		inline Entry ParamBg{ "Category.ParamBg", []() -> juce::Colour { return pastel(juce::Colour(0xff00008b).interpolatedWith(juce::Colours::white, 0.5f)); } };     // darkblue

		// LFO。音量と音程の両方へ掛かるので、どちらとも別の色相にする。
		inline Entry SwLfoBg{ "Category.SwLfoBg", []() -> juce::Colour { return pastel(juce::Colours::purple.brighter(0.5f).interpolatedWith(juce::Colours::white, 0.5f)); } };
		inline Entry OtherBg{ "Category.OtherBg", []() -> juce::Colour { return juce::Colours::lime.brighter(0.5f).interpolatedWith(juce::Colours::white, 0.5f); } };

		// 音質にかかわるカテゴリ。他の区分と並んだときに一目で分かるよう、
		// ハード / ソフト / その他とは別の色相を当てる。
		inline Entry QualityBg{ "Category.QualityBg", []() -> juce::Colour { return juce::Colours::red.brighter(0.5f).interpolatedWith(juce::Colours::white, 0.5f); } };

		// SETTINGS の見出し。設定画面はカテゴリの色分けを持たないので、
		// 色味のない明るい地に置く。
		inline Entry SettingsBg{ "Category.SettingsBg", []() -> juce::Colour { return Palette::OffWhite; } };

		// 大区分の見出し。小区分の色 (ハード / ソフト / その他) を上から
		// 塗り潰さないよう、色味のないオフホワイトにする。
		inline Entry MajorBg{ "Category.MajorBg", []() -> juce::Colour { return Palette::OffWhite; } };

		// FX の効果の区分 (4.5.0)。「エフェクト」の枠へまとめた効果ごとの見出し。
		// オフホワイトの地にオフブラックの文字
		inline Entry FxBg{ "Category.FxBg", []() -> juce::Colour { return Palette::OffWhite; } };
		inline Entry FxText{ "Category.FxText", []() -> juce::Colour { return Palette::OffBlack; } };

		// カテゴリを開いたとき、中身の背後へ敷く色。
		inline Entry ContentBg{ "Category.ContentBg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.5f); } };

		// マウスが乗っている区分の中身の背後。ContentBg より少し明るい (4.3.0)
		inline Entry ContentBgHover{ "Category.ContentBgHover", []() -> juce::Colour { return ContentBg.get().brighter(0.3f); } };

		// 開閉マーカー。閉じているときは黒、開いているときはピンク。
		// ピンクは初音ミクの髪留めやイヤホンの色を参照した差し色。
		inline Entry MarkerClosed{ "Category.MarkerClosed", []() -> juce::Colour { return Palette::MikuBlack; } };
		inline Entry MarkerOpen{ "Category.MarkerOpen", []() -> juce::Colour { return Palette::MikuPink; } };

		// マーカーの縁。背景が黄でも水色でも見えるよう常に暗い色を敷く。
		inline Entry MarkerBorder{ "Category.MarkerBorder", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.6f); } };
	};

	// 明るい面を持つ部品 (ボタン・コンボボックス) の輪郭。
	inline Entry Outline{ "Outline", []() -> juce::Colour { return Palette::BorderGray; } };
	namespace Slider {
		// FF1 のステータスバーを意識した見た目。枠の中を左から塗る。
		inline Entry Bar{ "Slider.Bar", []() -> juce::Colour { return Palette::SliderBarBlue; } };
		inline Entry Frame{ "Slider.Frame", []() -> juce::Colour { return Palette::BorderGray; } };

		// まだ塗られていない側。暗くしておくと、塗った部分が伸びて見える。
		inline Entry Trough{ "Slider.Trough", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.35f); } };

		// つまみは置かない形になったので Thumb は使っていない。
		// Track は Config の既定値として残してある。
		inline Entry Track{ "Slider.Track", []() -> juce::Colour { return Bar; } };
		inline Entry Thumb{ "Slider.Thumb", []() -> juce::Colour { return juce::Colour::fromRGB(0x8, 0x8, 0xB3); } };
		namespace Value {
			inline Entry Text{ "Slider.Value.Text", []() -> juce::Colour { return Palette::OffWhite; } };
			inline Entry Highlight{ "Slider.Value.Highlight", []() -> juce::Colour { return juce::Colour::fromFloatRGBA(0.7f, 0.7f, 0.03f, 0.2f); } };
			inline Entry Border{ "Slider.Value.Border", []() -> juce::Colour { return Palette::BorderGray; } };
		};
		// 値を動かすボタン (ナッジ)
		namespace Nudge {
			// 並びを出し入れする N ボタン
			inline Entry Toggle{ "Slider.Nudge.Toggle", []() -> juce::Colour { return pastel(juce::Colours::darkorange); } };
			// 既定の値・0 へ戻すボタン
			inline Entry Reset{ "Slider.Nudge.Reset", []() -> juce::Colour { return pastel(juce::Colours::aquamarine); } };
			// つまみの N ボタンで開く並びの地と縁
			inline Entry PopupBg{ "Slider.Nudge.PopupBg", []() -> juce::Colour { return Palette::OffBlack; } };
			inline Entry PopupBorder{ "Slider.Nudge.PopupBorder", []() -> juce::Colour { return Palette::BorderGray; } };
		};
	};
	namespace ComboBox {
		inline Entry Text{ "ComboBox.Text", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry Bg{ "ComboBox.Bg", []() -> juce::Colour { return Palette::OffWhite; } };
		inline Entry Arrow{ "ComboBox.Arrow", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry Border{ "ComboBox.Border", []() -> juce::Colour { return juce::Colour(0xffd2d2d2); } };

		// ドロップダウン。選んでいる行だけ地色を上げて、
		// それ以外は一段落とすことで、どこにいるかが分かるようにする。
		inline Entry PopupSelectedBg{ "ComboBox.PopupSelectedBg", []() -> juce::Colour { return Palette::OffWhite; } };
		inline Entry PopupSelectedText{ "ComboBox.PopupSelectedText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry PopupBg{ "ComboBox.PopupBg", []() -> juce::Colour { return Palette::OffWhite.get().darker(0.2f); } };
		inline Entry PopupBorder{ "ComboBox.PopupBorder", []() -> juce::Colour { return juce::Colour(0xff747a78); } };
	};

	// 右クリックなどで開くメニュー。選べない項目の字と区切り線は、コンボボックスの一覧もここの色を使う
	namespace PopupMenu {
		inline Entry Text{ "PopupMenu.Text", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry TextDisabled{ "PopupMenu.TextDisabled", []() -> juce::Colour { return juce::Colour(0xff6f787c); } };
		inline Entry Bg{ "PopupMenu.Bg", []() -> juce::Colour { return Palette::OffWhite.get().darker(0.2f); } };
		inline Entry SelectedText{ "PopupMenu.SelectedText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry SelectedBg{ "PopupMenu.SelectedBg", []() -> juce::Colour { return Palette::OffWhite; } };
		inline Entry Border{ "PopupMenu.Border", []() -> juce::Colour { return juce::Colour(0xffadb2b4); } };
		inline Entry Separator{ "PopupMenu.Separator", []() -> juce::Colour { return juce::Colour(0xff6f787c); } };
	}
	namespace ToggleButton {
		inline Entry Fg{ "ToggleButton.Fg", []() -> juce::Colour { return defaultFgColor; } };

		// 四角の枠は常に同じ色で、中のランプだけが状態で入れ替わる。
		inline Entry Box{ "ToggleButton.Box", []() -> juce::Colour { return Palette::OffWhite; } };

		// ON/OFF ボタン (4.5.0)。外枠は Box、そのすぐ内側の縁、中の溝と、左 (ON)・右 (OFF) へ動くつまみ。
		// 1 つを選ぶボタンは、点いているとつまみの色、消えていると溝の色
		inline Entry Edge{ "ToggleButton.Edge", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry Track{ "ToggleButton.Track", []() -> juce::Colour { return juce::Colour(0xff4c4c4c); } };
		inline Entry Knob{ "ToggleButton.Knob", []() -> juce::Colour { return Palette::OffWhite; } };

		// アルゴリズムマトリックスのマス目 (つながっている / いない)
		inline Entry LampOn{ "ToggleButton.LampOn", []() -> juce::Colour { return Palette::OffWhite; } };
		inline Entry LampOff{ "ToggleButton.LampOff", []() -> juce::Colour { return juce::Colour(0xff666d6b); } };
	};

	// 段ごとの値を並べて描く帯 (SSG SW エンベロープなど)。
	// 段の数だけつまみを置く代わりに、選んでいない段はここへ描く。
	namespace StepValues {
		inline Entry Bg{ "StepValues.Bg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.25f); } };
		inline Entry Text{ "StepValues.Text", []() -> juce::Colour { return defaultFgColor; } };

		// STEP で使われていない段。消さずに薄く出して、増やしたときの行き先が分かるようにする。
		inline Entry DimText{ "StepValues.DimText", []() -> juce::Colour { return defaultFgColor.get().withAlpha(0.35f); } };

		// いま値のつまみが束縛されている段。
		inline Entry Selected{ "StepValues.Selected", []() -> juce::Colour { return juce::Colours::yellow; } };
		inline Entry SelectedBg{ "StepValues.SelectedBg", []() -> juce::Colour { return juce::Colours::yellow.withAlpha(0.18f); } };
		inline Entry Frame{ "StepValues.Frame", []() -> juce::Colour { return Palette::BorderGray; } };

		// 段のループの一覧で、無限のまま外側や跨いでいる側へ進めなくしている組の印。
		inline Entry Warning{ "StepValues.Warning", []() -> juce::Colour { return juce::Colours::orange; } };

		// TAP SEQUENCER の SKIP の段 (補正しない段)。棒を左から右までいっぱいに引く。
		// 値のつまみが指しているときは SkipSelected。
		inline Entry Skip{ "StepValues.Skip", []() -> juce::Colour { return juce::Colours::red; } };
		inline Entry SkipSelected{ "StepValues.SkipSelected", []() -> juce::Colour { return juce::Colours::orange; } };
	};

	namespace TextButton {
		inline Entry Text{ "TextButton.Text", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry TextOn{ "TextButton.TextOn", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry Bg{ "TextButton.Bg", []() -> juce::Colour { return Palette::OffWhite; } };

		// 標準のボタンだけが使う。押しているあいだの地、下端の線、隣とつながったときの仕切り
		inline Entry BgDown{ "TextButton.BgDown", []() -> juce::Colour { return juce::Colour(0xffcccccc); } };
		inline Entry Border{ "TextButton.Border", []() -> juce::Colour { return juce::Colour(0xffd2d2d2); } };
		inline Entry Separator{ "TextButton.Separator", []() -> juce::Colour { return Palette::OffBlack; } };
	};
	// EDIT 区分
	namespace Edit {
		// EDIT へ移したボタンの文字 (Level -> All Ch / Duplicate Op Params など)
		inline Entry ButtonText{ "Edit.ButtonText", []() -> juce::Colour { return Palette::OffBlack; } };

		// EDIT へ移したボタンの地
		inline Entry MovedButtonBg{ "Edit.MovedButtonBg", []() -> juce::Colour { return pastel(juce::Colours::turquoise.darker(0.5f)); } };

		// Duplicate Ops Params / Duplicate Targets の地。1 つずつ写すボタンと見分けるための青
		inline Entry DuplicateOpsBg{ "Edit.DuplicateOpsBg", []() -> juce::Colour { return pastel(juce::Colour::fromRGB(0x1F, 0x4E, 0xC8)); } };

		// Clear Targets のダイアログの「クリア」。消してしまうボタンなので赤
		inline Entry ClearBg{ "Edit.ClearBg", []() -> juce::Colour { return pastel(juce::Colour::fromRGB(0xC0, 0x20, 0x20)); } };

		// TARGET の複写・消去のダイアログの「全てチェックを入れる / 外す」。黄を少し差す
		inline Entry CheckAllBg{ "Edit.CheckAllBg", []() -> juce::Colour { return pastel(juce::Colour::fromRGB(0x6E, 0x64, 0x28)); } };

		// TARGET の複写・消去のダイアログ
		inline Entry DialogBg{ "Edit.DialogBg", []() -> juce::Colour { return Editor::defaultBg; } };
		inline Entry DialogBorder{ "Edit.DialogBorder", []() -> juce::Colour { return Palette::OffWhite; } };

		// オペレーターの複写ダイアログの外側。押すと閉じることが分かるよう、画面を薄く暗くする
		inline Entry DialogBackdrop{ "Edit.DialogBackdrop", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.35f); } };
	};
	// アルゴリズムマトリックスのダイアログを開く「編集」ボタン (4.5.0)。白みの赤の地にオフブラックの文字
	namespace AlgMatrix {
		inline Entry EditButtonBg{ "AlgMatrix.EditButtonBg", []() -> juce::Colour { return juce::Colour::fromRGB(0xF4, 0xB8, 0xB8); } };
		inline Entry EditButtonText{ "AlgMatrix.EditButtonText", []() -> juce::Colour { return Palette::OffBlack; } };

		// ダイアログの、行列のチェックをまとめて入切するボタン。オフホワイトの地にオフブラックの太字
		inline Entry BulkButtonBg{ "AlgMatrix.BulkButtonBg", []() -> juce::Colour { return Palette::OffWhite; } };
		inline Entry BulkButtonText{ "AlgMatrix.BulkButtonText", []() -> juce::Colour { return Palette::OffBlack; } };

		// メイングループの「高さの自動調整」ボタン。淡い青の地にオフブラックの太字
		inline Entry AutoHeightButtonBg{ "AlgMatrix.AutoHeightButtonBg", []() -> juce::Colour { return pastel(juce::Colours::darkblue); } };
		inline Entry AutoHeightButtonText{ "AlgMatrix.AutoHeightButtonText", []() -> juce::Colour { return Palette::OffBlack; } };

		// メイングループの OP 図の、高さを変えるつまみ
		inline Entry GraphGrip{ "AlgMatrix.GraphGrip", []() -> juce::Colour { return juce::Colours::grey; } };
		inline Entry GraphGripHover{ "AlgMatrix.GraphGripHover", []() -> juce::Colour { return Palette::OffWhite; } };
	};
	namespace HyperLink {
		inline Entry Fg{ "HyperLink.Fg", []() -> juce::Colour { return juce::Colours::lightblue; } };
	};
	namespace TableList {
		inline Entry Text{ "TableList.Text", []() -> juce::Colour { return defaultFgColor; } };
		inline Entry SelectedBg{ "TableList.SelectedBg", []() -> juce::Colour { return juce::Colours::lightblue.withAlpha(0.5f); } };
		inline Entry RowBg1{ "TableList.RowBg1", []() -> juce::Colour { return defaultBgColor; } };
		inline Entry RowBg2{ "TableList.RowBg2", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.1f); } };
	};
	namespace TextEditor {
		inline Entry Text{ "TextEditor.Text", []() -> juce::Colour { return defaultFgColor; } };
		inline Entry Bg{ "TextEditor.Bg", []() -> juce::Colour { return defaultBgColor; } };
		inline Entry Border{ "TextEditor.Border", []() -> juce::Colour { return defaultFgColor; } };
	};
	namespace WaveformContainer {
		inline Entry Track{ "WaveformContainer.Track", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.5f); } };
		inline Entry Thumb{ "WaveformContainer.Thumb", []() -> juce::Colour { return juce::Colour::fromRGB(0x8, 0x8, 0xB3); } };
		namespace ResetBtn {
			inline Entry P01{ "WaveformContainer.ResetBtn.P01", []() -> juce::Colour { return pastel(juce::Colours::white.withAlpha(0.7f)); } };
			inline Entry P001{ "WaveformContainer.ResetBtn.P001", []() -> juce::Colour { return pastel(juce::Colours::grey.withAlpha(0.7f)); } };
			inline Entry To1{ "WaveformContainer.ResetBtn.To1", []() -> juce::Colour { return pastel(juce::Colours::red.withAlpha(0.7f)); } };
			inline Entry To05{ "WaveformContainer.ResetBtn.To05", []() -> juce::Colour { return pastel(juce::Colours::yellow.withAlpha(0.7f)); } };
			inline Entry To0{ "WaveformContainer.ResetBtn.To0", []() -> juce::Colour { return pastel(juce::Colours::green.withAlpha(0.7f)); } };
			inline Entry ToM05{ "WaveformContainer.ResetBtn.ToM05", []() -> juce::Colour { return pastel(juce::Colours::cyan.withAlpha(0.7f)); } };
			inline Entry ToM1{ "WaveformContainer.ResetBtn.ToM1", []() -> juce::Colour { return pastel(juce::Colours::blue.withAlpha(0.7f)); } };
			inline Entry M001{ "WaveformContainer.ResetBtn.M001", []() -> juce::Colour { return pastel(juce::Colours::grey.withAlpha(0.7f)); } };
			inline Entry M01{ "WaveformContainer.ResetBtn.M01", []() -> juce::Colour { return pastel(juce::Colours::black.withAlpha(0.7f)); } };
		}
	};
	namespace Waveform2Container {
		inline Entry Track{ "Waveform2Container.Track", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.5f); } };
		inline Entry Thumb{ "Waveform2Container.Thumb", []() -> juce::Colour { return juce::Colour::fromRGB(0x8, 0x8, 0xB3); } };
		namespace ResetBtn {
			inline Entry ToCenter{ "Waveform2Container.ResetBtn.ToCenter", []() -> juce::Colour { return pastel(juce::Colours::green.withAlpha(0.7f)); } };
			inline Entry ToMax{ "Waveform2Container.ResetBtn.ToMax", []() -> juce::Colour { return pastel(juce::Colours::red.withAlpha(0.7f)); } };
			inline Entry To0{ "Waveform2Container.ResetBtn.To0", []() -> juce::Colour { return pastel(juce::Colours::blue.withAlpha(0.7f)); } };
		}
	};
	namespace Settings {
		inline Entry SaveAsDefaultBtnBg{ "Settings.SaveAsDefaultBtnBg", []() -> juce::Colour { return pastel(juce::Colours::green.withAlpha(0.5f)); } };
	};

	// ============================================================================
	// 2686VFX の枠の色
	// ============================================================================
	// 効果と変調が横に並ぶので、枠の地色で系統を分ける。
	// 濃さの付け方は 3.0.0 までの効果の枠に合わせてある。
	// ============================================================================
	// 画面右上のシステムボタン
	// ============================================================================
	// 区分をまとめて開閉するボタン。効くのが表示だけなので、
	// 他のシステムボタンとは色味を分けて青紫にしてある。
	namespace SystemBtn {
		inline Entry CategoryToggleBg{ "SystemBtn.CategoryToggleBg", []() -> juce::Colour { return pastel(juce::Colour::fromRGB(0x1B, 0x1F, 0x8A)); } };
		inline Entry CategoryToggleText{ "SystemBtn.CategoryToggleText", []() -> juce::Colour { return Palette::OffBlack; } };

		// コピー履歴 (CPHIST)。区分の一括開閉と見分けるための青
		inline Entry CopyHistoryBg{ "SystemBtn.CopyHistoryBg", []() -> juce::Colour { return pastel(juce::Colour::fromRGB(0x20, 0x60, 0xFF)); } };
	};

	namespace FxGroup {
		// 効果そのもの。PCM ビットクラッシャーも含めてこの色。
		inline Entry Fx{ "FxGroup.Fx", []() -> juce::Colour { return juce::Colours::darkblue.darker(0.3f).withAlpha(0.5f); } };

		// 出力へ掛ける変調 (エンベロープと MOD)
		inline Entry Mod{ "FxGroup.Mod", []() -> juce::Colour { return juce::Colours::darkred.darker(0.3f).withAlpha(0.5f); } };

		inline Entry Lfo{ "FxGroup.Lfo", []() -> juce::Colour { return juce::Colours::darkgreen.darker(0.3f).withAlpha(0.5f); } };

		// MUL・DET や UNISON・HARMONY など、上のどれでもないもの
		inline Entry Other{ "FxGroup.Other", []() -> juce::Colour { return juce::Colours::darkcyan.darker(0.3f).withAlpha(0.5f); } };
	};

	// ============================================================================
	// 4.4.0 で COLORS へ出した色 (それまで各部品に直書きしていたもの)
	// ============================================================================
	// 画面の上の段 (プレビューの開閉・PANIC・UNDO / REDO・INIT・MINI) と、小さい表示のときの板
	namespace Header {
		inline Entry PreviewText{ "Header.PreviewText", []() -> juce::Colour { return juce::Colours::white; } };
		inline Entry PreviewToggleBg{ "Header.PreviewToggleBg", []() -> juce::Colour { return pastel(juce::Colours::green); } };
		inline Entry PreviewToggleText{ "Header.PreviewToggleText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry PreviewToggleTextOff{ "Header.PreviewToggleTextOff", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry PanicBg{ "Header.PanicBg", []() -> juce::Colour { return pastel(juce::Colours::red); } };
		inline Entry PanicText{ "Header.PanicText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry PanicTextOff{ "Header.PanicTextOff", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry UndoBg{ "Header.UndoBg", []() -> juce::Colour { return pastel(juce::Colours::blue); } };
		inline Entry UndoText{ "Header.UndoText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry UndoTextOff{ "Header.UndoTextOff", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry InitBg{ "Header.InitBg", []() -> juce::Colour { return juce::Colours::white; } };
		inline Entry InitText{ "Header.InitText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry InitTextOff{ "Header.InitTextOff", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry MiniModeText{ "Header.MiniModeText", []() -> juce::Colour { return juce::Colours::green.brighter(0.6f); } };
		inline Entry MiniPresetText{ "Header.MiniPresetText", []() -> juce::Colour { return juce::Colours::antiquewhite; } };
		inline Entry MiniToggleBg{ "Header.MiniToggleBg", []() -> juce::Colour { return pastel(juce::Colours::cyan); } };
		inline Entry MiniToggleText{ "Header.MiniToggleText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry MiniToggleTextOff{ "Header.MiniToggleTextOff", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry MiniBoard{ "Header.MiniBoard", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.3f); } };
		inline Entry MiniBand{ "Header.MiniBand", []() -> juce::Colour { return juce::Colours::blue.withAlpha(0.15f); } };
	};
	// リアルタイムのオシロ。L / R の地と線、真ん中の地と線、枠・軸・加工前の線、倍率の字
	namespace Scope {
		inline Entry BgLR{ "Scope.BgLR", []() -> juce::Colour { return juce::Colours::white.darker(0.2f).withAlpha(0.5f); } };
		inline Entry LineL{ "Scope.LineL", []() -> juce::Colour { return juce::Colours::blue.brighter(0.1f); } };
		inline Entry BgMono{ "Scope.BgMono", []() -> juce::Colour { return juce::Colours::darkgreen.darker(0.8f).withAlpha(0.5f); } };
		inline Entry LineM{ "Scope.LineM", []() -> juce::Colour { return juce::Colours::green.brighter(0.5f); } };
		inline Entry LineR{ "Scope.LineR", []() -> juce::Colour { return juce::Colours::red; } };
		inline Entry Border{ "Scope.Border", []() -> juce::Colour { return juce::Colours::white; } };
		inline Entry Axis{ "Scope.Axis", []() -> juce::Colour { return juce::Colours::yellow; } };
		inline Entry Dry{ "Scope.Dry", []() -> juce::Colour { return juce::Colours::grey.withAlpha(0.6f); } };
		inline Entry ZoomText{ "Scope.ZoomText", []() -> juce::Colour { return juce::Colours::white; } };
	};
	// 鳴っているかの印
	namespace PlayingState {
		inline Entry On{ "PlayingState.On", []() -> juce::Colour { return juce::Colours::yellow; } };
		inline Entry Off{ "PlayingState.Off", []() -> juce::Colour { return juce::Colours::yellow.darker(0.9f).withAlpha(0.6f); } };
		inline Entry Border{ "PlayingState.Border", []() -> juce::Colour { return juce::Colours::darkgrey; } };
	};
	// FM のオペレーターのエンベロープのグラフ。塗りと、段の区切りの線
	namespace FmEnvGraph {
		inline Entry Fill{ "FmEnvGraph.Fill", []() -> juce::Colour { return juce::Colours::cyan; } };
		inline Entry AttackLine{ "FmEnvGraph.AttackLine", []() -> juce::Colour { return juce::Colours::red; } };
		inline Entry DecayLine{ "FmEnvGraph.DecayLine", []() -> juce::Colour { return juce::Colours::blue; } };
		inline Entry SustainLine{ "FmEnvGraph.SustainLine", []() -> juce::Colour { return juce::Colours::green; } };
		inline Entry Release{ "FmEnvGraph.Release", []() -> juce::Colour { return juce::Colours::yellow; } };
	};
	// 役目ごとのボタンの地と文字 (パラメータの写し・消去・取り消しにくい操作)
	namespace Button {
		inline Entry CopyBg{ "Button.CopyBg", []() -> juce::Colour { return pastel(juce::Colours::turquoise.darker(0.5f)); } };
		inline Entry ClearBg{ "Button.ClearBg", []() -> juce::Colour { return pastel(juce::Colours::darkred.withAlpha(0.7f)); } };
		inline Entry ClearText{ "Button.ClearText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry CautionBg{ "Button.CautionBg", []() -> juce::Colour { return pastel(juce::Colours::red.withAlpha(0.5f)); } };
		inline Entry CautionText{ "Button.CautionText", []() -> juce::Colour { return Palette::OffBlack; } };
	};
	// [IM] / [EX] のボタン。区分のものと、オペレーターのもの
	namespace FileButton {
		inline Entry Text{ "FileButton.Text", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry TextOn{ "FileButton.TextOn", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry ImportBg{ "FileButton.ImportBg", []() -> juce::Colour { return pastel(juce::Colours::darkkhaki.darker(0.5f)); } };
		inline Entry ExportBg{ "FileButton.ExportBg", []() -> juce::Colour { return pastel(juce::Colours::darkgreen); } };
		inline Entry ImportOpBg{ "FileButton.ImportOpBg", []() -> juce::Colour { return pastel(juce::Colours::hotpink.darker(0.5f)); } };
		inline Entry ExportOpBg{ "FileButton.ExportOpBg", []() -> juce::Colour { return pastel(juce::Colours::darkblue); } };
	};
	// FX タブ。区分の地と、RESET・ROUTE・並び / パラメータの読み書きのボタン
	namespace FxTab {
		inline Entry GroupBg{ "FxTab.GroupBg", []() -> juce::Colour { return juce::Colours::darkblue.darker(0.3f).withAlpha(0.5f); } };
		inline Entry ButtonText{ "FxTab.ButtonText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry ResetBg{ "FxTab.ResetBg", []() -> juce::Colour { return pastel(juce::Colours::grey); } };
		inline Entry RouteBg{ "FxTab.RouteBg", []() -> juce::Colour { return pastel(juce::Colours::darkgoldenrod.darker(0.2f)); } };
		inline Entry OrderImportBg{ "FxTab.OrderImportBg", []() -> juce::Colour { return pastel(juce::Colours::darkgrey); } };
		inline Entry OrderExportBg{ "FxTab.OrderExportBg", []() -> juce::Colour { return pastel(juce::Colours::darkgrey.darker(0.5f)); } };
		inline Entry ParamImportBg{ "FxTab.ParamImportBg", []() -> juce::Colour { return pastel(juce::Colours::darkgreen); } };
		inline Entry ParamExportBg{ "FxTab.ParamExportBg", []() -> juce::Colour { return pastel(juce::Colours::darkgreen.darker(0.5f)); } };
	};
	// PRESET タブ。場所の欄、ファイルの欄、各ボタン
	namespace PresetTab {
		inline Entry PathBg{ "PresetTab.PathBg", []() -> juce::Colour { return juce::Colours::transparentBlack.withAlpha(0.2f); } };
		inline Entry FilePathBg{ "PresetTab.FilePathBg", []() -> juce::Colour { return juce::Colours::darkgrey.withAlpha(0.3f); } };
		inline Entry ButtonText{ "PresetTab.ButtonText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry InitBg{ "PresetTab.InitBg", []() -> juce::Colour { return pastel(juce::Colours::darkblue.withAlpha(0.7f)); } };
		inline Entry SaveAsBg{ "PresetTab.SaveAsBg", []() -> juce::Colour { return pastel(juce::Colours::darkgreen.withAlpha(0.7f)); } };
		inline Entry DeleteBg{ "PresetTab.DeleteBg", []() -> juce::Colour { return pastel(juce::Colours::darkred.withAlpha(0.7f)); } };
		inline Entry LightButtonText{ "PresetTab.LightButtonText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry LightButtonTextDisabled{ "PresetTab.LightButtonTextDisabled", []() -> juce::Colour { return juce::Colours::white; } };
	};
	// COLORS タブ。検索の欄を空にするボタン
	namespace ColorsTab {
		inline Entry SearchClearBg{ "ColorsTab.SearchClearBg", []() -> juce::Colour { return pastel(juce::Colours::yellow); } };
		inline Entry SearchClearText{ "ColorsTab.SearchClearText", []() -> juce::Colour { return Palette::OffBlack; } };
	};
	// SETTINGS タブ。見出しの字、場所の欄の枠、ボタン
	namespace SettingsTab {
		inline Entry HeadingText{ "SettingsTab.HeadingText", []() -> juce::Colour { return juce::Colours::yellow; } };
		inline Entry PathOutline{ "SettingsTab.PathOutline", []() -> juce::Colour { return juce::Colours::white; } };
		inline Entry ButtonText{ "SettingsTab.ButtonText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry ClearUndoBg{ "SettingsTab.ClearUndoBg", []() -> juce::Colour { return pastel(juce::Colours::blue.darker(0.3f).withAlpha(0.3f)); } };
	};
	// MUL の値を当てるボタン。端数・5 分の倍数・4 分の倍数・増減
	namespace MulRatio {
		inline Entry Fraction{ "MulRatio.Fraction", []() -> juce::Colour { return pastel(juce::Colours::lightseagreen.brighter(0.3f)); } };
		inline Entry Fifth{ "MulRatio.Fifth", []() -> juce::Colour { return pastel(juce::Colours::lightsalmon.brighter(0.5f)); } };
		inline Entry Quarter{ "MulRatio.Quarter", []() -> juce::Colour { return pastel(juce::Colours::lightgreen.brighter(0.5f)); } };
		inline Entry Step{ "MulRatio.Step", []() -> juce::Colour { return pastel(juce::Colours::lightblue.brighter(0.5f)); } };
	};
	// LEVEL の値を動かすボタン
	namespace LevelNudge {
		inline Entry Step{ "LevelNudge.Step", []() -> juce::Colour { return pastel(juce::Colours::lightblue.brighter(0.5f)); } };
		inline Entry One{ "LevelNudge.One", []() -> juce::Colour { return pastel(juce::Colours::yellow.brighter(0.5f)); } };
		inline Entry Quarter{ "LevelNudge.Quarter", []() -> juce::Colour { return pastel(juce::Colours::lightgreen.brighter(0.5f)); } };
		inline Entry Fifth{ "LevelNudge.Fifth", []() -> juce::Colour { return pastel(juce::Colours::lightsalmon.brighter(0.5f)); } };
		inline Entry Fraction{ "LevelNudge.Fraction", []() -> juce::Colour { return pastel(juce::Colours::lightseagreen.brighter(0.3f)); } };
	};
	// 値を動かすボタン (増減・基準・上げる・下げる)
	namespace ValueNudge {
		inline Entry Step{ "ValueNudge.Step", []() -> juce::Colour { return pastel(juce::Colours::lightblue.brighter(0.5f)); } };
		inline Entry Base{ "ValueNudge.Base", []() -> juce::Colour { return pastel(juce::Colours::yellow.brighter(0.5f)); } };
		inline Entry Up{ "ValueNudge.Up", []() -> juce::Colour { return pastel(juce::Colours::lightgreen.brighter(0.5f)); } };
		inline Entry Down{ "ValueNudge.Down", []() -> juce::Colour { return pastel(juce::Colours::lightsalmon.brighter(0.5f)); } };
	};
	// SSG SW ENV の 1.0 のボタン
	namespace SsgSwButtons {
		inline Entry One{ "SsgSwButtons.One", []() -> juce::Colour { return pastel(juce::Colours::yellow.brighter(0.5f)); } };
	};
	// MIDI のモノ / ポリへ切り替えるボタン
	namespace MidiButtons {
		inline Entry MonoText{ "MidiButtons.MonoText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry MonoBg{ "MidiButtons.MonoBg", []() -> juce::Colour { return pastel(juce::Colours::yellow.darker(0.5f)); } };
		inline Entry MonoBorder{ "MidiButtons.MonoBorder", []() -> juce::Colour { return juce::Colours::yellow; } };
		inline Entry PolyText{ "MidiButtons.PolyText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry PolyBg{ "MidiButtons.PolyBg", []() -> juce::Colour { return pastel(juce::Colours::orange.darker(0.5f)); } };
		inline Entry PolyBorder{ "MidiButtons.PolyBorder", []() -> juce::Colour { return juce::Colours::orange; } };

		// ファイルのボタン (4.5.0)。インポート・エクスポート・標準設定保存・標準設定読込
		// 白に寄せたシアン
		inline Entry ImportText{ "MidiButtons.ImportText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry ImportBg{ "MidiButtons.ImportBg", []() -> juce::Colour { return juce::Colour::fromRGB(0xD0, 0xF5, 0xF7); } };
		inline Entry ImportBorder{ "MidiButtons.ImportBorder", []() -> juce::Colour { return juce::Colour::fromRGB(0x4F, 0xB8, 0xC0); } };
		// 白に寄せた紫
		inline Entry ExportText{ "MidiButtons.ExportText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry ExportBg{ "MidiButtons.ExportBg", []() -> juce::Colour { return juce::Colour::fromRGB(0xE4, 0xD5, 0xF7); } };
		inline Entry ExportBorder{ "MidiButtons.ExportBorder", []() -> juce::Colour { return juce::Colour::fromRGB(0x96, 0x72, 0xC8); } };
		// 白に寄せた赤
		inline Entry SaveStandardText{ "MidiButtons.SaveStandardText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry SaveStandardBg{ "MidiButtons.SaveStandardBg", []() -> juce::Colour { return juce::Colour::fromRGB(0xF9, 0xD3, 0xD3); } };
		inline Entry SaveStandardBorder{ "MidiButtons.SaveStandardBorder", []() -> juce::Colour { return juce::Colour::fromRGB(0xC8, 0x6A, 0x6A); } };
		// 白に寄せた青
		inline Entry LoadStandardText{ "MidiButtons.LoadStandardText", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry LoadStandardBg{ "MidiButtons.LoadStandardBg", []() -> juce::Colour { return juce::Colour::fromRGB(0xD2, 0xDE, 0xFA); } };
		inline Entry LoadStandardBorder{ "MidiButtons.LoadStandardBorder", []() -> juce::Colour { return juce::Colour::fromRGB(0x6A, 0x86, 0xCC); } };
	};
	// FIX の Apply のボタン
	namespace FixButton {
		inline Entry ApplyBg{ "FixButton.ApplyBg", []() -> juce::Colour { return pastel(juce::Colours::blue.darker(0.1f).withAlpha(0.6f)); } };
	};
	// プリセット名の欄
	namespace PresetName {
		inline Entry Bg{ "PresetName.Bg", []() -> juce::Colour { return juce::Colours::darkblue.withAlpha(0.4f); } };
	};
	// チャンネルラベルの欄 (プリセット名の下)。地は暗い黄色 (#808000)
	namespace ChannelLabel {
		inline Entry Bg{ "ChannelLabel.Bg", []() -> juce::Colour { return juce::Colour(0xfffff3).withAlpha(0.5f); } };
	}

	// ファイルの名前を持つラベルの欄の地 (4.5.0)
	namespace WaveMemoryLabel {
		inline Entry Bg{ "WaveMemoryLabel.Bg", []() -> juce::Colour { return juce::Colour(0xfffff3).withAlpha(0.5f); } };
	}

	namespace EffectLabel {
		inline Entry Bg{ "EffectLabel.Bg", []() -> juce::Colour { return juce::Colour(0xfffff3).withAlpha(0.5f); } };
	}

	namespace FxOrderLabel {
		inline Entry Bg{ "FxOrderLabel.Bg", []() -> juce::Colour { return juce::Colour(0xfffff3).withAlpha(0.5f); } };
	}

	namespace CategoryLabel {
		inline Entry Bg{ "CategoryLabel.Bg", []() -> juce::Colour { return juce::Colour(0xfffff3).withAlpha(0.5f); } };
	};
	// WT MOD / WT AMP MOD の FDS のプリセットのボタン
	namespace WtModButtons {
		inline Entry FdsPresetBg{ "WtModButtons.FdsPresetBg", []() -> juce::Colour { return pastel(juce::Colours::darkgrey.brighter(0.2f)); } };
	};
	// WT のカスタム波形の欄
	namespace WtCustom {
		inline Entry Bg{ "WtCustom.Bg", []() -> juce::Colour { return juce::Colours::darkgrey.withAlpha(0.3f); } };
		inline Entry BgDisabled{ "WtCustom.BgDisabled", []() -> juce::Colour { return juce::Colours::darkgrey.withAlpha(0.7f); } };
		inline Entry HoverColumn{ "WtCustom.HoverColumn", []() -> juce::Colour { return juce::Colours::black; } };
		inline Entry HoverWave{ "WtCustom.HoverWave", []() -> juce::Colour { return juce::Colours::red; } };
		inline Entry Bar{ "WtCustom.Bar", []() -> juce::Colour { return juce::Colours::green; } };
		inline Entry HoverBar{ "WtCustom.HoverBar", []() -> juce::Colour { return juce::Colours::magenta; } };
		inline Entry SmoothBg{ "WtCustom.SmoothBg", []() -> juce::Colour { return pastel(juce::Colours::darkcyan); } };
	};
	// WT2 の波形の升目
	namespace Wt2Grid {
		inline Entry Disabled{ "Wt2Grid.Disabled", []() -> juce::Colour { return juce::Colours::darkgrey.withAlpha(0.7f); } };
		inline Entry Bg{ "Wt2Grid.Bg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.7f); } };
		inline Entry Grid{ "Wt2Grid.Grid", []() -> juce::Colour { return juce::Colours::grey.withAlpha(0.2f); } };
		inline Entry Cell{ "Wt2Grid.Cell", []() -> juce::Colour { return juce::Colours::blue; } };
		inline Entry CellCentre{ "Wt2Grid.CellCentre", []() -> juce::Colour { return juce::Colours::green; } };
		inline Entry CellHover{ "Wt2Grid.CellHover", []() -> juce::Colour { return juce::Colours::cyan; } };
		inline Entry CellCentreHover{ "Wt2Grid.CellCentreHover", []() -> juce::Colour { return juce::Colours::lightgreen; } };
		inline Entry CentreLine{ "Wt2Grid.CentreLine", []() -> juce::Colour { return juce::Colours::green.withAlpha(0.2f); } };
	};
	// ADVANCED のカーブのグラフ。操作点、地・枠・升目・軸・補助線・線
	namespace CurveGraph {
		inline Entry Via1{ "CurveGraph.Via1", []() -> juce::Colour { return juce::Colours::cyan; } };
		inline Entry Via2{ "CurveGraph.Via2", []() -> juce::Colour { return juce::Colours::blue; } };
		inline Entry Cp1{ "CurveGraph.Cp1", []() -> juce::Colour { return juce::Colours::green; } };
		inline Entry Cp2{ "CurveGraph.Cp2", []() -> juce::Colour { return juce::Colours::yellow; } };
		inline Entry Cp3{ "CurveGraph.Cp3", []() -> juce::Colour { return juce::Colours::orange; } };
		inline Entry Cp4{ "CurveGraph.Cp4", []() -> juce::Colour { return juce::Colours::red; } };
		inline Entry Cp5{ "CurveGraph.Cp5", []() -> juce::Colour { return juce::Colours::pink; } };
		inline Entry Cp6{ "CurveGraph.Cp6", []() -> juce::Colour { return juce::Colours::magenta; } };
		inline Entry Bg{ "CurveGraph.Bg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.5f); } };
		inline Entry Frame{ "CurveGraph.Frame", []() -> juce::Colour { return juce::Colours::grey.withAlpha(0.6f); } };
		inline Entry Grid{ "CurveGraph.Grid", []() -> juce::Colour { return juce::Colours::grey.withAlpha(0.3f); } };
		inline Entry Axis{ "CurveGraph.Axis", []() -> juce::Colour { return juce::Colours::grey.withAlpha(0.8f); } };
		inline Entry AxisText{ "CurveGraph.AxisText", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.7f); } };
		inline Entry Guide{ "CurveGraph.Guide", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.3f); } };
		inline Entry Curve{ "CurveGraph.Curve", []() -> juce::Colour { return juce::Colours::white; } };
		inline Entry HandleBorder{ "CurveGraph.HandleBorder", []() -> juce::Colour { return juce::Colours::white; } };
	};
	// エンベロープのグラフの地・枠・案内の字・真ん中の線・最大の印
	namespace EnvelopeGraphBase {
		inline Entry Bg{ "EnvelopeGraphBase.Bg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.6f); } };
		inline Entry Frame{ "EnvelopeGraphBase.Frame", []() -> juce::Colour { return juce::Colours::grey.withAlpha(0.3f); } };
		inline Entry Message{ "EnvelopeGraphBase.Message", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.8f); } };
		inline Entry CentreLine{ "EnvelopeGraphBase.CentreLine", []() -> juce::Colour { return juce::Colours::grey.withAlpha(0.5f); } };
		inline Entry MaxMarker{ "EnvelopeGraphBase.MaxMarker", []() -> juce::Colour { return juce::Colours::white; } };
	};
	// FM のアルゴリズム図と行列。線・各オペレーターの色・地
	namespace AlgRouting {
		inline Entry Carrier{ "AlgRouting.Carrier", []() -> juce::Colour { return juce::Colours::cyan.withAlpha(0.8f); } };
		inline Entry Modulator{ "AlgRouting.Modulator", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.8f); } };
		inline Entry DisabledMod{ "AlgRouting.DisabledMod", []() -> juce::Colour { return juce::Colours::grey.withAlpha(0.25f); } };
		inline Entry Feedback{ "AlgRouting.Feedback", []() -> juce::Colour { return juce::Colours::orange; } };
		inline Entry PermanentDisabled{ "AlgRouting.PermanentDisabled", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.6f); } };
		inline Entry Op1{ "AlgRouting.Op1", []() -> juce::Colour { return juce::Colours::red.brighter(0.2f); } };
		inline Entry Op2{ "AlgRouting.Op2", []() -> juce::Colour { return juce::Colours::orange.brighter(0.2f); } };
		inline Entry Op3{ "AlgRouting.Op3", []() -> juce::Colour { return juce::Colours::yellow.brighter(0.2f); } };
		inline Entry Op4{ "AlgRouting.Op4", []() -> juce::Colour { return juce::Colours::green.brighter(0.2f); } };
		inline Entry Op5{ "AlgRouting.Op5", []() -> juce::Colour { return juce::Colours::cyan.brighter(0.2f); } };
		inline Entry Op6{ "AlgRouting.Op6", []() -> juce::Colour { return juce::Colours::dodgerblue.brighter(0.2f); } };
		inline Entry Op7{ "AlgRouting.Op7", []() -> juce::Colour { return juce::Colours::magenta.brighter(0.2f); } };
		inline Entry Op8{ "AlgRouting.Op8", []() -> juce::Colour { return juce::Colour(0xffe066ff).interpolatedWith(juce::Colours::white, 0.3f); } };
		inline Entry OpText{ "AlgRouting.OpText", []() -> juce::Colour { return juce::Colours::black; } };
		inline Entry GraphBg{ "AlgRouting.GraphBg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.3f); } };
		inline Entry MatrixBg{ "AlgRouting.MatrixBg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.5f); } };
		inline Entry OutText{ "AlgRouting.OutText", []() -> juce::Colour { return juce::Colours::white; } };
	};
	// タブの見出しの縁と字 (選んでいるタブ / それ以外)
	namespace TabBar {
		inline Entry Border{ "TabBar.Border", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.5f); } };
		inline Entry TextFront{ "TabBar.TextFront", []() -> juce::Colour { return Palette::OffBlack; } };
		inline Entry TextBack{ "TabBar.TextBack", []() -> juce::Colour { return Palette::OffBlack; } };
	};
	// 値をなぞって変える欄で出る吹き出し
	namespace ValueBubble {
		inline Entry Bg{ "ValueBubble.Bg", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.8f); } };
		inline Entry Text{ "ValueBubble.Text", []() -> juce::Colour { return juce::Colours::white; } };
	};
	// ABOUT タブの板とリンク
	namespace AboutTab {
		inline Entry Family{ "AboutTab.Family", []() -> juce::Colour { return juce::Colours::white; } };
		inline Entry Board{ "AboutTab.Board", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.6f); } };
		inline Entry Link{ "AboutTab.Link", []() -> juce::Colour { return juce::Colours::lightblue; } };
	};
	// 読み込んだファイル名の欄の枠 (RHYTHM・ADPCM・ADPCM+)
	namespace FileLabel {
		inline Entry Outline{ "FileLabel.Outline", []() -> juce::Colour { return juce::Colours::white.withAlpha(0.3f); } };
	};
	// 波形の見本の上に掛ける影
	namespace WavePreviewShade {
		inline Entry Shade{ "WavePreviewShade.Shade", []() -> juce::Colour { return juce::Colours::black.withAlpha(0.35f); } };
	};
	// 表の行の字 (ふだん / 選んでいるとき)
	namespace TableRow {
		inline Entry Text{ "TableRow.Text", []() -> juce::Colour { return juce::Colours::lightgrey; } };
		inline Entry TextSelected{ "TableRow.TextSelected", []() -> juce::Colour { return juce::Colours::white; } };
	};
};
