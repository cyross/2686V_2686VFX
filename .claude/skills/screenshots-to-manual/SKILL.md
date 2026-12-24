---
name: screenshots-to-manual
description: /screenshots で撮ったスクリーンショットを、マニュアルのリポジトリ (C:\Users\takehiro\source\repos\2686V-v4-Manual) の docs/public/ui へ写す。名前が同じファイルは差し替える。「スクショをマニュアルに反映して」「/screenshots-to-manual」と頼まれたときに使う。
---

# 撮ったスクリーンショットをマニュアルへ写す

写すのは `tools/screenshots_to_manual.py`。読むのは `out/screenshots/` (スキル `screenshots` の出力)。

## 手順

1. `out/screenshots/` があるかを見る。無ければ (または古ければ) 先にスキル `screenshots` で撮る。
2. マニュアルのリポジトリの状態を見る (`git -C <マニュアル> status --short`)。
   作業中の変更があれば、写す前にユーザーへ伝える。
3. まず数えるだけ流して、何が増える / 差し替わるかを見る。

   ```
   python tools/screenshots_to_manual.py --dry-run
   ```

4. 写す。

   ```
   python tools/screenshots_to_manual.py
   python tools/screenshots_to_manual.py --manual <マニュアルの場所>   # 置き場が違うとき
   python tools/screenshots_to_manual.py --no-shots-dir                 # 対応表のぶんだけ
   ```

5. 増えた数・差し替えた数と、差し替えたマニュアル側のファイルを報告する。
   **マニュアルのリポジトリでコミット・プッシュはしない** (頼まれたときだけ)。

## 写し方

- 全部の画像を、ディレクトリの組みのまま `docs/public/ui/shots/<プラグイン名>/…/<名前>.png` へ写す。名前が同じファイルがあれば差し替える。
  こちらから消すことはしない (前に撮って今回は撮らなかったものは残る)。
- マニュアルがすでにページで使っている画像 (`ui/plugin/` など) は、`tools/screenshots_manual_map.tsv` に
  対応が書いてあるものだけ差し替える。書式は「マニュアル側のパス<TAB>撮った画像 (出力先からのパス。`<プラグイン名>/…/<名前>.png`)」。
  撮った側が同じ中身で省かれていれば `duplicates.tsv` を辿って残したほうを使う。
- 対応表の 3 列目に「x,y,幅,高さ」を書くと、その範囲だけを切り取って使う。撮った画像を「 + 」でつなぐと、
  縦に並べて 1 枚にする。ページが使っている画像 (`ui/plugin/` `ui/channel/` `ui/about/` `ui/fx/` `ui/parts/`) は
  すべて対応表に入れてある。画面の並びを変えたら、切り取る範囲がずれていないかを写したあとに目で見る。
- ページの `<img>` に `width` / `height` を書いている画像は、大きさが変わったらページ側も直す。
- ページが使う画像だけを差し替えるときは `--no-shots-dir` を付ける。
- 中身が同じものは書き直さない (差分に出さない)。
