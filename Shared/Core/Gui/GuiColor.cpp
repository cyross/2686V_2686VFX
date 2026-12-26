#include "./GuiColor.h"

#include "./GuiColorJuceNames.h"

#include <algorithm>
#include <unordered_map>

namespace GuiColor
{
	std::map<juce::String, Entry*>& registry()
	{
		static std::map<juce::String, Entry*> table;

		return table;
	}

	juce::ChangeBroadcaster& changeBroadcaster()
	{
		static juce::ChangeBroadcaster broadcaster;

		return broadcaster;
	}

	// 既定値はここでは作らない。名前を控えるだけにして、色を作るのは
	// 最初に使うときまで遅らせる。
	Entry::Entry(const char* id, Maker make) : m_make(make)
	{
		registry()[juce::String(id)] = this;
	}

	void ensureDefaults()
	{
		static const bool done = [] {
			for (const auto& kv : registry()) juce::ignoreUnused(kv.second->defaultColour());

			return true;
		}();

		juce::ignoreUnused(done);
	}

	void setColour(const juce::String& id, juce::Colour colour)
	{
		ensureDefaults();

		auto it = registry().find(id);

		if (it == registry().end()) return;

		it->second->set(colour);

		changeBroadcaster().sendChangeMessage();
	}

	void resetColour(const juce::String& id)
	{
		auto it = registry().find(id);

		if (it == registry().end()) return;

		it->second->reset();

		changeBroadcaster().sendChangeMessage();
	}

	void resetAllColours()
	{
		for (auto& kv : registry()) kv.second->reset();

		changeBroadcaster().sendChangeMessage();
	}

	namespace
	{
		// bind で写した色の控え
		class Bindings : private juce::ChangeListener, private juce::ComponentListener
		{
			std::unordered_map<juce::Component*, std::vector<std::pair<int, Ref>>> m_table;

			static void write(juce::Component& component, int colourId, juce::Colour colour)
			{
				component.setColour(colourId, colour);

				// 入力済みの文字は、打ったときの色を文字の側が持っている
				if (auto* editor = dynamic_cast<juce::TextEditor*>(&component); editor != nullptr && colourId == juce::TextEditor::textColourId)
					editor->applyColourToAllText(colour, false);
			}

			void changeListenerCallback(juce::ChangeBroadcaster*) override
			{
				std::vector<juce::Component*> components;
				components.reserve(m_table.size());

				for (const auto& kv : m_table) components.push_back(kv.first);

				// 写した先で部品が作り直されることがあるので、表を直に回さず、まだ居るかを毎回見る
				for (auto* component : components)
				{
					const auto it = m_table.find(component);

					if (it == m_table.end()) continue;

					const auto colours = it->second;

					for (const auto& [id, colour] : colours) write(*component, id, colour);
				}
			}

			void componentBeingDeleted(juce::Component& component) override { m_table.erase(&component); }
		public:
			Bindings() { changeBroadcaster().addChangeListener(this); }
			~Bindings() override { changeBroadcaster().removeChangeListener(this); }

			void set(juce::Component& component, int colourId, const Ref& colour)
			{
				auto [it, added] = m_table.try_emplace(&component);

				if (added) component.addComponentListener(this);

				auto& colours = it->second;
				const auto held = std::find_if(colours.begin(), colours.end(), [colourId](const auto& c) { return c.first == colourId; });

				if (held != colours.end()) held->second = colour;
				else colours.push_back({ colourId, colour });

				write(component, colourId, colour);
			}
		};
	}

	void bind(juce::Component& component, int colourId, const Ref& colour)
	{
		static Bindings bindings;

		bindings.set(component, colourId, colour);
	}

	Refresher::Refresher(std::function<void()> apply) : m_apply(std::move(apply))
	{
		changeBroadcaster().addChangeListener(this);
	}

	Refresher::~Refresher()
	{
		changeBroadcaster().removeChangeListener(this);
	}

	std::vector<std::pair<juce::String, juce::Colour>> namedColours()
	{
		std::vector<std::pair<juce::String, juce::Colour>> out;

		for (const auto& kv : registry()) {
			if (!kv.first.startsWith("Palette.")) continue;

			// 表示名は名前空間を外したもの
			out.push_back({ kv.first.fromLastOccurrenceOf(".", false, false), kv.second->defaultColour() });
		}

		return out;
	}

	// 数値の表から juce::Colour を作る。最初に呼ばれたときだけ作れば
	// よいので、関数の中の静的変数に置く。
	const std::vector<std::pair<juce::String, juce::Colour>>& juceColours()
	{
		static const std::vector<std::pair<juce::String, juce::Colour>> table = [] {
			std::vector<std::pair<juce::String, juce::Colour>> out;

			for (const auto& e : juceColourTable) {
				out.push_back({ juce::String(e.name), juce::Colour(e.argb) });
			}

			return out;
		}();

		return table;
	}

	// 名前が付いていればそれを、無ければ 16 進で返す。
	//
	// こちらで付けた名前を先に見る。同じ色に JUCE の名前も当たる場合、
	// この画面ではこちらの名前のほうが分かりやすいため。
	juce::String describe(juce::Colour colour)
	{
		for (const auto& kv : namedColours()) {
			if (kv.second == colour) return kv.first;
		}

		for (const auto& kv : juceColours()) {
			if (kv.second == colour) return kv.first;
		}

		return "#" + colour.toDisplayString(true);
	}
}
