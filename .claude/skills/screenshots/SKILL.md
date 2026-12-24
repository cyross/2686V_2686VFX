---
name: screenshots
description: マニュアルに貼るスクリーンショットを全プラグイン (2686V 系・OPxV・2686VFX・OP24V) の全タブぶん自動で撮り、PNG を zip にまとめて渡す。「スクショを撮って」「マニュアル用の画像を作り直して」「/screenshots」と頼まれたときに使う。
---

# マニュアル用のスクリーンショットを撮る

撮る本体は `tools/Screenshots/Screenshots.cpp` (的は `Screenshots_<プラグイン>`)。
本物のプロセッサと画面を立ち上げ、部品の木をたどって PNG を書き出す。
まとめて組んで回すのは `tools/screenshots.py`。

## 手順

1. ビルドの置き場を確かめる。`out/b` (worktree の鏡) か `out/build/windows-x64-debug`
   (プリセット) に `CMakeCache.txt` があればそれを使う。どちらも無ければ先に構成する。
   worktree ではサブモジュールが空なので、メモリの building-in-a-worktree の手順で `out/m` に鏡を作る。
   `tools/CMakeLists.txt` を足した直後は、一度構成し直す (`cmake -S <src> -B <build>`)。
2. 撮る。時間が掛かるので裏で走らせ、組ごとの「[何組目/全部] 何秒, 何枚」の行で進み具合を伝える。

   ```
   python tools/screenshots.py                 # 13 本すべて
   python tools/screenshots.py 2686V OPNV      # 本を絞る
   python tools/screenshots.py --lang en       # 英語の画面
   python tools/screenshots.py --no-params     # パラメーター 1 つずつは撮らない (速い)
   python tools/screenshots.py --tab OPNA      # タブを絞る
   python tools/screenshots.py --no-build      # 組まずに撮る
   python tools/screenshots.py --dedupe        # 同じ中身の画像は 1 枚だけ残す
   ```

   組むのは `-m:4` (それより上げると PCH のメモリが足りなくなる)。
3. 何枚か開いて中身を確かめる (全体・タブ・区分の開閉・有効 / 無効・波形プレビュー・窓)。
4. 出来た `out/screenshots.zip` を渡す。**画像はリポジトリへコミットしない。**
   マニュアルへ入れるよう頼まれたら、スキル `screenshots-to-manual` へ進む。

## 出力

`out/screenshots/<プラグイン名>/(<ペイン名>/)(<グループ名>/)…/<名前>.png`。名前の書式は

```
[プラグイン名](_[ペイン名])(_[グループ名])(_[大区分名])(_[区分名])(_[パラメーター群名])(_[パラメーター名])(_[各種条件])
```

置き場は、名前の部品のうち各種条件より前 (プラグイン名〜パラメーター名) を 1 段ずつのディレクトリにしたところ。
ファイル名は書式どおりのまま。プラグイン名は画面に出る名前なので、2686VOrigin は `86V/`、FX ペインは `Common/FX/`。

```
out/screenshots/2686V/2686V.png
out/screenshots/2686V/OPNA/2686V_OPNA.png
out/screenshots/2686V/OPNA/OPNA-Main/ALG/2686V_OPNA_OPNA-Main_ALG_open_enabled.png
out/screenshots/Common/FX/Common_FX.png
```

| 何を | 例 | 条件 |
| --- | --- | --- |
| 全体像 (立ち上げたまま) | `2686V.png` | |
| メインペイン (タブごと。ペイン名 = タブ名) | `2686V_OPNA.png` `2686V_ABOUT.png` | |
| タブを開いた画面全体 (タブごと) | `2686V_OPNA_whole.png` | |
| 小さい表示 | `2686V_MiniPlayer.png` `2686V_Minimum.png` | |
| キーアサインをカスタマイズにした 2686VFX の FX ペイン | `2686VFX_FX_key-assign-custom.png` | |
| FX ペイン (2686VFX 以外で共通なので 2686V で 1 回) | `Common_FX.png` | |
| グループ (枠を 1 つずつ開く。中の区分は初期状態) | `2686V_OPNA_PITCH-ENV.png` | 隠れるぶんを丸ごと描いたもの `_all` |
| 大区分 (中の区分は初期状態) | `..._[[AMP-ENV]]_open.png` | `open` / `closed` |
| 区分 | `..._FIX_open_enabled.png` `..._LFO_open_shown.png` | `open` / `closed` × `enabled` / `disabled` (札を持つ区分だけ)。SHOW / HIDE で隠れているまとまりがあれば、すべて出した `shown` も |
| パラメーター群 (枠の中の枠) | | `enabled` / `disabled` |
| パラメーター (部品と見出し) | `..._AMP-ENV_TL_enabled.png` | `enabled` / `disabled` |
| 波形プレビュー | `2686V_Preview_sounding.png` `2686V_preview-silent.png` (全体) | `silent` / `sounding` |
| 窓: 3D 波形表示 | `2686V_Wave3D_waterfall_sounding.png` `2686V_Wave3D_wavetable_WT+.png` | 表示ごと × `silent` / `sounding` |
| 窓: 生成過程プレビュー | `2686V_Stage_empty.png` `2686V_Stage_2D.png` | 描画ごと |
| ダイアログ: アルゴリズムマトリックスの「編集」 | `2686V_OPZX7S_Mode-1-アルゴリズムマトリックス.png` (そのモードのペイン) `..._編集.png` (ダイアログを重ねた画面全体) `OP24V_OP24_編集.png` | OP 図の横のモード選択を順に選び、新しく出たボタンで開く。モードの選択が無い OP24V は、初めから出ている「編集」で開く |

- 名前の中の空白や `/` などは `-` に寄せる。`_` は区切りにだけ使う。同じ名前で中身が違えば `-2` を足す。
- 同じ中身の画像も省かない (どの本・どのタブの区分・パラメーターも名前から引けるように)。
  `--dedupe` を渡したときだけ 1 枚にし、省いたものを `duplicates.tsv` に「省いた名前 → 残した名前」で残す。
- `missing_<本>.tsv` は、画面に部品はあるのに撮れなかった区分・パラメーター。撮り終えたら必ず見る。
  使われていない部品 (どの設定でも出ないもの) だけが残るのが正しい。増えていたら道具を直す。
- 出力先に `manifest_<本>.tsv` (書いた画像と種類・大きさ) がある。

## 仕組み (直すときに)

- 「グループ」は `ColoredGroupComponent` のうちほかの枠に入っていないもの、「パラメーター群」は枠の中の枠、
  「区分」は `GuiCategoryLabel`。大区分は、開いた板の中にほかの区分の見出しがあるもので見分ける。
- 区分の札 (Bypass / Enable) は表を持たない。区分の中のトグル (と、表示 / 非表示で隠している
  `BYPASS` / `ENABLE` の名のトグル) を 1 つずつ切り替え、区分の中の部品が止まる / 戻るものを札とみなす。
  札が無い区分は開閉だけを撮る。
- 初めは隠れているもの: SHOW / HIDE のボタン (`GuiShowHideButton`) は区分ごとにすべて出して撮る。選択 (波形の種類など) や
  トグルを替えないと出ない区分・パラメーターは、1 つずつ替えて新しく出たものを撮り、終わったら戻す (`shootByChoices`)。
- 速くするため、タブを何組かに分けて並べて走らせる (`--jobs`、組の数は `SHARDS`)。
- パラメーターは、コンポーネント ID が APVTS のパラメータ ID になっている部品。無効は `setEnabled(false)` で撮る。
- 画面はデスクトップへ出さず、メッセージの配送も回さない。そのため 2686VFX のスタンドアロンが
  出す「ミュートします」の知らせや、初回の問い合わせは写らない。窓 (3D・生成過程) だけは
  一瞬デスクトップに出る。
- 設定 (色・壁紙・表示 / 非表示) はドキュメントの下のプラグインの設定ファイルをそのまま読む。
  初期状態で撮りたいときは、その設定を既定に戻してから撮る。
- 音は 48kHz / 512 で、ノート A3 (57) を押したまま鳴らす。2686VFX は 220Hz + 660Hz の正弦波を流し込む。
