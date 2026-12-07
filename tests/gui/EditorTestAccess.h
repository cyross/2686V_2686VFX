#pragma once

// 画面の中で、テストだけが触る口。PluginEditor が friend にしている。
//
// いくつかのテストで使うので、ここへ 1 つだけ置く。
#include "Core/Editor/PluginEditor.h"
#include "Shared/Core/Gui/GuiGroupFolds.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiBase.h"

#include <functional>

struct EditorTestAccess
{
    // タブの中身を後から作る仕掛けを持たない本 (2686VFX) もある
    //
    // 型に依存させないと、無い関数を requires の中で書いた時点で弾かれる。
    template <typename Editor>
    static void materializeAll(Editor& e)
    {
        if constexpr (requires { e.materializeAllTabs(); }) e.materializeAllTabs();
    }
    static juce::TabbedComponent& tabs(AudioPlugin2686VEditor& e) { return e.tabs; }

    // 畳める枠をすべて開いた state にする。画面を作る前に呼ぶ。
    // 立ち上げた直後は枠を畳んで出すので、中の部品の場所を調べるテストはこれで開いておく
    static void unfoldAllGroups(juce::AudioProcessorValueTreeState& apvts)
    {
        for (const auto& key : { GuiGroupFoldKey::opn, GuiGroupFoldKey::opna, GuiGroupFoldKey::opl, GuiGroupFoldKey::opl3,
            GuiGroupFoldKey::opm, GuiGroupFoldKey::opzx7, GuiGroupFoldKey::rhythm, GuiGroupFoldKey::fx })
            apvts.state.setProperty(key, juce::String(), nullptr);
    }

    // SETTINGS の頁 (4.5.0)。部品は縦にスクロールする欄 (contentCanvas) に載っていて、
    // 大区分は閉じた状態で始まる。onCanvas (欄に載った部品) から頁をたどり、
    // 開閉できる見出しをすべて開いてから並べ直し、欄を返す
    static juce::Component& openSettings(juce::Component& onCanvas)
    {
        auto* canvas = onCanvas.getParentComponent();
        GuiBase* settings = nullptr;

        for (auto* p = canvas; p != nullptr && settings == nullptr; p = p->getParentComponent())
            settings = dynamic_cast<GuiBase*>(p);

        jassert(canvas != nullptr && settings != nullptr);

        for (auto* child : canvas->getChildren())
            if (auto* cat = dynamic_cast<GuiCategoryLabel*>(child); cat != nullptr && cat->canChangeDetailVisible())
                cat->setDetailVisible(true);

        settings->layout(settings->getLocalBounds());

        return *canvas;
    }

    // 欄の中で、anchor (大区分の見出しなど) より下にあるもののうち、いちばん上のもの。
    // 「壁紙ファイル:」のように、大区分ごとに同じ文字の部品があるときに使う
    template <typename T>
    static T* firstBelow(juce::Component& canvas, juce::Component& anchor, const std::function<bool(T&)>& match)
    {
        T* best = nullptr;

        for (auto* child : canvas.getChildren())
            if (auto* t = dynamic_cast<T*>(child); t != nullptr && match(*t) && t->getY() > anchor.getY()
                && (best == nullptr || t->getY() < best->getY()))
                best = t;

        return best;
    }

    // 大区分の見出しを、見出しの文字で探す
    static GuiCategoryLabel* majorCategory(juce::Component& canvas, const juce::String& caption)
    {
        for (auto* child : canvas.getChildren())
            if (auto* cat = dynamic_cast<GuiCategoryLabel*>(child); cat != nullptr && cat->getCaption() == caption)
                return cat;

        return nullptr;
    }
};
