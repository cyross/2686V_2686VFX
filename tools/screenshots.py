#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""マニュアルに貼るスクリーンショットを、全プラグインぶんまとめて撮る。

    python tools/screenshots.py                     # 13 本すべて (組んでから撮る)
    python tools/screenshots.py 2686V OPNV          # 名前を渡した本だけ
    python tools/screenshots.py --no-build          # 組まずに、ある exe で撮る
    python tools/screenshots.py --lang en           # 英語の画面で撮る
    python tools/screenshots.py --no-params         # パラメーター 1 つずつは撮らない

撮る本体は tools/Screenshots/Screenshots.cpp (的は Screenshots_<プラグイン>)。
画面を作って部品の木をたどり、PNG を書き出す。何を撮るかとファイル名の書式は
そちらの頭に書いてある。

ここでやること:
  1. Screenshots_<プラグイン> を組む (-m:4)
  2. 1 本ずつ走らせ、<出力先>/ へ書かせる。置き場は名前の部品 (プラグイン名〜パラメーター名)
     を 1 段ずつのディレクトリにしたところ (<出力先>/2686V/OPNA/OPNA-Main/ALG/2686V_OPNA_…png)。
     プラグイン名は画面に出る名前なので、2686VOrigin は 86V/ になる。
     FX ペインは 2686VFX 以外で同じなので、2686V で 1 回だけ撮る (Common/FX/Common_FX…)
  3. プラグインをまたいで同じ中身の画像を省く (先に撮った本のものを残す)。
     省いたものは duplicates.tsv に「省いた画像 → 残した画像」(出力先からのパス) で残す
  4. <出力先>.zip にまとめる

出来た画像はリポジトリへ入れない (out/ の下は .gitignore 済み)。
"""
import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import time
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# 撮る順。前にあるものほど、重複を省くときに残る
PLUGINS = ["2686V", "2686VLight", "2686VOrigin", "26V", "OPZX7S", "OP24V", "2686VFX",
           "OPNV", "OPLV", "OPMV", "WTV", "PCMV", "PULSEV"]

# FX ペインを撮る本と、そのファイル名の頭
FX_FROM = "2686V"
FX_NAME = "Common"

VS_CMAKE = r"D:\Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"


def find_cmake(given):
    if given:
        return given
    # 構成に使ったものと同じ (VS 付属) を先に探す。古い cmake だと生成器が合わない
    if os.path.exists(VS_CMAKE):
        return VS_CMAKE
    found = shutil.which("cmake")
    if found:
        return found
    sys.exit("cmake が見つかりません。--cmake で渡してください")


def default_build_dir():
    # worktree の鏡で組んでいるときは out/b、プリセットで組んでいるときはその置き場
    for d in (os.path.join(ROOT, "out", "b"), os.path.join(ROOT, "out", "build", "windows-x64-debug")):
        if os.path.exists(os.path.join(d, "CMakeCache.txt")):
            return d
    sys.exit("ビルドの置き場が見つかりません。--build-dir で渡してください")


def exe_path(build_dir, config, plugin):
    for p in (os.path.join(build_dir, "tools", config, f"Screenshots_{plugin}.exe"),
              os.path.join(build_dir, "tools", f"Screenshots_{plugin}")):
        if os.path.exists(p):
            return p
    return None


def list_pngs(out):
    """出力先からのパス (「/」区切り) の集合"""
    found = set()
    for base, _, files in os.walk(out):
        for name in files:
            if name.endswith(".png"):
                found.add(os.path.relpath(os.path.join(base, name), out).replace(os.sep, "/"))
    return found


def remove_empty_dirs(out):
    for base, _, _ in os.walk(out, topdown=False):
        if base != out and not os.listdir(base):
            os.rmdir(base)


def file_hash(path):
    h = hashlib.sha1()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def main():
    # ファイルや管へ流したときも UTF-8 で出す (既定の cp932 だと撮る exe の出力と混ざって読めない)
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")

    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("plugins", nargs="*", help="撮る本 (省けば全部)")
    ap.add_argument("--out", default=os.path.join(ROOT, "out", "screenshots"), help="出力先")
    ap.add_argument("--build-dir", default=None)
    ap.add_argument("--config", default="Debug")
    ap.add_argument("--cmake", default=None)
    ap.add_argument("--no-build", action="store_true", help="組まずに撮る")
    ap.add_argument("--no-zip", action="store_true")
    ap.add_argument("--keep", action="store_true", help="出力先を消さずに上書きする")
    ap.add_argument("--lang", default="ja", choices=["ja", "en"])
    ap.add_argument("--no-params", action="store_true")
    ap.add_argument("--no-groups", action="store_true")
    ap.add_argument("--no-windows", action="store_true")
    ap.add_argument("--no-preview", action="store_true")
    ap.add_argument("--tab", action="append", default=[], help="撮るタブを絞る (何度でも)")
    args = ap.parse_args()

    plugins = args.plugins or PLUGINS
    unknown = [p for p in plugins if p not in PLUGINS]
    if unknown:
        sys.exit(f"知らない本です: {unknown}")

    # ソースが無い本 (まだ取り込んでいない OP24V など) は飛ばす
    present = [p for p in plugins if os.path.isdir(os.path.join(ROOT, p))]
    for p in plugins:
        if p not in present:
            print(f"{p}: ソースが無いので飛ばします")
    plugins = present

    build_dir = args.build_dir or default_build_dir()
    out = os.path.abspath(args.out)

    # ---- 1. 組む ----
    if not args.no_build:
        cmake = find_cmake(args.cmake)
        targets = [f"Screenshots_{p}" for p in plugins]
        print(f"組みます: {' '.join(targets)}", flush=True)
        cmd = [cmake, "--build", build_dir, "--config", args.config, "--target", *targets, "--", "-m:4"]
        r = subprocess.run(cmd)
        if r.returncode != 0:
            sys.exit("組めませんでした")

    if os.path.exists(out) and not args.keep:
        shutil.rmtree(out)
    os.makedirs(out, exist_ok=True)

    # ---- 2. 撮る ----
    failed = []
    written = []   # 本ごとに、その本が書いた画像 (撮った順)
    for p in plugins:
        exe = exe_path(build_dir, args.config, p)
        if exe is None:
            print(f"{p}: Screenshots_{p} がありません (組んでいない?)")
            failed.append(p)
            continue

        before = list_pngs(out)
        cmd = [exe, "--out", out, "--lang", args.lang]
        if p == FX_FROM:
            cmd += ["--fx-name", FX_NAME]
        for flag in ("params", "groups", "windows", "preview"):
            if getattr(args, f"no_{flag}"):
                cmd.append(f"--no-{flag}")
        for t in args.tab:
            cmd += ["--tab", t]

        start = time.time()
        print(f"{p}: 撮ります", flush=True)
        r = subprocess.run(cmd, cwd=ROOT)
        print(f"{p}: {time.time() - start:.0f} 秒", flush=True)
        if r.returncode != 0:
            print(f"{p}: 終了コード {r.returncode}")
            failed.append(p)
        written.append(sorted(list_pngs(out) - before))

    # ---- 3. 本をまたいだ重複を省く ----
    seen = {}
    dup_lines = []
    total = 0
    # 本の中で省いたもの (撮る exe が duplicates_<プラグイン名>.tsv に、出力先からのパスで書く)
    for name in sorted(os.listdir(out)):
        if name.startswith("duplicates_") and name.endswith(".tsv"):
            with open(os.path.join(out, name), encoding="utf-8") as f:
                for line in f.read().splitlines()[1:]:
                    if "\t" in line:
                        dup_lines.append(line)
    for files in written:
        for rel in files:
            path = os.path.join(out, rel)
            h = file_hash(path)
            if h in seen:
                dup_lines.append(f"{rel}\t{seen[h]}")
                os.remove(path)
            else:
                seen[h] = rel
                total += 1
    remove_empty_dirs(out)

    with open(os.path.join(out, "duplicates.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("skipped\tsame_as\n")
        f.write("\n".join(dup_lines) + "\n")

    print(f"残した画像: {total} 枚 / 同じ中身で省いたもの: {len(dup_lines)} 枚")

    # ---- 4. まとめる ----
    if not args.no_zip:
        zpath = out + ".zip"
        if os.path.exists(zpath):
            os.remove(zpath)
        with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED) as z:
            for base, _, files in os.walk(out):
                for name in files:
                    full = os.path.join(base, name)
                    z.write(full, os.path.relpath(full, os.path.dirname(out)))
        print(f"zip: {zpath} ({os.path.getsize(zpath) / 1e6:.1f} MB)")

    print(f"出力先: {out}")

    if failed:
        print(f"撮れなかった本: {failed}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
