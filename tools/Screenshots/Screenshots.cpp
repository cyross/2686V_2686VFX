// ============================================================================
// マニュアルに貼るスクリーンショットを撮る道具
// ============================================================================
// 出荷するものではない。プラグインの本体 (共有コードの静的ライブラリ) をつないで
// 本物のプロセッサと画面を立ち上げ、部品の木をたどって PNG を書き出す。
// 画面のテスト (tests/gui) と同じ立ち上げ方で、プラグインごとに 1 つずつ組む
// (Screenshots_2686V など)。まとめて回すのは tools/screenshots.py。
//
// 撮るもの (名前の書式は
//   [プラグイン名](_[ペイン名])(_[グループ名])(_[大区分名])(_[区分名])(_[パラメーター群名])(_[パラメーター名])(_[各種条件]) ):
//
//   全体            : 2686V.png (立ち上げたままの姿)
//   メインペイン    : 2686V_OPNA.png (タブごと。ペイン名はタブの名前)
//   FX ペイン       : Common_FX.png (--fx-name で頭を決める。--no-fx で撮らない)
//   グループ        : 枠 (ColoredGroupComponent) を 1 つずつ開いて撮る。中の区分は初期状態
//                     スクロールで隠れるぶんがあれば、中身を丸ごと描いたもの (_all) も撮る
//   大区分 / 区分   : 開いた / 閉じた × 有効 / 無効 (札を持つ区分だけ)
//                     大区分を開いたときの中の区分は初期状態
//   パラメーター群  : 枠の中の枠。有効 / 無効
//   パラメーター    : パラメータへ束ねた部品 (とその見出し)。有効 / 無効
//   波形プレビュー  : 無音 (silent) と鳴っている (sounding) ところ。全体とペインだけの 2 通り
//   窓              : 3D 波形表示 (表示ごと)・生成過程プレビュー (描画ごと)。無音と鳴っているところ
//   ダイアログ      : モードを替えると現れるボタンで開くもの (アルゴリズムマトリックスの「編集」)
//
// 置き場は、名前の部品のうち各種条件より前 (プラグイン名〜パラメーター名) を 1 段ずつの
// ディレクトリにしたところ。ファイル名は書式どおりのまま:
//   <出力先>/2686V/2686V.png
//   <出力先>/2686V/OPNA/OPNA-Main/ALG/2686V_OPNA_OPNA-Main_ALG_open_enabled.png
//
// 区分の札 (Bypass / Enable) は表を持たずに見つける。区分の中のトグルを 1 つずつ
// 切り替え、ほかの部品が止まる / 戻るものを札とみなす。区分を足しても手が要らない。
//
// 同じ中身の画像も、名前が違えばすべて書く (どの区分・パラメーターも名前から引けるように)。
// --dedupe を渡すと 1 枚だけ残し、書かなかったものを duplicates_<プラグイン名>.tsv に
// 「書かなかった名前 → 同じ中身の名前」で残す。
//
// SHOW / HIDE のボタンで初めは隠れているまとまりは、区分を開いた姿 (open) とは別に、
// すべて出した姿 (…_shown) も撮り、中のパラメーターも撮る。選択 (波形の種類など) を
// 替えないと出ない区分・パラメーターは、選択を 1 つずつ替えて、新しく出たものを撮る。
//
// 画面に部品はあるのに撮れなかった区分・パラメーターは missing_<プラグイン名>.tsv に残す。
//
// 画面はデスクトップへ出さない。メッセージの配送 (タイマー・後回しの処理) も
// 回さないので、2686VFX のスタンドアロンが出す「ミュートします」の知らせや、
// 初めて立ち上げたときの問い合わせは出ない。
#include <JuceHeader.h>

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <vector>

#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Shared/Core/Gui/GuiColorFile.h"
#include "Shared/Core/Gui/GuiColorTheme.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiI18n.h"

#include "EditorTestAccess.h"

#if __has_include("Shared/Gui/Components/GenWave/GenWave.h")
#include "Shared/Gui/Components/GenWave/GenWave.h"
#endif

#if __has_include("Shared/Gui/Components/Wave3D/Wave3D.h")
#include "Shared/Gui/Components/Wave3D/Wave3D.h"
#define CY_SHOT_HAS_WAVE3D 1
#endif

#if __has_include("Shared/Gui/Components/StageWave/StageWaveRender.h")
#include "Shared/Gui/Components/StageWave/StageWaveRender.h"
#include "Shared/Core/Editor/EditorWave3DText.h"
#define CY_SHOT_HAS_STAGE 1
#endif

#if __has_include("Shared/Gui/Components/ShowHide/ShowHide.h")
#include "Shared/Gui/Components/ShowHide/ShowHide.h"
#define CY_SHOT_HAS_SHOW_HIDE 1
#endif

#if __has_include("Shared/Gui/Components/AlgMatrix/GuiFmAlgMatrixDialog.h")
#include "Shared/Gui/Components/AlgMatrix/GuiFmAlgMatrixDialog.h"
#define CY_SHOT_HAS_ALG_DIALOG 1
#endif

namespace
{
    // ------------------------------------------------------------------
    // 引数
    // ------------------------------------------------------------------
    struct Options
    {
        juce::File outDir;
        juce::String pluginName = JucePlugin_Name;
        juce::String lang = "ja";

        // FX ペインのファイル名の頭。空なら撮らない
        juce::String fxName;

        bool params = true;
        bool groups = true;
        bool windows = true;
        bool preview = true;

        // 撮るタブを絞る (空ならすべて)
        juce::StringArray onlyTabs;

        // 撮らずに、撮るはずの数だけ数える
        bool verbose = false;

        // 同じ中身の画像を 1 枚だけにする
        bool dedupe = false;

        // 手分けして撮るとき: タブを shards 組に分けた shard 組目だけ撮る。
        // タブのほかのもの (全体・FX ペイン・波形プレビュー・窓) は 0 組目が撮る
        int shard = 0;
        int shards = 1;
    };

    // ------------------------------------------------------------------
    // 名前
    // ------------------------------------------------------------------
    // 区切りの _ は名前の中に使わない。ファイル名に使えない字や空白は - へ寄せる。
    juce::String sanitize(const juce::String& raw)
    {
        juce::String out;

        for (auto c : raw.trim())
        {
            const bool keep = juce::CharacterFunctions::isLetterOrDigit(c) || c > 0x7f
                || c == '-' || c == '+' || c == '.' || c == '(' || c == ')' || c == '[' || c == ']' || c == '&' || c == '#';

            out << (keep ? juce::String::charToString(c) : juce::String("-"));
        }

        while (out.contains("--")) out = out.replace("--", "-");

        out = out.trimCharactersAtStart("-.").trimCharactersAtEnd("-.");

        return out;
    }

    juce::String joinName(const juce::StringArray& parts)
    {
        juce::StringArray clean;

        for (const auto& p : parts)
        {
            const auto s = sanitize(p);

            if (s.isNotEmpty()) clean.add(s);
        }

        return clean.joinIntoString("_");
    }

    // ------------------------------------------------------------------
    // 書き出し
    // ------------------------------------------------------------------
    class Writer
    {
    public:
        Writer(const juce::File& dir, bool dedupe) : m_dir(dir), m_dedupe(dedupe)
        {
            m_dir.createDirectory();
        }

        // 書いたら true。省いたら false (省くのは、同じ名前で同じ中身のもの。m_dedupe なら名前が違っても)。
        // dir は出力先からのディレクトリ (「/」区切り)。名前・重複の記録は dir/名前.png で書く
        bool write(const juce::Image& image, const juce::String& dir, const juce::String& baseName, const juce::String& kind)
        {
            if (!image.isValid() || image.getWidth() <= 1 || image.getHeight() <= 1) return false;

            auto name = baseName;

            if (name.isEmpty()) return false;

            const auto hash = hashOf(image);

            if (!m_dedupe && !m_hashesOfName[baseName].insert(hash).second) return false;

            // 同じ名前で中身が違うときは番号を足す
            if (m_names.count(name) != 0)
            {
                int n = 2;

                while (m_names.count(name + "-" + juce::String(n)) != 0) ++n;

                name = name + "-" + juce::String(n);
            }

            const auto rel = (dir.isEmpty() ? juce::String() : dir + "/") + name + ".png";

            if (auto it = m_hashes.find(hash); m_dedupe && it != m_hashes.end())
            {
                m_duplicates.add(rel + "\t" + it->second);
                return false;
            }

            m_hashes[hash] = rel;
            m_names.insert(name);

            auto file = m_dir.getChildFile(rel);

            file.getParentDirectory().createDirectory();
            file.deleteFile();

            juce::FileOutputStream out(file);

            if (!out.openedOk() || !juce::PNGImageFormat().writeImageToStream(image, out))
            {
                std::fprintf(stderr, "書けませんでした: %s\n", file.getFullPathName().toRawUTF8());
                return false;
            }

            m_manifest.add(rel + "\t" + kind + "\t" + juce::String(image.getWidth()) + "\t" + juce::String(image.getHeight()));

            if ((++m_written % 100) == 0) std::printf("  ... %d 枚\n", m_written);

            return true;
        }

        void finish(const juce::String& pluginName)
        {
            const auto manifest = m_dir.getChildFile("manifest_" + sanitize(pluginName) + ".tsv");
            manifest.replaceWithText("file\tkind\twidth\theight\n" + m_manifest.joinIntoString("\n") + "\n", false, false, "\n");

            if (m_dedupe)
            {
                const auto dup = m_dir.getChildFile("duplicates_" + sanitize(pluginName) + ".tsv");
                dup.replaceWithText("skipped\tsame_as\n" + m_duplicates.joinIntoString("\n") + "\n", false, false, "\n");
            }

            if (!missing.isEmpty())
            {
                const auto file = m_dir.getChildFile("missing_" + sanitize(pluginName) + ".tsv");
                file.replaceWithText("pane\tkind\tname\tid\treason\n" + missing.joinIntoString("\n") + "\n", false, false, "\n");
            }

            std::printf("%s: 撮れなかった区分・パラメーター %d 件\n", pluginName.toRawUTF8(), missing.size());

            std::printf("%s: %d 枚を書き、同じ中身の %d 枚を省きました\n", pluginName.toRawUTF8(), m_written, m_duplicates.size());
        }

        juce::StringArray missing;

    private:
        juce::File m_dir;
        bool m_dedupe = false;
        std::map<juce::String, std::set<juce::String>> m_hashesOfName;
        std::map<juce::String, juce::String> m_hashes;
        std::set<juce::String> m_names;
        juce::StringArray m_manifest;
        juce::StringArray m_duplicates;
        int m_written = 0;

        static juce::String hashOf(const juce::Image& image)
        {
            // 画素を FNV-1a (64 ビット) で 2 通りに回して 128 ビットにする
            juce::Image::BitmapData data(image, juce::Image::BitmapData::readOnly);

            juce::uint64 a = 0xcbf29ce484222325ull;
            juce::uint64 b = 0x84222325cbf29ce4ull;

            auto feed = [&](const juce::uint8* p, size_t n) {
                for (size_t i = 0; i < n; ++i)
                {
                    a = (a ^ p[i]) * 0x100000001b3ull;
                    b = (b ^ p[i]) * 0x100000001b3ull + 0x9e3779b97f4a7c15ull;
                }
            };

            feed(reinterpret_cast<const juce::uint8*>(&data.width), sizeof(data.width));
            feed(reinterpret_cast<const juce::uint8*>(&data.height), sizeof(data.height));

            for (int y = 0; y < data.height; ++y)
                feed(data.getLinePointer(y), (size_t)(data.width * data.pixelStride));

            return juce::String::toHexString((juce::int64)a) + juce::String::toHexString((juce::int64)b);
        }
    };

    // ------------------------------------------------------------------
    // 部品の木
    // ------------------------------------------------------------------
    template <typename T>
    void collectAll(juce::Component& root, std::vector<T*>& out)
    {
        for (auto* c : root.getChildren())
        {
            if (auto* t = dynamic_cast<T*>(c)) out.push_back(t);

            collectAll<T>(*c, out);
        }
    }

    template <typename T>
    T* findFirst(juce::Component& root)
    {
        std::vector<T*> all;
        collectAll<T>(root, all);
        return all.empty() ? nullptr : all.front();
    }

    // stop より下で、いちばん近い祖先の T
    template <typename T>
    T* nearestAncestor(juce::Component* c, juce::Component* stop)
    {
        for (auto* p = c->getParentComponent(); p != nullptr && p != stop; p = p->getParentComponent())
        {
            if (auto* t = dynamic_cast<T*>(p)) return t;
        }

        return nullptr;
    }

    bool isDescendantOf(juce::Component* c, juce::Component* ancestor)
    {
        for (auto* p = c; p != nullptr; p = p->getParentComponent())
        {
            if (p == ancestor) return true;
        }

        return false;
    }

    // editor まで、すべての祖先が見えているか
    bool isShownIn(juce::Component* c, juce::Component* top)
    {
        if (c->getWidth() <= 0 || c->getHeight() <= 0) return false;

        for (auto* p = c; p != nullptr; p = p->getParentComponent())
        {
            // 画面そのものはデスクトップへ出していないので、見えているかを問わない
            if (p == top) return true;
            if (!p->isVisible()) return false;
        }

        return false;
    }

    // ------------------------------------------------------------------
    // 撮る人
    // ------------------------------------------------------------------
    class Shooter
    {
    public:
        Shooter(const Options& o) : opt(o), writer(o.outDir, o.dedupe)
        {
        }

        int run();

    private:
        Options opt;
        Writer writer;

        std::unique_ptr<AudioPlugin2686V> processor;
        std::unique_ptr<juce::AudioProcessorEditor> editorHolder;
        AudioPlugin2686VEditor* editor = nullptr;

        // 鳴らした長さ (サンプル)
        double sampleRate = 48000.0;
        int blockSize = 512;
        double phase = 0.0;
        bool noteOn = false;

        // 撮った区分とパラメーター (抜けを調べるため)
        std::set<juce::Component*> shotComponents;

        // 選択をたどるあいだに出した SHOW / HIDE を戻す手続き
        std::vector<std::function<void()>> choiceUndos;

        AudioPlugin2686VEditor& ed() { return *editor; }

        // ---- 配置 ----
        void relayout()
        {
            ed().handleUpdateNowIfNeeded();
            ed().resized();
        }

        // ---- 撮影 ----
        // editor の中の範囲を、画面に出ているとおりに撮る
        juce::Image shootEditorArea(juce::Rectangle<int> area)
        {
            area = area.getIntersection(ed().getLocalBounds());

            if (area.isEmpty()) return {};

            return ed().createComponentSnapshot(area, true, 1.0f);
        }

        juce::Rectangle<int> areaInEditor(juce::Component& c, juce::Rectangle<int> local)
        {
            return ed().getLocalArea(&c, local);
        }

        // ビューポートに隠れていれば、見えるところまで送る。もとの位置を覚えておいて戻す
        struct ScrollMemo
        {
            std::vector<std::pair<juce::Viewport*, juce::Point<int>>> saved;

            void restore()
            {
                for (auto it = saved.rbegin(); it != saved.rend(); ++it) it->first->setViewPosition(it->second);
                saved.clear();
            }
        };

        // c の中の local を見せる。全部見えるようになれば true
        bool reveal(juce::Component& c, juce::Rectangle<int> local, ScrollMemo& memo)
        {
            for (auto* p = c.getParentComponent(); p != nullptr && p != editor; p = p->getParentComponent())
            {
                auto* vp = dynamic_cast<juce::Viewport*>(p);

                if (vp == nullptr || vp->getViewedComponent() == nullptr) continue;

                auto* viewed = vp->getViewedComponent();
                const auto r = viewed->getLocalArea(&c, local);

                memo.saved.push_back({ vp, vp->getViewPosition() });

                // 左上を合わせる。入りきるなら、なるべく元の位置のまま
                auto pos = vp->getViewPosition();
                const int vw = vp->getMaximumVisibleWidth();
                const int vh = vp->getMaximumVisibleHeight();

                if (r.getX() < pos.x || r.getRight() > pos.x + vw) pos.x = r.getWidth() <= vw ? juce::jmax(0, r.getRight() - vw) : r.getX();
                if (r.getX() < pos.x) pos.x = r.getX();
                if (r.getY() < pos.y || r.getBottom() > pos.y + vh) pos.y = r.getHeight() <= vh ? juce::jmax(0, r.getBottom() - vh) : r.getY();
                if (r.getY() < pos.y) pos.y = r.getY();

                vp->setViewPosition(pos);
            }

            // 見えている範囲で切られていないか
            const auto want = areaInEditor(c, local);
            auto visible = want;

            for (auto* p = c.getParentComponent(); p != nullptr && p != editor; p = p->getParentComponent())
            {
                if (auto* vp = dynamic_cast<juce::Viewport*>(p))
                {
                    const auto shown = areaInEditor(*vp, juce::Rectangle<int>(0, 0, vp->getMaximumVisibleWidth(), vp->getMaximumVisibleHeight()));
                    visible = visible.getIntersection(shown);
                }
            }

            return visible == want;
        }

        // ビューポートに入りきらないものは、親から直に描いて、下にいちばん多い地の色を敷く
        juce::Image shootDetached(juce::Component& c, juce::Rectangle<int> local)
        {
            juce::Colour bg = backgroundNear(c);

            juce::Image img(juce::Image::ARGB, local.getWidth(), local.getHeight(), true);

            {
                juce::Graphics g(img);
                g.fillAll(bg);

                const auto snap = c.createComponentSnapshot(local, true, 1.0f);
                g.drawImageAt(snap, 0, 0);
            }

            return img;
        }

        juce::Colour backgroundNear(juce::Component& c)
        {
            // いちばん近いビューポートの見えている所を撮り、いちばん多い色を地とみなす
            juce::Component* area = nullptr;

            for (auto* p = c.getParentComponent(); p != nullptr && p != editor; p = p->getParentComponent())
            {
                if (dynamic_cast<juce::Viewport*>(p) != nullptr) { area = p; break; }
            }

            if (area == nullptr) return juce::Colours::black;

            const auto img = shootEditorArea(areaInEditor(*area, area->getLocalBounds()));

            if (!img.isValid()) return juce::Colours::black;

            std::map<juce::uint32, int> counts;

            for (int y = 0; y < img.getHeight(); y += 4)
                for (int x = 0; x < img.getWidth(); x += 4)
                    ++counts[img.getPixelAt(x, y).getARGB()];

            juce::uint32 best = 0xff000000;
            int bestCount = -1;

            for (auto& [argb, n] : counts)
            {
                if (n > bestCount) { best = argb; bestCount = n; }
            }

            return juce::Colour(best).withAlpha(1.0f);
        }

        // c の中の local を撮る。隠れていれば送って撮り、入りきらなければ直に描く
        juce::Image shoot(juce::Component& c, juce::Rectangle<int> local)
        {
            if (local.isEmpty()) return {};

            ScrollMemo memo;
            const bool whole = reveal(c, local, memo);

            juce::Image img = whole ? shootEditorArea(areaInEditor(c, local)) : shootDetached(c, local);

            memo.restore();

            return img;
        }

        // nodes はプラグイン名〜パラメーター名 (1 段ずつのディレクトリになる)、
        // conditions は各種条件 (ファイル名にだけ付く)
        void save(const juce::Image& img, const juce::StringArray& nodes, const juce::String& kind,
            const juce::StringArray& conditions = {})
        {
            juce::StringArray all(nodes);
            all.addArray(conditions);

            writer.write(img, joinName(nodes).replace("_", "/"), joinName(all), kind);
        }

        // ---- 名前の部品 ----
        struct Path
        {
            juce::String plugin;
            juce::String pane;
            juce::String group;
            juce::String major;
            juce::String category;
            juce::String paramGroup;
            juce::String param;

            // 各種条件は save() に別に渡す
            juce::StringArray parts() const
            {
                return { plugin, pane, group, major, category, paramGroup, param };
            }
        };

        // ---- 区分 ----
        // 区分の見出しと、開いていれば中身の板を合わせた範囲 (見出しの親の座標)
        static juce::Rectangle<int> categoryArea(GuiCategoryLabel& label)
        {
            auto r = label.getBounds();
            const auto b = label.backdropBounds();

            if (!b.isEmpty()) r = r.getUnion(b);

            return r;
        }

        // 区分の開閉。見出しを押したのと同じ
        void setCategoryOpen(GuiCategoryLabel& label, bool open)
        {
            if (!label.canChangeDetailVisible()) return;
            if (label.isDetailVisible() == open) return;

            if (label.onClick) label.onClick();
            else
            {
                label.setDetailVisible(open);
                relayout();
            }

            relayout();
        }

        // 大区分か。開いた板の中に、ほかの区分の見出しがあれば大区分
        std::vector<GuiCategoryLabel*> childrenOfMajor(GuiCategoryLabel& label, const std::vector<GuiCategoryLabel*>& all)
        {
            std::vector<GuiCategoryLabel*> kids;
            const auto b = label.backdropBounds();

            if (b.isEmpty()) return kids;

            for (auto* other : all)
            {
                if (other == &label || other->getParentComponent() != label.getParentComponent()) continue;
                if (!other->isVisible() || other->isHidden()) continue;

                if (b.contains(other->getBounds().getCentre())) kids.push_back(other);
            }

            return kids;
        }

        // ---- 札 ----
        struct Flag
        {
            juce::RangedAudioParameter* param = nullptr;
            float enabledValue = 1.0f;
            float disabledValue = 0.0f;
        };

        static bool isStopped(juce::Component* c)
        {
            if (auto* t = dynamic_cast<GuiToggleButton*>(c))
            {
                if (t->isDimmed()) return true;
            }

            return !c->isEnabled();
        }

        juce::RangedAudioParameter* paramOf(juce::Component* c)
        {
            const auto id = c->getComponentID();

            if (id.isEmpty()) return nullptr;

            return processor->apvts.getParameter(id);
        }

        // 区分の中の部品 (見出しの親の中で、範囲に中心が入るもの)
        std::vector<juce::Component*> componentsIn(juce::Component& parent, juce::Rectangle<int> areaInParent, const std::vector<juce::Rectangle<int>>& exclude = {})
        {
            std::vector<juce::Component*> all;
            collectAll<juce::Component>(parent, all);

            std::vector<juce::Component*> out;

            for (auto* c : all)
            {
                if (!isShownIn(c, editor)) continue;

                const auto centre = parent.getLocalArea(c, c->getLocalBounds()).getCentre();

                if (!areaInParent.contains(centre)) continue;

                bool skip = false;

                for (const auto& ex : exclude)
                {
                    if (ex.contains(centre)) { skip = true; break; }
                }

                if (!skip) out.push_back(c);
            }

            return out;
        }

        std::optional<Flag> findFlag(GuiCategoryLabel& label)
        {
            auto* parent = label.getParentComponent();

            if (parent == nullptr) return std::nullopt;

            const auto area = categoryArea(label);
            auto comps = componentsIn(*parent, area);

            // 候補: 区分の中に見えているトグル。続けて、隠している札 (表示 / 非表示で
            // 既定では出していないもの) も。隠れている札は Bypass / Enable の名前で拾う。
            // どちらも、切り替えて区分の中の部品が止まる / 戻るものだけを札とみなす
            std::vector<juce::Component*> candidates(comps.begin(), comps.end());

            {
                std::vector<juce::ToggleButton*> hidden;
                collectAll<juce::ToggleButton>(*parent, hidden);

                for (auto* t : hidden)
                {
                    if (t->isVisible()) continue;

                    const auto id = t->getComponentID().toUpperCase();

                    if (id.contains("BYPASS") || id.contains("ENABLE")) candidates.push_back(t);
                }
            }

            for (auto* c : candidates)
            {
                auto* toggle = dynamic_cast<juce::ToggleButton*>(c);

                if (toggle == nullptr) continue;

                auto* p = paramOf(c);

                if (p == nullptr) continue;

                const float before = p->getValue();
                const float other = before >= 0.5f ? 0.0f : 1.0f;

                auto stateOf = [&] {
                    int stopped = 0;

                    for (auto* d : comps)
                    {
                        if (d != c && isStopped(d)) ++stopped;
                    }

                    return stopped;
                };

                const int stoppedBefore = stateOf();

                p->setValueNotifyingHost(other);
                relayout();

                const int stoppedAfter = stateOf();

                if (opt.verbose)
                    std::printf("    札の候補 [%s] %s: 止まる部品 %d -> %d / %d\n", label.getCaption().toRawUTF8(), c->getComponentID().toRawUTF8(),
                        stoppedBefore, stoppedAfter, (int)comps.size());

                p->setValueNotifyingHost(before);
                relayout();

                if (stoppedAfter != stoppedBefore)
                {
                    Flag f;
                    f.param = p;
                    f.enabledValue = stoppedAfter < stoppedBefore ? other : before;
                    f.disabledValue = stoppedAfter < stoppedBefore ? before : other;
                    return f;
                }
            }

            return std::nullopt;
        }

        // ---- パラメーター ----
        juce::String paramLabel(juce::Component* c)
        {
            if (auto* s = dynamic_cast<GuiSlider*>(c); s != nullptr && s->label.getText().isNotEmpty()) return s->label.getText();
            if (auto* b = dynamic_cast<GuiComboBox*>(c); b != nullptr && b->label.getText().isNotEmpty()) return b->label.getText();
            if (auto* t = dynamic_cast<GuiTextEditor*>(c); t != nullptr && t->label.getText().isNotEmpty()) return t->label.getText();
            if (auto* b = dynamic_cast<juce::Button*>(c); b != nullptr && b->getButtonText().isNotEmpty()) return b->getButtonText();

            if (auto* p = paramOf(c)) return p->getName(64);

            return c->getComponentID();
        }

        // 部品と、横 / 上に置いた見出しを合わせた範囲 (c の親の座標)
        juce::Rectangle<int> paramArea(juce::Component* c)
        {
            auto r = c->getBounds();

            juce::Label* label = nullptr;

            if (auto* s = dynamic_cast<GuiSlider*>(c)) label = &s->label;
            else if (auto* b = dynamic_cast<GuiComboBox*>(c)) label = &b->label;
            else if (auto* t = dynamic_cast<GuiTextEditor*>(c)) label = &t->label;

            if (label != nullptr && label->isVisible() && label->getParentComponent() == c->getParentComponent() && !label->getBounds().isEmpty())
            {
                // 見出しが遠く離れているもの (別の列の見出しを流用しているものなど) は合わせない
                if (label->getBounds().getUnion(r).getWidth() <= r.getWidth() + 260 && label->getBounds().getUnion(r).getHeight() <= r.getHeight() + 60)
                    r = r.getUnion(label->getBounds());
            }

            return r;
        }

        bool isParamComponent(juce::Component* c)
        {
            // 見出しは撮らない (部品と一緒に撮る)
            if (dynamic_cast<juce::Label*>(c) != nullptr) return false;

            if (paramOf(c) != nullptr) return true;

            // APVTS に無い設定 (SETTINGS の項目など) も、見出しを持つ部品なら撮る
            if (auto* s = dynamic_cast<GuiSlider*>(c)) return s->label.getText().isNotEmpty();
            if (auto* b = dynamic_cast<GuiComboBox*>(c)) return b->label.getText().isNotEmpty();
            if (auto* t = dynamic_cast<GuiTextEditor*>(c)) return t->label.getText().isNotEmpty();
            if (auto* t = dynamic_cast<GuiToggleButton*>(c)) return t->getButtonText().isNotEmpty();

            return false;
        }

        void shootParams(const std::vector<juce::Component*>& comps, const Path& base, std::set<juce::Component*>& done,
            const std::vector<ColoredGroupComponent*>& paramGroups)
        {
            if (!opt.params) return;

            for (auto* c : comps)
            {
                if (!isParamComponent(c) || done.count(c) != 0) continue;

                done.insert(c);
                shotComponents.insert(c);

                Path path = base;
                path.param = paramLabel(c);

                // パラメーター群の中なら、その名前も付ける
                for (auto* pg : paramGroups)
                {
                    if (isDescendantOf(c, pg)) { path.paramGroup = pg->getText(); break; }
                }

                auto* parent = c->getParentComponent();

                if (parent == nullptr) continue;

                const auto area = paramArea(c).expanded(2).getIntersection(parent->getLocalBounds());

                const bool wasEnabled = c->isEnabled();

                c->setEnabled(true);
                save(shoot(*parent, area), path.parts(), "param", { "enabled" });

                c->setEnabled(false);
                save(shoot(*parent, area), path.parts(), "param", { "disabled" });

                c->setEnabled(wasEnabled);
            }
        }

        void shootParamGroups(const std::vector<ColoredGroupComponent*>& groups, const Path& base, juce::Rectangle<int> limit, juce::Component& limitOwner)
        {
            for (auto* pg : groups)
            {
                if (!isShownIn(pg, editor) || pg->getText().trim().isEmpty()) continue;

                auto* parent = pg->getParentComponent();

                if (parent == nullptr) continue;

                // 区分の中のものだけ
                const auto centre = limitOwner.getLocalArea(pg, pg->getLocalBounds()).getCentre();

                if (!limit.isEmpty() && !limit.contains(centre)) continue;

                Path path = base;
                path.paramGroup = pg->getText();

                const bool wasEnabled = pg->isEnabled();

                pg->setEnabled(true);
                save(shoot(*parent, pg->getBounds()), path.parts(), "paramgroup", { "enabled" });

                pg->setEnabled(false);
                save(shoot(*parent, pg->getBounds()), path.parts(), "paramgroup", { "disabled" });

                pg->setEnabled(wasEnabled);
            }
        }

        // ---- SHOW / HIDE ----
        // 区分の中のまとまりをすべて出す。出したものがあれば、元へ戻す手続きを返す
        std::function<void()> showHiddenParts(GuiCategoryLabel& label)
        {
#if defined(CY_SHOT_HAS_SHOW_HIDE)
            auto* parent = label.getParentComponent();
            std::vector<GuiShowHideButton*> opened;

            // 出すと区分が伸びるので、出すものが無くなるまで繰り返す
            for (bool again = true; again;)
            {
                again = false;

                // 板は末尾の余白を差し引いて閉じるので、いちばん下のボタンは少しはみ出す
                const auto area = categoryArea(label);

                for (auto* c : componentsIn(*parent, area.withBottom(area.getBottom() + 24)))
                {
                    auto* b = dynamic_cast<GuiShowHideButton*>(c);

                    if (b == nullptr || b->isShown()) continue;

                    b->setShown(true);
                    relayout();
                    opened.push_back(b);
                    again = true;
                    break;
                }
            }

            if (opened.empty()) return {};

            return [this, opened] {
                for (auto* b : opened) b->setShown(false);
                relayout();
            };
#else
            juce::ignoreUnused(label);
            return {};
#endif
        }

        // ---- 選択を替えると出るもの ----
        static bool sameLabelParent(GuiCategoryLabel* a, juce::Component* c)
        {
            auto* parent = a->getParentComponent();
            return parent != nullptr && isDescendantOf(c, parent);
        }

        // 枠の名前がまだ無ければ、いちばん外の枠の名前を付ける
        void nameGroup(Path& path, juce::Component* c)
        {
            if (path.group.isNotEmpty()) return;

            for (auto* p = c->getParentComponent(); p != nullptr && p != editor; p = p->getParentComponent())
            {
                if (auto* g = dynamic_cast<ColoredGroupComponent*>(p)) path.group = g->getText();
            }
        }

        // いま見えていて、まだ撮っていない区分・パラメーターを撮る。撮れば true
        bool shootNewlyShown(juce::Component& root, const Path& base)
        {
            std::vector<GuiCategoryLabel*> all;
            collectAll<GuiCategoryLabel>(root, all);

            std::vector<ColoredGroupComponent*> paramGroups;

            if (dynamic_cast<ColoredGroupComponent*>(&root) != nullptr) collectAll<ColoredGroupComponent>(root, paramGroups);

            bool any = false;

            // label を中に持つ、開いた大区分
            auto majorOf = [&](GuiCategoryLabel* label) -> GuiCategoryLabel* {
                for (auto* other : all)
                {
                    if (other == label || other->getParentComponent() != label->getParentComponent() || !isShownIn(other, editor)) continue;
                    if (other->backdropBounds().contains(label->getBounds().getCentre())) return other;
                }

                return nullptr;
            };

            for (auto* label : all)
            {
                if (shotComponents.count(label) != 0 || label->isHidden() || !isShownIn(label, editor)) continue;

                Path path = base;
                nameGroup(path, label);

                if (auto* major = majorOf(label)) path.major = major->getCaption();

                std::set<juce::Component*> done;
                shootCategory(*label, path, all, paramGroups, done);
                any = true;

                // 中の選択もたどれるように、開いたままにする (shootByChoices が終わりに戻す)
                setCategoryOpen(*label, true);

                if (auto undo = showHiddenParts(*label)) choiceUndos.push_back(undo);
            }

            // 撮ってある区分の中に、新しく出たパラメーター
            // 表の行などは、撮っているあいだに作り直されて消えることがある
            std::vector<juce::Component*> found;
            collectAll<juce::Component>(root, found);

            std::vector<juce::Component::SafePointer<juce::Component>> comps(found.begin(), found.end());

            for (auto& safe : comps)
            {
                auto* c = safe.getComponent();

                if (c == nullptr || shotComponents.count(c) != 0 || dynamic_cast<GuiCategoryLabel*>(c) != nullptr) continue;
                if (!isParamComponent(c) || !isShownIn(c, editor)) continue;

                // 中心が入る区分のうち、いちばん小さいもの
                GuiCategoryLabel* owner = nullptr;
                int ownerHeight = 0;

                for (auto* label : all)
                {
                    if (!isShownIn(label, editor) || !sameLabelParent(label, c)) continue;

                    const auto area = categoryArea(*label);

                    if (!area.contains(label->getParentComponent()->getLocalArea(c, c->getLocalBounds()).getCentre())) continue;
                    if (owner != nullptr && area.getHeight() >= ownerHeight) continue;

                    owner = label;
                    ownerHeight = area.getHeight();
                }

                Path path = base;
                nameGroup(path, c);

                if (owner != nullptr)
                {
                    path.category = owner->getCaption();

                    if (auto* major = majorOf(owner)) path.major = major->getCaption();
                }

                std::set<juce::Component*> done;
                shootParams({ c }, path, done, paramGroups);
                any = true;
            }

            return any;
        }

        int countUnshot(juce::Component& root)
        {
            std::vector<juce::Component*> all;
            collectAll<juce::Component>(root, all);

            int n = 0;

            for (auto* c : all)
            {
                if (shotComponents.count(c) == 0 && (dynamic_cast<GuiCategoryLabel*>(c) != nullptr || isParamComponent(c))) ++n;
            }

            return n;
        }

        // 出しているのに、置き場が無くて大きさの無いもの (--verbose のとき)
        void printSqueezed(juce::Component& root, const juce::String& state)
        {
            std::vector<juce::Component*> all;
            collectAll<juce::Component>(root, all);

            for (auto* c : all)
            {
                if (!isParamComponent(c) || !c->isVisible() || !isShownIn(c->getParentComponent(), editor)) continue;
                if (c->getWidth() > 0 && c->getHeight() > 0) continue;

                std::printf("    大きさ無し [%s] %s %s\n", state.toRawUTF8(), paramLabel(c).toRawUTF8(), c->getBounds().toString().toRawUTF8());
            }
        }

        // 選択を 1 つずつ替える。新しく選択が出たら、その中もたどる
        void exploreCombos(juce::Component& root, const Path& base, bool withoutId, std::set<juce::Component*>& visited, int depth)
        {
            std::vector<GuiComboBox*> combos;
            collectAll<GuiComboBox>(root, combos);

            for (auto* combo : combos)
            {
                if (countUnshot(root) == 0) return;
                if (visited.count(combo) != 0 || !isShownIn(combo, editor) || combo->getNumItems() > 128) continue;
                if (!withoutId && paramOf(combo) == nullptr) continue;

                visited.insert(combo);

                const int initial = combo->getSelectedItemIndex();

                for (int item = 0; item < combo->getNumItems(); ++item)
                {
                    if (item == initial) continue;

                    combo->setSelectedItemIndex(item, juce::sendNotificationSync);
                    relayout();

                    if (opt.verbose) printSqueezed(root, combo->label.getText() + " = " + combo->getItemText(item));

                    if (shootNewlyShown(root, base) && depth < 3) exploreCombos(root, base, withoutId, visited, depth + 1);
                }

                combo->setSelectedItemIndex(initial, juce::sendNotificationSync);
                relayout();
            }

            // トグルを切り替えると出るもの
            std::vector<GuiToggleButton*> toggles;
            collectAll<GuiToggleButton>(root, toggles);

            for (auto* toggle : toggles)
            {
                if (countUnshot(root) == 0) return;

                auto* p = paramOf(toggle);

                if (p == nullptr || visited.count(toggle) != 0 || !isShownIn(toggle, editor)) continue;

                visited.insert(toggle);

                const float before = p->getValue();

                p->setValueNotifyingHost(before >= 0.5f ? 0.0f : 1.0f);
                relayout();
                shootNewlyShown(root, base);
                p->setValueNotifyingHost(before);
                relayout();
            }
        }

        // 選択を替えないと出ないものを撮る。終わったら、パラメータと開閉をすべて元へ戻す
        void shootByChoices(juce::Component& root, const Path& base)
        {
            if (!opt.params || countUnshot(root) == 0) return;

            std::vector<std::pair<juce::AudioProcessorParameter*, float>> values;

            for (auto* p : processor->getParameters()) values.push_back({ p, p->getValue() });

            // 区分とまとまりをすべて開く (大区分の中の区分は、大区分を開くと出る)
            std::vector<GuiCategoryLabel*> all;
            collectAll<GuiCategoryLabel>(root, all);

            std::vector<std::pair<GuiCategoryLabel*, bool>> opens;

            for (auto* label : all)
            {
                opens.push_back({ label, label->isDetailVisible() });
                setCategoryOpen(*label, true);
            }

            for (auto* label : all)
            {
                if (!isShownIn(label, editor)) continue;
                if (auto undo = showHiddenParts(*label)) choiceUndos.push_back(undo);
            }

            shootNewlyShown(root, base);

            // カーブの編集だけは、選択がパラメータに束ねられていない
            std::set<juce::Component*> visited;
            exploreCombos(root, base, base.pane == "ADV", visited, 0);

            for (auto& [p, v] : values)
            {
                if (p->getValue() != v) p->setValueNotifyingHost(v);
            }

            for (auto& undo : choiceUndos) undo();

            choiceUndos.clear();

            for (auto it = opens.rbegin(); it != opens.rend(); ++it) setCategoryOpen(*it->first, it->second);

            relayout();
        }

        // 枠をまたいで効くもの (AMP ENV の Register Mode で KEY SCALE に出るものなど) と、
        // 枠の外の部品を撮る。枠をすべて開いてたどり、終わったら畳み直す
        void shootAcrossGroups(juce::Component& paneRoot, const Path& base)
        {
            if (!opt.groups || !opt.params || countUnshot(paneRoot) == 0) return;

            std::vector<ColoredGroupComponent*> groups;
            collectAll<ColoredGroupComponent>(paneRoot, groups);

            std::vector<ColoredGroupComponent*> unfolded;

            auto toggleFold = [this](ColoredGroupComponent* g, bool folded) {
                if (g->onTitleClick) g->onTitleClick();
                else g->setFolded(folded);

                relayout();
            };

            for (auto* g : groups)
            {
                if (g->isGroupHidden() || !g->isFolded()) continue;

                toggleFold(g, false);
                unfolded.push_back(g);
            }

            shootByChoices(paneRoot, base);

            for (auto* g : unfolded) toggleFold(g, true);
        }

        // ---- 区分 1 つ ----
        void shootCategory(GuiCategoryLabel& label, const Path& base, const std::vector<GuiCategoryLabel*>& all,
            const std::vector<ColoredGroupComponent*>& paramGroups, std::set<juce::Component*>& doneParams)
        {
            auto* parent = label.getParentComponent();

            if (parent == nullptr) return;

            shotComponents.insert(&label);

            const bool initialOpen = label.isDetailVisible();

            Path path = base;
            path.category = label.getCaption();

            if (path.category.trim().isEmpty()) path.category = label.getText();

            // 開いて、大区分かを見る
            setCategoryOpen(label, true);

            auto kids = childrenOfMajor(label, all);

            if (!kids.empty())
            {
                // 大区分。中の区分は初期状態のまま撮る
                Path majorPath = base;
                majorPath.major = path.category;

                save(shoot(*parent, categoryArea(label)), majorPath.parts(), "major", { "open" });

                if (label.canChangeDetailVisible())
                {
                    setCategoryOpen(label, false);
                    save(shoot(*parent, categoryArea(label)), majorPath.parts(), "major", { "closed" });
                    setCategoryOpen(label, true);
                }

                kids = childrenOfMajor(label, all);

                for (auto* kid : kids) shootCategory(*kid, majorPath, all, paramGroups, doneParams);

                // 大区分の中で、どの小区分にも入らない部品
                std::vector<juce::Rectangle<int>> exclude;

                for (auto* kid : kids) exclude.push_back(categoryArea(*kid));

                const auto rest = componentsIn(*parent, categoryArea(label), exclude);
                shootParams(rest, majorPath, doneParams, paramGroups);

                setCategoryOpen(label, initialOpen);
                return;
            }

            // 札を探す (開いて、中の部品が見えている状態で)
            auto flag = findFlag(label);

            const float initialFlag = flag ? flag->param->getValue() : 0.0f;

            auto setFlag = [&](float v) {
                if (!flag) return;
                flag->param->setValueNotifyingHost(v);
                relayout();
            };

            for (const bool open : { true, false })
            {
                if (!open && !label.canChangeDetailVisible()) continue;

                setCategoryOpen(label, open);

                const juce::String openName = label.canChangeDetailVisible() ? (open ? "open" : "closed") : juce::String();

                if (flag)
                {
                    setFlag(flag->enabledValue);
                    save(shoot(*parent, categoryArea(label)), path.parts(), "category", { openName, "enabled" });

                    setFlag(flag->disabledValue);
                    save(shoot(*parent, categoryArea(label)), path.parts(), "category", { openName, "disabled" });

                    setFlag(initialFlag);
                }
                else
                {
                    save(shoot(*parent, categoryArea(label)), path.parts(), "category", { openName });
                }
            }

            // 中身: 開いて、札を「有効」にした状態で
            setCategoryOpen(label, true);
            setFlag(flag ? flag->enabledValue : 0.0f);

            // SHOW / HIDE で隠れているまとまりを出す
            const auto undoShown = showHiddenParts(label);

            if (undoShown)
            {
                juce::StringArray conditions{ label.canChangeDetailVisible() ? "open" : "" };

                if (flag) conditions.add("enabled");

                conditions.add("shown");
                save(shoot(*parent, categoryArea(label)), path.parts(), "category", conditions);
            }

            const auto area = categoryArea(label);

            shootParamGroups(paramGroups, path, area, *parent);
            shootParams(componentsIn(*parent, area), path, doneParams, paramGroups);

            if (undoShown) undoShown();

            if (flag) setFlag(initialFlag);

            setCategoryOpen(label, initialOpen);
        }

        // ---- 枠 (グループ) か、枠を持たない根の中を撮る ----
        void shootContainer(juce::Component& root, const Path& base)
        {
            std::vector<GuiCategoryLabel*> all;
            collectAll<GuiCategoryLabel>(root, all);

            std::vector<ColoredGroupComponent*> nested;
            collectAll<ColoredGroupComponent>(root, nested);

            // 根の下の枠のうち、別の枠 (トップの枠) の中にあるものはパラメーター群
            std::vector<ColoredGroupComponent*> paramGroups;

            for (auto* g : nested)
            {
                if (nearestAncestor<ColoredGroupComponent>(g, &root) != nullptr || dynamic_cast<ColoredGroupComponent*>(&root) != nullptr)
                    paramGroups.push_back(g);
            }

            std::set<juce::Component*> doneParams;

            // 見えている区分のうち、大区分の中に無いもの (大区分の中は大区分から撮る)
            std::vector<GuiCategoryLabel*> tops;

            for (auto* label : all)
            {
                if (!isShownIn(label, editor) || label->isHidden()) continue;

                bool insideOther = false;

                for (auto* other : all)
                {
                    if (other == label || other->getParentComponent() != label->getParentComponent()) continue;

                    const auto b = other->backdropBounds();

                    if (!b.isEmpty() && b.contains(label->getBounds().getCentre()) && b.getHeight() > 0)
                    {
                        // other が開いた大区分で、その中に label がある
                        insideOther = true;
                        break;
                    }
                }

                if (!insideOther) tops.push_back(label);
            }

            for (auto* label : tops)
            {
                if (!isShownIn(label, editor)) continue;

                shootCategory(*label, base, all, paramGroups, doneParams);
            }

            // 区分に入らない部品とパラメーター群 (初期状態のまま)
            std::vector<juce::Rectangle<int>> exclude;

            std::vector<juce::Component*> rest;
            std::vector<juce::Component*> allComps;
            collectAll<juce::Component>(root, allComps);

            for (auto* c : allComps)
            {
                if (!isShownIn(c, editor)) continue;

                bool inCategory = false;

                for (auto* label : all)
                {
                    if (!isShownIn(label, editor)) continue;

                    auto* parent = label->getParentComponent();

                    if (parent == nullptr || !isDescendantOf(c, parent)) continue;

                    if (categoryArea(*label).contains(parent->getLocalArea(c, c->getLocalBounds()).getCentre()))
                    {
                        inCategory = true;
                        break;
                    }
                }

                if (!inCategory) rest.push_back(c);
            }

            std::vector<ColoredGroupComponent*> loosePG;

            for (auto* pg : paramGroups)
            {
                if (std::find(rest.begin(), rest.end(), pg) != rest.end()) loosePG.push_back(pg);
            }

            shootParamGroups(loosePG, base, {}, root);
            shootParams(rest, base, doneParams, paramGroups);
        }

        // ---- ペイン (タブの中身 / FX) ----
        void shootPane(juce::Component& paneRoot, const Path& base)
        {
            if (!opt.groups) return;

            // トップの枠
            std::vector<ColoredGroupComponent*> groups;
            collectAll<ColoredGroupComponent>(paneRoot, groups);

            std::vector<ColoredGroupComponent*> tops;

            for (auto* g : groups)
            {
                if (nearestAncestor<ColoredGroupComponent>(g, &paneRoot) == nullptr) tops.push_back(g);
            }

            if (opt.verbose) std::printf("  枠 %d (トップ %d)\n", (int)groups.size(), (int)tops.size());

            for (auto* g : tops)
            {
                if (opt.verbose)
                    std::printf("  枠 [%s] 隠し=%d 畳み=%d 見え=%d %s\n", g->getText().toRawUTF8(), (int)g->isGroupHidden(), (int)g->isFolded(),
                        (int)isShownIn(g, editor), g->getBounds().toString().toRawUTF8());

                if (g->isGroupHidden()) continue;

                const bool wasFolded = g->isFolded();

                if (wasFolded)
                {
                    if (g->onTitleClick) g->onTitleClick();
                    else g->setFolded(false);

                    relayout();
                }

                if (isShownIn(g, editor))
                {
                    Path path = base;
                    path.group = g->getText();

                    if (auto* parent = g->getParentComponent())
                        save(shoot(*parent, g->getBounds()), path.parts(), "group");

                    // スクロールで隠れるぶんがあれば、中身を丸ごと
                    if (auto* sg = dynamic_cast<GuiScrollGroup*>(g))
                    {
                        if (sg->contentCanvas.getHeight() > sg->viewport.getMaximumVisibleHeight() + 1)
                            save(shootDetached(sg->contentCanvas, sg->contentCanvas.getLocalBounds()), path.parts(), "group", { "all" });
                    }

                    shootContainer(*g, path);
                    shootByChoices(*g, path);
                }

                if (wasFolded)
                {
                    if (g->onTitleClick) g->onTitleClick();
                    else g->setFolded(true);

                    relayout();
                }
            }

            // 枠の外にある区分と部品
            if (tops.empty())
            {
                shootContainer(paneRoot, base);
            }
            else
            {
                // 枠の外だけ。枠の中は撮り終えている
                std::vector<GuiCategoryLabel*> outside;
                collectAll<GuiCategoryLabel>(paneRoot, outside);

                bool anyOutside = false;

                for (auto* l : outside)
                {
                    if (nearestAncestor<ColoredGroupComponent>(l, &paneRoot) == nullptr) { anyOutside = true; break; }
                }

                if (anyOutside) shootContainer(paneRoot, base);
            }
        }

        // 撮れなかった区分とパラメーターを控える
        void reportMissing(juce::Component& paneRoot, const juce::String& pane)
        {
            if (!opt.groups || !opt.params) return;

            std::vector<juce::Component*> all;
            collectAll<juce::Component>(paneRoot, all);

            for (auto* c : all)
            {
                if (shotComponents.count(c) != 0) continue;

                auto* label = dynamic_cast<GuiCategoryLabel*>(c);

                if (label == nullptr && !isParamComponent(c)) continue;

                juce::String reason = "other";

                if (label != nullptr && label->isHidden()) reason = "hidden-category";
                else if (!c->isVisible()) reason = "invisible";
                else if (c->getWidth() <= 0 || c->getHeight() <= 0) reason = "no-size";
                else if (!isShownIn(c, editor)) reason = "parent-invisible";

                writer.missing.add(pane + "\t" + (label != nullptr ? "category" : "param") + "\t"
                    + (label != nullptr ? label->getCaption() : paramLabel(c)).replaceCharacters("\t\n", "  ") + "\t" + c->getComponentID() + "\t" + reason);
            }
        }

        // ---- 音 ----
        void prepareAudio()
        {
            processor->setPlayConfigDetails(processor->getTotalNumInputChannels(), 2, sampleRate, blockSize);
            processor->prepareToPlay(sampleRate, blockSize);
        }

        // blocks ぶん鳴らす。音源はノートを押したまま、2686VFX は正弦波を流し込む
        void renderBlocks(int blocks, const std::function<void()>& perBlock = {})
        {
            const int channels = juce::jmax(2, processor->getTotalNumInputChannels(), processor->getTotalNumOutputChannels());

            juce::AudioBuffer<float> buffer(channels, blockSize);

            for (int b = 0; b < blocks; ++b)
            {
                buffer.clear();

                juce::MidiBuffer midi;

                if (!noteOn)
                {
                    midi.addEvent(juce::MidiMessage::noteOn(1, 57, (juce::uint8)110), 0);
                    noteOn = true;
                }

                if (processor->getTotalNumInputChannels() > 0)
                {
                    // 220Hz の正弦波と、少しの倍音
                    for (int i = 0; i < blockSize; ++i)
                    {
                        const double t = phase + i / sampleRate;
                        const float v = (float)(0.5 * std::sin(juce::MathConstants<double>::twoPi * 220.0 * t)
                            + 0.15 * std::sin(juce::MathConstants<double>::twoPi * 660.0 * t));

                        for (int ch = 0; ch < juce::jmin(2, channels); ++ch) buffer.setSample(ch, i, v);
                    }
                }

                phase += blockSize / sampleRate;

                processor->processBlock(buffer, midi);

                if (perBlock) perBlock();
            }
        }

        void stopNotes()
        {
            juce::AudioBuffer<float> buffer(juce::jmax(2, processor->getTotalNumOutputChannels()), blockSize);
            juce::MidiBuffer midi;

            midi.addEvent(juce::MidiMessage::allNotesOff(1), 0);
            buffer.clear();
            processor->processBlock(buffer, midi);

            noteOn = false;
        }

        // ---- 波形プレビュー ----
        juce::TextButton* previewToggle()
        {
            std::vector<juce::TextButton*> buttons;
            collectAll<juce::TextButton>(ed(), buttons);

            for (auto* b : buttons)
            {
                if (b->getParentComponent() != editor) continue;

                const auto text = b->getButtonText();

                if (text == EditorGuiText::Preview::show || text == EditorGuiText::Preview::hide) return b;
            }

            return nullptr;
        }

        void shootPreview()
        {
            if (!opt.preview) return;

            auto* toggle = previewToggle();

            if (toggle == nullptr || !toggle->onClick)
            {
                std::printf("波形プレビューのボタンが見つかりません。撮りません\n");
                return;
            }

            const int widthBefore = ed().getWidth();

            toggle->onClick();
            relayout();

            const int extra = ed().getWidth() - widthBefore;

            auto shootBoth = [&](const juce::String& cond) {
                ed().timerCallback(AudioPlugin2686VEditor::previewTimer);
                relayout();

                save(shootEditorArea(ed().getLocalBounds()), { opt.pluginName }, "whole", { "preview-" + cond });

                if (extra > 0)
                    save(shootEditorArea(ed().getLocalBounds().removeFromRight(extra)), { opt.pluginName, "Preview" }, "preview", { cond });
            };

            shootBoth("silent");

            renderBlocks(40);
            shootBoth("sounding");

            stopNotes();
            renderBlocks(200);

            toggle->onClick();
            relayout();
        }

        // ---- 小さい表示 (ミニプレイヤー・ミニマム) ----
        // 右上のボタンを押すたびに、通常 → ミニプレイヤー → ミニマム → 通常と回る
        void shootSmallViews()
        {
            if (!opt.preview) return;

            juce::TextButton* toggle = nullptr;

            for (auto* c : ed().getChildren())
            {
                if (auto* b = dynamic_cast<juce::TextButton*>(c); b != nullptr && b->getButtonText() == "M" && b->isVisible()) toggle = b;
            }

            if (toggle == nullptr || !toggle->onClick)
            {
                std::printf("小さい表示へ切り替えるボタンが見つかりません。撮りません\n");
                return;
            }

            for (const auto* name : { "MiniPlayer", "Minimum" })
            {
                toggle->onClick();
                ed().resized();
                save(shootEditorArea(ed().getLocalBounds()), { opt.pluginName, name }, "whole");
            }

            toggle->onClick();
            relayout();
        }

        // 2686VFX のキーアサインを「カスタマイズ」にすると出る、対象ごとの鍵盤の一覧
        void shootKeyAssign(juce::Component& paneRoot, juce::Rectangle<int> paneArea, const Path& base)
        {
            std::vector<juce::ComboBox*> combos;
            collectAll<juce::ComboBox>(paneRoot, combos);

            for (auto* c : combos)
            {
                if (c->getComponentID() != "MOD_KEYASSIGN_MODE") continue;

                const int before = c->getSelectedItemIndex();

                c->setSelectedItemIndex(1, juce::sendNotificationSync);
                relayout();
                save(shootEditorArea(paneArea), base.parts(), "pane", { "key-assign-custom" });

                c->setSelectedItemIndex(before, juce::sendNotificationSync);
                relayout();
            }
        }

        // ---- 窓 ----
        void shootWindows()
        {
#if defined(CY_SHOT_HAS_WAVE3D)
            if (!opt.windows) return;

            auto* gen = findFirst<GuiGenWave>(ed());

            if (gen == nullptr) return;

            // ---- 3D 波形表示 ----
            gen->setWave3DOpen(true);

            if (auto* view = gen->wave3D())
            {
                auto modes = std::vector<std::pair<GuiWave3D::Mode, juce::String>>{
                    { GuiWave3D::Mode::wavetable, "wavetable" },
                    { GuiWave3D::Mode::waterfall, "waterfall" },
                    { GuiWave3D::Mode::cycles, "cycles" },
                };

                for (auto& [mode, modeName] : modes)
                {
                    if (mode == GuiWave3D::Mode::wavetable && !view->hasWavetable()) continue;

                    view->setMode(mode);

                    if (mode == GuiWave3D::Mode::wavetable)
                    {
                        // 並べる音源ごと
                        for (int s = 0; s < Wave3DTable::sourceCount; ++s)
                        {
                            const auto source = (Wave3DTable::Source)s;

                            view->setSource(source);

                            if (view->source() != source) continue;

                            view->tick();
                            save(view->createComponentSnapshot(view->getLocalBounds()), { opt.pluginName, "Wave3D", modeName }, "window", { Wave3DTable::name(source) });
                        }

                        continue;
                    }

                    // 無音: 何も鳴らさずに段を送る
                    stopNotes();
                    renderBlocks(GuiWave3D::historyRows * 4, [&] { view->tick(); });
                    save(view->createComponentSnapshot(view->getLocalBounds()), { opt.pluginName, "Wave3D", modeName }, "window", { "silent" });

                    // 鳴っている
                    renderBlocks(GuiWave3D::historyRows * 4, [&] { view->tick(); });
                    save(view->createComponentSnapshot(view->getLocalBounds()), { opt.pluginName, "Wave3D", modeName }, "window", { "sounding" });

                    stopNotes();
                    renderBlocks(200);
                }
            }

            gen->setWave3DOpen(false);
#endif

#if defined(CY_SHOT_HAS_STAGE)
            if (!opt.windows) return;

            auto* launcher = findFirst<GuiGenWave>(ed());

            if (launcher == nullptr) return;

            launcher->setWindowOpen(true);

            if (auto* stage = launcher->stageWave())
            {
                // 作る前 (何も描いていない)
                save(stage->createComponentSnapshot(stage->getLocalBounds()), { opt.pluginName, "Stage" }, "window", { "empty" });

                auto job = StageWaveRender::prepare(*processor, stage->currentOptions());

                if (job != nullptr)
                {
                    const auto result = StageWaveRender::run(*job);

                    if (!result.isEmpty())
                    {
                        stage->finishGenerate(result);

                        // 描き方 (2D・ウォーターフォール・3D オシロ) ごと
                        std::vector<juce::ComboBox*> boxes;
                        collectAll<juce::ComboBox>(*stage, boxes);

                        juce::ComboBox* styleBox = nullptr;

                        for (auto* b : boxes)
                        {
                            if (b->getNumItems() > 0 && b->getItemText(0) == EditorGuiText::Wave3D::styleFlatAmplitude.get()) { styleBox = b; break; }
                        }

                        if (styleBox != nullptr)
                        {
                            const int initial = styleBox->getSelectedId();

                            for (int i = 0; i < styleBox->getNumItems(); ++i)
                            {
                                styleBox->setSelectedId(styleBox->getItemId(i), juce::sendNotificationSync);
                                save(stage->createComponentSnapshot(stage->getLocalBounds()), { opt.pluginName, "Stage" }, "window", { styleBox->getItemText(i) });
                            }

                            styleBox->setSelectedId(initial, juce::sendNotificationSync);
                        }
                        else
                        {
                            save(stage->createComponentSnapshot(stage->getLocalBounds()), { opt.pluginName, "Stage" }, "window", { "generated" });
                        }
                    }
                }
            }

            launcher->setWindowOpen(false);
#endif
        }

        // ---- 選ぶと現れるボタンで開くダイアログ ----
        // アルゴリズム行列の「編集」は、モードを行列にしたときにだけ出る (OP24V だけは初めから出ている)。
        // OP 図 (GuiFmAlgGraph) と並ぶ、APVTS に束ねていない選択 (モード) の値を順に選び、
        // 新しく見えたボタンを押して、画面に重なったダイアログを画面ごと撮る。
        // その値にしたときのペインも撮る
        void shootRevealedDialogs(juce::Component& content, juce::Rectangle<int> paneArea, const juce::String& tabName)
        {
#if defined(CY_SHOT_HAS_ALG_DIALOG)
            if (!opt.windows) return;

            std::vector<GuiFmAlgGraph*> graphs;
            collectAll<GuiFmAlgGraph>(content, graphs);

            std::set<juce::Component*> graphParents;

            for (auto* g : graphs) graphParents.insert(g->getParentComponent());

            // 行列の OP 図は、高さを変えられる枠 (GuiFmAlgGraphView) の中にある。モードの選択はその枠と並ぶ
            std::vector<GuiFmAlgGraphView*> views;
            collectAll<GuiFmAlgGraphView>(content, views);

            for (auto* v : views) graphParents.insert(v->getParentComponent());

            const auto openedDialog = [this]
            {
                GuiFmAlgMatrixDialog* dialog = nullptr;

                for (auto* c : ed().getChildren())
                {
                    if (auto* d = dynamic_cast<GuiFmAlgMatrixDialog*>(c); d != nullptr && d->isVisible()) dialog = d;
                }

                return dialog;
            };

            // モードの選択が無く、行列だけの画面 (OP24V) では、ボタンが初めから見えている。
            // ほかのボタンを押さないよう、行列の OP 図と並ぶ「編集」だけを見る
            for (auto* v : views)
            {
                for (auto* c : v->getParentComponent()->getChildren())
                {
                    auto* b = dynamic_cast<GuiTextButton*>(c);

                    if (b == nullptr || !isShownIn(b, &ed()) || !b->onClick) continue;
                    if (b->getButtonText() != juce::String(juce::CharPointer_UTF8("編集")) && b->getButtonText() != "Edit") continue;

                    b->onClick();

                    if (auto* dialog = openedDialog())
                    {
                        save(shootEditorArea(ed().getLocalBounds()), { opt.pluginName, tabName }, "window", { b->getButtonText() });

                        dialog->close();
                        relayout();
                    }

                    break;
                }
            }

            std::vector<GuiComboBox*> combos;
            collectAll<GuiComboBox>(content, combos);

            for (auto* combo : combos)
            {
                if (combo->getComponentID().isNotEmpty() || graphParents.count(combo->getParentComponent()) == 0) continue;
                if (!isShownIn(combo, &ed())) continue;

                const int initial = combo->getSelectedItemIndex();

                std::vector<GuiTextButton*> buttons;
                collectAll<GuiTextButton>(content, buttons);

                std::set<GuiTextButton*> shownBefore;

                for (auto* b : buttons)
                {
                    if (isShownIn(b, &ed())) shownBefore.insert(b);
                }

                for (int item = 0; item < combo->getNumItems(); ++item)
                {
                    if (item == initial) continue;

                    combo->setSelectedItemIndex(item, juce::sendNotificationSync);
                    relayout();

                    const auto state = combo->label.getText() + "-" + combo->getItemText(item);
                    const auto paneImage = shootEditorArea(paneArea);
                    bool paneSaved = false;

                    for (auto* b : buttons)
                    {
                        if (shownBefore.count(b) != 0 || !isShownIn(b, &ed()) || !b->onClick) continue;

                        b->onClick();

                        auto* dialog = openedDialog();

                        if (dialog == nullptr) continue;

                        if (!paneSaved)
                        {
                            save(paneImage, { opt.pluginName, tabName }, "pane", { state });
                            paneSaved = true;
                        }

                        save(shootEditorArea(ed().getLocalBounds()), { opt.pluginName, tabName }, "window", { state, b->getButtonText() });

                        dialog->close();
                        relayout();
                    }
                }

                combo->setSelectedItemIndex(initial, juce::sendNotificationSync);
                relayout();
            }
#else
            juce::ignoreUnused(content, paneArea, tabName);
#endif
        }
    };

    int Shooter::run()
    {
        I18n::setCurrent(opt.lang == "en" ? I18n::Lang::en : I18n::Lang::ja);

        processor = std::make_unique<AudioPlugin2686V>();

        // 窓の自動生成は止める (撮る側が作る)
        if constexpr (requires(AudioPlugin2686V & p) { p.stageAutoGenerate; }) processor->stageAutoGenerate = false;

        // 設定ファイルから読んだ言語より、引数を優先する
        I18n::setCurrent(opt.lang == "en" ? I18n::Lang::en : I18n::Lang::ja);

        // 簡易表示モードで隠れている区分も撮れるように、切っておく (設定ファイルは書かない)
        if constexpr (requires(AudioPlugin2686V & p) { p.simpleView; }) processor->simpleView = false;

        prepareAudio();

        editorHolder.reset(processor->createEditor());
        editor = dynamic_cast<AudioPlugin2686VEditor*>(editorHolder.get());

        if (editor == nullptr)
        {
            std::fprintf(stderr, "画面を作れませんでした\n");
            return 1;
        }

        EditorTestAccess::materializeAll(ed());
        relayout();

        auto& tabs = EditorTestAccess::tabs(ed());
        const int initialTab = tabs.getCurrentTabIndex();

        // ---- 全体 ----
        if (opt.shard == 0) save(shootEditorArea(ed().getLocalBounds()), { opt.pluginName }, "whole");

        // FX ペイン (タブの横に置いたもの。2686VFX はタブなので無い)
        GuiFx* fxPane = nullptr;

        for (auto* c : ed().getChildren())
        {
            if (auto* fx = dynamic_cast<GuiFx*>(c)) fxPane = fx;
        }

        // ---- タブごとのメインペイン ----
        for (int i = 0; i < tabs.getNumTabs(); ++i)
        {
            const auto tabName = tabs.getTabNames()[i];

            if (i % opt.shards != opt.shard) continue;
            if (!opt.onlyTabs.isEmpty() && !opt.onlyTabs.contains(tabName, true)) continue;

            std::printf("%s: タブ %s\n", opt.pluginName.toRawUTF8(), tabName.toRawUTF8());

            tabs.setCurrentTabIndex(i);
            relayout();

            auto paneArea = tabs.getBounds();

            if (fxPane != nullptr && fxPane->isVisible())
                paneArea = paneArea.withRight(juce::jmin(paneArea.getRight(), fxPane->getX()));

            Path base;
            base.plugin = opt.pluginName;
            base.pane = tabName;

            save(shootEditorArea(paneArea), base.parts(), "pane");

            // タブを開いた画面全体 (マニュアルの各チャンネルの頁の絵)
            save(shootEditorArea(ed().getLocalBounds()), base.parts(), "whole", { "whole" });

            if (auto* content = tabs.getTabContentComponent(i))
            {
                shootPane(*content, base);

                // 簡易表示モードのカスタマイズは、簡易表示モードのときだけ出る
                if constexpr (requires(AudioPlugin2686V & p) { p.simpleView; })
                {
                    if (tabName.equalsIgnoreCase("SETTINGS"))
                    {
                        processor->simpleView = true;
                        relayout();
                        shootByChoices(*content, base);
                        processor->simpleView = false;
                        relayout();
                    }
                }

                // 枠の外の部品 (グラフの切り替えなど) と、枠を持たない頁
                shootAcrossGroups(*content, base);

                reportMissing(*content, tabName);
                shootRevealedDialogs(*content, paneArea, tabName);
                shootKeyAssign(*content, paneArea, base);
            }
        }

        tabs.setCurrentTabIndex(initialTab);
        relayout();

        // ---- FX ペイン ----
        if (opt.shard == 0 && fxPane != nullptr && opt.fxName.isNotEmpty())
        {
            std::printf("%s: FX ペイン\n", opt.pluginName.toRawUTF8());

            Path base;
            base.plugin = opt.fxName;
            base.pane = "FX";

            save(shootEditorArea(fxPane->getBounds()), base.parts(), "pane");
            shootPane(*fxPane, base);
            shootAcrossGroups(*fxPane, base);
            reportMissing(*fxPane, "FX");
        }

        // ---- 波形プレビューと窓 ----
        if (opt.shard == 0)
        {
            std::printf("%s: 波形プレビュー\n", opt.pluginName.toRawUTF8());
            shootPreview();
            shootSmallViews();

            std::printf("%s: 窓\n", opt.pluginName.toRawUTF8());
            shootWindows();
        }

        writer.finish(opt.pluginName);

        editorHolder.reset();
        processor->releaseResources();
        processor.reset();

        return 0;
    }

    void usage()
    {
        std::printf(
            "使い方: Screenshots_<プラグイン> --out <出力先> [--lang ja|en] [--fx-name <名前>]\n"
            "        [--no-params] [--no-groups] [--no-windows] [--no-preview] [--tab <タブ名>]... [--dedupe] [--colors <色設定ファイル | ひな形の名前>] [--shard <何組目> <組の数>]\n");
    }
}

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    Options opt;

    for (int i = 1; i < argc; ++i)
    {
        const juce::String a = juce::String::fromUTF8(argv[i]);
        auto next = [&]() -> juce::String { return i + 1 < argc ? juce::String::fromUTF8(argv[++i]) : juce::String(); };

        if (a == "--out") opt.outDir = juce::File(juce::File::getCurrentWorkingDirectory().getChildFile(next()));
        else if (a == "--lang") opt.lang = next();
        else if (a == "--fx-name") opt.fxName = next();
        else if (a == "--no-params") opt.params = false;
        else if (a == "--no-groups") opt.groups = false;
        else if (a == "--no-windows") opt.windows = false;
        else if (a == "--no-preview") opt.preview = false;
        else if (a == "--tab") opt.onlyTabs.add(next());
        else if (a == "--shard") { opt.shard = next().getIntValue(); opt.shards = juce::jmax(1, next().getIntValue()); }
        else if (a == "--dedupe") opt.dedupe = true;
        else if (a == "--colors")
        {
            // 色設定ファイル、または配色のひな形の名前 (vivid など)
            const auto name = next();
            bool found = false;

            for (const auto& theme : GuiColorTheme::all())
            {
                if (theme.name != name) continue;

                GuiColor::ensureDefaults();
                for (const auto& kv : GuiColor::registry()) GuiColor::setColour(kv.first, GuiColorTheme::colourFor(theme, kv.first, kv.second->defaultColour()));
                found = true;
            }

            if (!found && !GuiColorFile::apply(juce::File::getCurrentWorkingDirectory().getChildFile(name))) { usage(); return 2; }
        }
        else if (a == "--verbose") opt.verbose = true;
        else if (a == "--help" || a == "-h") { usage(); return 0; }
        else { usage(); return 2; }
    }

    if (opt.outDir == juce::File())
    {
        usage();
        return 2;
    }

    Shooter shooter(opt);

    return shooter.run();
}
