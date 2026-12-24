#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""撮ったスクリーンショットを、マニュアルのリポジトリ (2686V-v4-Manual) へ写す。

    python tools/screenshots_to_manual.py                 # out/screenshots を写す
    python tools/screenshots_to_manual.py --dry-run       # 写さずに、何が変わるかだけ出す
    python tools/screenshots_to_manual.py --manual D:\\x\\2686V-v4-Manual

撮るのは tools/screenshots.py (スキル /screenshots)。その出力先
(<出力先>/<プラグイン名>/<ペイン名>/…/*.png) を読む。

写し方は 2 つ:
  1. 全部の画像を、ディレクトリの組みのまま docs/public/ui/shots/ の下へ写す。
     名前が同じファイルがあれば差し替える。こちらから消すことはしない。
  2. マニュアルがすでに使っている画像のうち、対応が決まっているものを差し替える。
     対応は tools/screenshots_manual_map.tsv に「マニュアル側のパス → 撮った画像」で書く。
     画像の一部だけを使うときは、3 列目に切り取る範囲「x,y,幅,高さ」を書く。
     撮った画像を「 + 」でつなぐと、縦に並べて 1 枚にする。
     撮った側が重複で省かれていれば、duplicates.tsv をたどって残した画像を使う。

中身が同じものは書き直さない (日付だけ変わって差分に出ないように)。
マニュアルのリポジトリでコミットはしない。
"""
import argparse
import hashlib
import os
import shutil
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

DEFAULT_MANUAL = r"C:\Users\takehiro\source\repos\2686V-v4-Manual"
SHOTS_SUBDIR = os.path.join("docs", "public", "ui", "shots")
MAP_FILE = os.path.join(ROOT, "tools", "screenshots_manual_map.tsv")


def file_hash(path):
    h = hashlib.sha1()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def read_duplicates(src):
    """省いた画像 → 残した画像 (どちらも出力先からのパス)"""
    dup = {}
    path = os.path.join(src, "duplicates.tsv")
    if os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            for line in f.read().splitlines()[1:]:
                if "\t" in line:
                    a, b = line.split("\t", 1)
                    dup[a] = b
    return dup


def resolve(src, rel, dup):
    """撮った画像の実際の場所。重複で省かれていれば、残したほうを辿る"""
    seen = set()
    while rel not in seen:
        seen.add(rel)
        full = os.path.join(src, rel)
        if os.path.exists(full):
            return full
        if rel in dup:
            rel = dup[rel]
            continue
        break
    return None


def copy_one(src_file, dst_file, dry, stats, key):
    if os.path.exists(dst_file):
        if file_hash(src_file) == file_hash(dst_file):
            stats["same"] += 1
            return
        stats["replaced"] += 1
        stats["replaced_list"].append(key)
    else:
        stats["added"] += 1
    if not dry:
        os.makedirs(os.path.dirname(dst_file), exist_ok=True)
        shutil.copyfile(src_file, dst_file)


def compose(files, crop, cache_dir, dst_rel):
    """切り取り・つなぎ合わせをした画像を作って、その場所を返す。そのままでよければ元の画像"""
    if len(files) == 1 and not crop:
        return files[0]

    from PIL import Image

    images = [Image.open(f).convert("RGB") for f in files]
    if crop:
        x, y, w, h = [int(v) for v in crop.split(",")]
        for im, f in zip(images, files):
            if x < 0 or y < 0 or x + w > im.width or y + h > im.height:
                sys.exit(f"切り取る範囲が画像からはみ出しています: {dst_rel} ({crop}) / {f} {im.size}")
        images = [im.crop((x, y, x + w, y + h)) for im in images]
    if len(images) > 1:
        out = Image.new("RGB", (max(im.width for im in images), sum(im.height for im in images)))
        y = 0
        for im in images:
            out.paste(im, (0, y))
            y += im.height
    else:
        out = images[0]

    path = os.path.join(cache_dir, dst_rel.replace("/", "_"))
    out.save(path, optimize=True)
    return path


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")

    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--src", default=os.path.join(ROOT, "out", "screenshots"), help="撮った画像の置き場")
    ap.add_argument("--manual", default=DEFAULT_MANUAL, help="マニュアルのリポジトリ")
    ap.add_argument("--map", default=MAP_FILE, help="差し替えの対応表")
    ap.add_argument("--no-shots-dir", action="store_true", help="ui/shots へは写さず、対応表のぶんだけ差し替える")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    src = os.path.abspath(args.src)
    manual = os.path.abspath(args.manual)

    if not os.path.isdir(src):
        sys.exit(f"撮った画像がありません: {src} (先に /screenshots で撮る)")
    if not os.path.isdir(os.path.join(manual, "docs", "public")):
        sys.exit(f"マニュアルのリポジトリに見えません: {manual}")

    dup = read_duplicates(src)

    # ---- 1. ui/shots へ ----
    shots = {"added": 0, "replaced": 0, "same": 0, "replaced_list": []}

    if not args.no_shots_dir:
        for base, dirs, files in os.walk(src):
            dirs.sort()
            for name in sorted(files):
                if name.endswith(".png"):
                    full = os.path.join(base, name)
                    rel = os.path.relpath(full, src)
                    copy_one(full, os.path.join(manual, SHOTS_SUBDIR, rel),
                             args.dry_run, shots, rel.replace(os.sep, "/"))

    # ---- 2. 対応表のぶん ----
    mapped = {"added": 0, "replaced": 0, "same": 0, "replaced_list": []}
    missing = []
    cache = tempfile.TemporaryDirectory()
    cache_dir = cache.name

    if os.path.exists(args.map):
        with open(args.map, encoding="utf-8-sig") as f:
            for line in f.read().splitlines():
                line = line.strip()
                if not line or line.startswith("#") or "\t" not in line:
                    continue
                dst_rel, shot_rel, crop = ([x.strip() for x in line.split("\t")] + [""])[:3]
                files = [resolve(src, r.strip(), dup) for r in shot_rel.split(" + ")]
                if None in files:
                    missing.append(f"{dst_rel} ← {shot_rel}")
                    continue
                copy_one(compose(files, crop, cache_dir, dst_rel), os.path.join(manual, dst_rel), args.dry_run, mapped, dst_rel)

    head = "(試しに数えただけで、写していません) " if args.dry_run else ""
    print(f"{head}ui/shots: 追加 {shots['added']} / 差し替え {shots['replaced']} / 同じ中身 {shots['same']}")
    print(f"{head}対応表: 追加 {mapped['added']} / 差し替え {mapped['replaced']} / 同じ中身 {mapped['same']}")
    for k in mapped["replaced_list"]:
        print(f"  差し替え: {k}")
    for m in missing:
        print(f"  撮った画像が無いので飛ばした: {m}")
    print(f"マニュアル: {manual}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
