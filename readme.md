# レトロ音源風VST「2686V」v4.5.0 README

(C)2026 CYROSS

## 1. はじめに

「2686V」(以降、合わせて「本ソフト」と表記します)は、レトロ音源(FM/SSG/ADPCM等)風の音を出すプラグイン集「2686V」ファミリーを提供します。

「2686V」ファミリーは、以下のプラグインで構成されています。

- **2686V**: ぼくのかんがえたさいきょうのレトロ音源VSTプラグイン。全部入り。
- **2686VLight**: 2686Vの軽量版
- **26V**: 2686V Lightの構成を「26」に近づけたもの
- **86V**: 2686V Lightの構成を「86」に近づけたもの
- **OPNV**: 2686V から OPN系チャンネルを抜き出したプラグイン
- **OPLV**: 2686V から OPL系チャンネルを抜き出したプラグイン
- **OPMV**: 2686V から OPM系チャンネルを抜き出したプラグイン
- **OPZX7SV**: モダンFM音源オペレータ的位置のプラグイン
- **OP24V**: 24オペレータの独自FM音源「OP24」のプラグイン(v4.5.0～)
- **PULSEV**: 2686Vから矩形系チャンネル(SSG,BEEP)を抜き出したプラグイン
- **WTV**: 2686Vから波形メモリ系チャンネル(WT/WT2/WT+)を抜き出したプラグイン
- **PCMV**: 2686VからPCM系チャンネル(RHYTHM/ADPCM/ADPCM+)を抜き出したプラグイン
- **2686VFX**: 2686Vから派生したエフェクトプラグイン

## 2. 目的

DAW上で、「26」と「86」を再現したような曲を作りたかったけど眼鏡にかなうものがなかったので、プラグインを作ろう…としたはずだったが…

※v3.0.0で当初の目的を達成しました。

## 3. 概要

### 3-0. 更新履歴

同一ディレクトリの [release.md](release.md) をご参照下さい。

### 3-1. 全体

※太字はv3.0.0からの新規・拡張

- 2686V:
  - ぼくのかんがえたさいきょうのレトロ音源VSTプラグイン
  - 当方の技術スタックでは100%再現するのは不可能だったため、不可能なら不可能なりに色々な音源風に聞こえるプラグインを作成した
  - また、目的は「曲を作ること」だったため、開発当初はコードはほぼ `Gemini3` による実装で執り行った。
    - **さらなる作業の効率向上のため、現在は `Claude Code` を使用**
- **2686VLight**:
  - 2686Vの軽量版
  - 2686Vからカーブ編集モードを省いて負荷を下げたもの
- **26V**:
  - 2686V Lightの構成を「26」に近づけたもの
    - チャンネルはOPN、SSGのみ
- **86V**:
  - 2686V Lightの構成を「86」に近づけたもの
    - チャンネルはOPNA、SSG、RHYTHM、PCMのみ
    - 「ADPCM」のチャンネル名を「PCM」に変更、初期の音質を「4-bit PCM」に変更
    - RHYTHMチャンネルのパッド数を6に変更
      - パラメータファイルの互換を維持
- **OPNV**:
  - 2686V から OPN系チャンネルを抜き出したプラグイン
  - OPNAとOPNを搭載
  - カーブ編集モードとの切り替え可能
- **OPLV**:
  - 2686V から OPL系チャンネルを抜き出したプラグイン
  - OPLとOPL3を搭載
  - カーブ編集モードとの切り替え可能
- **OPMV**:
  - 2686V から OPM系チャンネルを抜き出したプラグイン
  - OPMを搭載
  - カーブ編集モードとの切り替え可能
- **OPZX7SV**:
  - モダンFM音源オペレータ的位置のプラグイン
  - 2686VからOPZX7Sチャンネルとカーブ編集モードを抜き出した形で負荷を下げたもの
  - 標準でカーブ編集モード対応(従来の線形モードをオミット)
- **OP24V**:
  - OPZX7SVを元にした、24オペレータの独自FM音源「OP24」のプラグイン(v4.5.0～)
  - OP24を搭載
  - アルゴリズムは24×24のマトリックスで組む
  - ※非常に処理が重くなるため、できればNVIDIA系GPUとの併用を奨励いたします
- **PULSEV**:
  - 2686Vから矩形系チャンネル(SSG,BEEP)を抜き出したプラグイン
  - SSGとBEEPを搭載
  - カーブ編集モードとの切り替え可能
- **WTV**:
  - 2686Vから波形メモリ系チャンネル(WT/WT2/WT+)を抜き出したプラグイン
  - WT、WT2とWT+を搭載
  - カーブ編集モードとの切り替え可能
- **PCMV**:
  - 2686VからPCM系チャンネル(ADPCM/PCM)を抜き出したプラグイン
  - RHYTHM、ADPCMとADPCM+を搭載
  - カーブ編集モードとの切り替え可能
- **2686VFX**:
  - 2686Vから派生したエフェクトプラグイン
  - 2686Vで使用していたエフェクトや変調をDAWのインストゥルメント・オーディオに使用可能
  - v2.x.xではオミットしていたが、v3.0.0へ変更するタイミングで復活
  - 2686VのFXペインをメインエフェクトとして搭載
    - UIもそれに合わせて調整
  - 2686VFXのみのFX、「PCMビットクラッシャー」を搭載
    - PCM系チャンネルの「QUALITY」をエフェクトとして活用
    - BITに関しては一部のみ利用可能
  - FXのかかり順変更はFX(PCMビットクラッシャー含む)のみ対応
  - 更に、2686Vの音源部分で採用していた以下の変調を追加
    - AMP ENV
      - SSG等で使用しているものがベース
    - SSG HW AMP ENV
      - SSG等で使用しているものがベース
    - SSG HW PITCH ENV
      - SSG等で使用しているものがベース
    - SSG SW AMP ENV11
      - SSG等で使用しているものがベース
    - PITCH ENV
      - SSG等で使用しているものがベース
    - SSG SW PITCH ENV11
      - SSG等で使用しているものがベース
    - WT PITCH MOD
      - WT/WT2/WT+等で使用しているものがベース
    - WT AMP MOD
      - WT/WT2/WT+等で使用しているものがベース
    - LFO
      - OPZX7Sで使用しているものがベース
    - MUL/DET
      - OPZX7Sで使用しているものがベース
      - 簡易版
    - UNISON/HARMONY
      - 音源チャンネルで使用しているものがベース
      - 簡易版
    - ※MIDI入力によるON/OFF切り替え
    - ※変調ごとに動かすキーを割り当て可能(v3.6.0～)
    - ※UIもFXグループ準拠に
    - ※バイパスは、各変調の他にメイングループでの一括設定が可能
  - 各FX・変調はのグループは横一列に並んでおり、スクロールバーで表示を切り替える形式

## 4. 特徴

同一ディレクトリの [features.md](features.md) をご参照下さい。

### 4-1. 処理の重さに関するご注意(v4.5.0～)

- CPUスレッド別に生成(OP24Vは「CPUスレッド数」)
  - PCのCPUに空きがあるときに効果があります
  - ほかのソフトなどでCPUがほぼ使い切られているときは、分けることでかえって音が途切れやすくなることがあります。オーディオのバッファーサイズが小さい(128サンプルなど)ほど起きやすくなります
  - 途切れるときは、バッファーサイズを大きくするか、スレッド数を減らすか、設定を切ってください
- PCMの音色モード
  - 端折り方が「圧縮(平均値)」から下の5つのときは、鳴らす波形を前もって作っておきます
  - 次のときは鍵を押したときに波形を作るため、音が途切れることがあります。素材が長いほど、また音色モードのオペレーターが多いほど起きやすくなります
    - 素材や設定を変えた直後
    - PARAM ENVやオートメーションなどで、P.OFFSET・P.RATIOを動かしているとき

## 5. 対象OS

- Windows11(x64/ARM64) 以上
  - ARM64 版は動作未確認

### 5-1. Linux版について

- しばらく配布休止します
  - ただし、ビルド設定をご用意しております

### 5-2. Mac版について

- …ごめんなさい!
  - 少量の修正で、MacOS 上の `clang++` でビルドできたというご報告を頂いております
  - 1.2.0 では、拝領したパッチを盛り込みました。
  - **ビルド設定をご用意しております(動作未確認)**

## 6. プラグイン規格・バージョン

- VST3(3.8)

## 7. 動作確認済みDAW

- Steinberg Cubase Pro 15 (Windows)
- Image-Line FL Studio 2025 V25.2.4 (Windows)
- Ableton Live 12 Lite (Windows)
- Bandlab Cakewalk Sonar (Windows)

## 8. 構成

- 本プラグインは、以下のファイルで構成されています。

※各プリセット・パラメータファイルは多数のため、内包しているファイル名の一覧は省略

```plaintext
- Windows
  - x86-64
    - VST3
      - 2686V.vst3 : シンセプラグイン「2686V」
      - 2686VLight.vst3 : シンセプラグイン「2686VLight」
      - 26V.vst3 : シンセプラグイン「26V」
      - 86V.vst3 : シンセプラグイン「86V」
      - OPNV.vst3 : シンセプラグイン「OPNV」
      - OPLV.vst3 : シンセプラグイン「OPLV」
      - OPMV.vst3 : シンセプラグイン「OPMV」
      - OPZX7SV.vst3 : シンセプラグイン「OPZX7SV」
      - PULSEV.vst3 : シンセプラグイン「PULSEV」
      - WTV.vst3 : シンセプラグイン「WTV」
      - PCMV.vst3 : シンセプラグイン「PCMV」
      - 2686VFX.vst3 : エフェクトプラグイン「2686VFX」
    - Standalone
      - 2686V.exe : 2686V のスタンドアロンプログラム
      - 2686VLight.exe : 2686VLight のスタンドアロンプログラム
      - 26V.exe : 26V のスタンドアロンプログラム
      - 86V.exe : 86V のスタンドアロンプログラム
      - OPNV.exe : OPNV のスタンドアロンプログラム
      - OPLV.exe : OPLV のスタンドアロンプログラム
      - OPMV.exe : OPMV のスタンドアロンプログラム
      - OPZX7SV.exe : OPZX7SV のスタンドアロンプログラム
      - PULSEV.exe : PULSEV のスタンドアロンプログラム
      - WTV.exe : WTV のスタンドアロンプログラム
      - PCMV.exe : PCMV のスタンドアロンプログラム
      - 2686VFX.exe : 2686VFX のスタンドアロンプログラム
  - ARM64
    - VST3
      - 2686V.vst3 : シンセプラグイン「2686V」
      - 2686VLight.vst3 : シンセプラグイン「2686VLight」
      - 26V.vst3 : シンセプラグイン「26V」
      - 86V.vst3 : シンセプラグイン「86V」
      - OPNV.vst3 : シンセプラグイン「OPNV」
      - OPLV.vst3 : シンセプラグイン「OPLV」
      - OPMV.vst3 : シンセプラグイン「OPMV」
      - OPZX7SV.vst3 : シンセプラグイン「OPZX7SV」
      - PULSEV.vst3 : シンセプラグイン「PULSEV」
      - WTV.vst3 : シンセプラグイン「WTV」
      - PCMV.vst3 : シンセプラグイン「PCMV」
      - 2686VFX.vst3 : エフェクトプラグイン「2686VFX」
    - Standalone
      - 2686V.exe : 2686V のスタンドアロンプログラム
      - 2686VLight.exe : 2686VLight のスタンドアロンプログラム
      - 26V.exe : 26V のスタンドアロンプログラム
      - 86V.exe : 86V のスタンドアロンプログラム
      - OPNV.exe : OPNV のスタンドアロンプログラム
      - OPLV.exe : OPLV のスタンドアロンプログラム
      - OPMV.exe : OPMV のスタンドアロンプログラム
      - OPZX7SV.exe : OPZX7SV のスタンドアロンプログラム
      - PULSEV.exe : PULSEV のスタンドアロンプログラム
      - WTV.exe : WTV のスタンドアロンプログラム
      - PCMV.exe : PCMV のスタンドアロンプログラム
      - 2686VFX.exe : 2686VFX のスタンドアロンプログラム
- Readme.md : 簡易ドキュメント
- Readme.en.md : 簡易ドキュメント(英語版)
- COPYING.txt : GPLv3ライセンス条項
- [Dir]Assets : アセットファイルフォルダ
  - [Dir]2686V
    - [Dir]Presets                 : 2686V用プリセットファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]OPLL Roms             : OPLLのROMプリセット音色(ご利用に関しては、必ず「"OPLL Roms" フォルダ内のプリセットに関して」をご確認ください！)
      - [Dir]SSG Drums             : "SSG RHYTHM Sample.xml" で使用するドラムサンプルファイルのもとになったプリセットファイル群
      - [Dir]WT Samples            : 波形メモリの参考用プリセットファイル群
      - SSG RHYTHM Sample.xml      : リズム音源サンプル用のプリセット
      - Tekitou PSG.xml            : 適当に作った、参考用PSGプリセット
      - M-M-Pro                    : 某野球ゲーム音声合成のリズム音源・ADPCM(DPCM品質)チャンネル用プリセット
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
    - [Dir]2686VLPresets           : 2686VLight用プリセットファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
    - [Dir]26VPresets              : 26V用プリセットファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
    - [Dir]2686VOPresets           : 86V用プリセットファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
    - [Dir]OPZX7Presets            : OPZX7SV用プリセットファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
    - [Dir]OPNVPresets             : OPNV用プリセットファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
    - [Dir]OPLVPresets             : OPLV用プリセットファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
    - [Dir]OPMVPresets             : OPMV用プリセットファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
    - [Dir]WTVPresets              : WTV用プリセットファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
    - [Dir]PCMVPresets             : PCMV用プリセットファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
    - [Dir]PULSEVPresets           : PULSEV用プリセットファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
    - [Dir]Resources               : リソースファイル(**フォルダ名や中のファイルは絶対に変更・編集・削除しないでください！**)
    - [Dir]Samples                 : 初期サンプル(音声)ファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]M-Pro                 : 某野球ゲーム音声合成(feat.某バーチャルシンガー)
      - Noise Close HiHat.wav      : "SSG RHYTHM Sample.xml" で使用するドラムサンプルファイル
      - Noise Open HiHat.wav       : "SSG RHYTHM Sample.xml" で使用するドラムサンプルファイル
      - Noise Snare.wav            : "SSG RHYTHM Sample.xml" で使用するドラムサンプルファイル
      - SSG Cymbal.wav             : "SSG RHYTHM Sample.xml" で使用するドラムサンプルファイル
      - SSG Kick.wav               : "SSG RHYTHM Sample.xml" で使用するドラムサンプルファイル
      - SSG Perc.wav               : "SSG RHYTHM Sample.xml" で使用するドラムサンプルファイル
    - [Dir]AmpEnvParams            : グローバルAmp Env用パラメータファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
    - [Dir]ChannelParams           : 各チャンネルのパラメータファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
    - [Dir]CustomizeColorSettings  : 色情報のカスタマイズファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
    - [Dir]DetuneParams            : MUL/DET用パラメータファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
    - [Dir]FxOrders                : エフェクトの順番を保存するファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
    - [Dir]FxParams                : エフェクトのパラメータを保存するファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
    - [Dir]LfoParams               : LFOのパラメータを保存するファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCC3               : Claude Code に作ってもらったファイルフォルダ(v3.3.0～)
    - [Dir]PcmPlayParams           : PCMファイルの再生位置などを指定するパラメータファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
    - [Dir]PitchEnvParams          : ピッチエンベロープ用のパラメータファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
        - [Dir]PitchEnv            : 従来のピッチエンベロープ用のパラメータファイルフォルダ
        - [Dir]SsgSwPenv11         : SSG SW Pitch ENV11 用。v4.0.0 から [256] の形 (.ssgSwPEnv256) に置き換え
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
        - [Dir]SsgSwPEnv256        : SSG SW PITCH ENV[256] 用 (Arp / Vibrato / Trill / Se / Bend) (-ch はチャンネルの頭、-op はオペレーター・パッド向け。ON/OFF の向きが逆のため)
        - [Dir]TapPitch            : TAP PITCH SEQUENCER 用
    - [Dir]QualityParams           : 音質用のパラメータファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
    - [Dir]SsgHwEnvParams          : SSG HW AMP ENV / SSG HW PITCH ENV用のパラメータファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCC3               : Claude Code に作ってもらったファイルフォルダ(v3.3.0～)
    - [Dir]SsgSwEnvParams          : SSG SW AMP ENV[256] などの段のエンベロープと TAP AMP SEQUENCER 用のパラメータファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
        - [Dir]SsgSwEnv            : 従来の 6 段の SSG SW AMP ENV 用。v4.0.0 から [256] の形 (.ssgSwEnv256) に置き換え
        - [Dir]SsgSwEnv11          : SSG SW AMP ENV(11) 用。v4.0.0 から [256] の形 (.ssgSwEnv256) に置き換え
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCCv4              : Claude Code に作ってもらったファイルフォルダ(v4.0.0～。v4.0.0 の機能を使った版)
        - [Dir]SsgSwEnv256         : SSG SW AMP ENV[256] 用 (Amp: エコー・FC 風の減衰・ゲート・トレモロなど) (-ch はチャンネルの頭、-op はオペレーター・パッド向け。ON/OFF の向きが逆のため)
        - [Dir]DutyEnv             : DUTY RATIO ENVELOPE 用
        - [Dir]PeakEnv             : PEAK RATIO ENVELOPE 用
        - [Dir]TlEnv               : TL ENV 用 (-tl127 は OPNA / OPN / OPM、-tl63 は OPL / OPL3 / OPZX7S 向け)。v4.3.0 からはオペレーターの PARAM ENV[256] (TARGET が TL) として読み込む
        - [Dir]AlgEnv              : ALG ENV 用 (-alg8 は ALG が 8 つの音源、-alg2 は OPL 向け)
        - [Dir]TapAmp              : TAP AMP SEQUENCER 用
    - [Dir]CurveParams             : カーブ編集用のパラメータファイルフォルダ(カーブ編集を持つプラグインのみ)
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
    - [Dir]ToneNoiseParams         : Tone/Noiseミックスなどのパラメータファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
    - [Dir]UnisonParams            : UNISON/HARMONY用のパラメータファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
    - [Dir]Wavetables              : 波形ファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
        - [Dir]wt                  : .wt ファイル群
        - [Dir]wt2                 : .wt2 ファイル群
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
    - [Dir]WtModParams             : WT PITCH MOD / WT AMP MOD で使用できるパラメータファイルフォルダ
      - [Dir]fromCC                : Claude Code に作ってもらったファイルフォルダ
      - [Dir]fromCC2               : Claude Code に作ってもらったファイルフォルダ(v3.2.0～)
      - [Dir]fromCC3               : Claude Code に作ってもらったファイルフォルダ(v3.3.0～)
    - sample_bg.png                : サンプル用壁紙
    - sample_bg01.png              : サンプル用壁紙(sample_bg.pngと同じ)
    - sample_bg02.png              : サンプル用壁紙(Adobe Fireflyで編集した壁紙)
    - sample_bg03.png              : サンプル用壁紙(Adobe Fireflyで生成した壁紙)
    - sample_bg04.png              : サンプル用壁紙(Adobe Fireflyで生成した壁紙)
    - sample_bg05.png              : サンプル用壁紙(Adobe Fireflyで編集した壁紙)
    - sample_bg06.png              : サンプル用壁紙(旧マニュアルの壁紙機能を解説した画像を流用)
```

### 8-1. 添付のプリセットファイルについて

- `OPLL Roms` フォルダ内プリセット以外の添付のプリセットファイルは、全て **無断転載厳禁** でお願いいたします(作品へのご利用・改変は自由です)。

#### 8-1-1. `OPLL Roms` フォルダ内のプリセットに関して

- `OPLL Roms` フォルダ内のプリセットに関しましては、Plogue の David 氏が GitHub 上で公開されている [Copyright free OPLL(x) ROM patches](https://github.com/plgDavid/misc/wiki/Copyright-free-OPLL(x)-ROM-patches) のパッチデータを参考にしています。
- これらのパッチデータは、`CC BY-SA` の元で公開されていますので、これらのプリセットにつきまては、`CC BY-SA 4.0` の下で再配布・再利用が可能です。
  - [CC-BY SA 4.0 (English)](https://creativecommons.org/licenses/by-sa/4.0/deed.en)
  - [CC-BY SA 4.0 (日本語)](https://creativecommons.org/licenses/by-sa/4.0/deed.ja)

#### 8-1-2. Claude Code が作成したプリセットに関して

- Claude Code生成のプリセットについて、学習の結果によってどこかの音にそっくりという指摘があるかと存じます。こちらに関しましては、事前に「配布用」ということを明示しており、その上でClaude Codeが一生懸命考えたことによる成果であり、単に偶然の産物です。そのため、こちらでは全く責任を負いませんのでご了承をお願いいたします。
- なお、生成結果によっては、タイトルと実際の音色が乖離している場合もございます。こちらも同様に偶然の産物ですのでご了承頂けたら幸いです。まぁ、ご愛嬌ということで。

### 8-2. 添付のサンプルファイルについて

- 添付のサンプルファイルは、全て **無断転載厳禁** でお願いいたします(作品へのご利用・改変は自由です)。

### 8-3. 添付プリセット・サンプルのご利用について

- 添付プリセット・サンプル(特に明記されているもの以外)のご利用に関して、著者への事前申請や著作権表記は必要ございませんが、**一度ご連絡をいただくと著者が喜びます**ので、是非ご連絡のほど、よろしくお願いいたします。

## 9. インストール方法

- アーカイブファイルを展開すると、「構成」で示したファイルが作成されますので、以下のように操作します。

### 9-1. *.vst3

- VST3フォルダ内にコピーします
  - Windows(x64)の場合、VST3フォルダは大体以下の場所にあります
    - `C:\Program Files\Common Files\VST3`
  - **VST3フォルダ内へのコピーには管理者権限が必要です**

### 9-2. Assetsフォルダ

- `Assets`フォルダの直下に `2686V` フォルダがありますので、このファイルを**ドキュメントフォルダの直下**に**必ず**コピーしてください
  - Windows(x64)の場合、ドキュメントフォルダは大体以下の場所にあります
    - `C:\Users\(ユーザー名)\Documents`
  - `2686V` フォルダの中は、プラグインが読みに行く形そのままになっています。プリセットはプラグインごとにフォルダが分かれており(`Presets` は 2686V 用、`26VPresets` は 26V 用…)、そのままコピーすればそれぞれのプラグインの一覧に出ます

### 9-3. *.exe

- 適当なフォルダにコピーしてください。

## 10. アンインストール方法

- VST3フォルダ内にある各 `.vst3` を削除すればアンインストールは完了です。
- `.exe` ファイルはコピーしたフォルダからファイルを削除すればアンインストールは完了です。

## 11. 起動方法

### 11-1. *.vst3

- DAWを立ち上げて、トラックやエフェクト枠にそれぞれのプラグインを差し込んでください。
- 詳細な立ち上げ方は、DAWの使用に則ってください。

### 11-2. *.exe

- Windowsのエクスプローラーで、それぞれの実行ファイルをダブルクリックしてください。
- ショートカットを作成しておくと便利です。

## 12. 操作マニュアル

- `GitHub Pages` で提供いたします。
  - [2686Vファミリー ユーザーズマニュアル](https://cyross.github.io/2686V-v4-Manual/)
  - [2686Vファミリー チュートリアル](https://cyross.github.io/2686V-v4-Tutrial/)

## 13. ライセンス / License

本ソフトウェア（VST3プラグイン）には GPLv3 (GNU General Public License v3) が適用されます。 これは、本ソフトウェアが「JUCE」フレームワークおよび「VST3 SDK」とリンクしており、それらのライセンス（GPLv3/AGPLv3）を継承するためです。

Source code in this repository is available under the MIT License. However, the compiled binary links against the JUCE framework and VST3 SDK, which are subject to the GPLv3. Therefore, any distributed binaries must comply with the GPLv3 terms.

禁止事項: 本ソフトウェア、または本ソフトウェアに含まれる素材ファイル等を、著作者を偽って再配布すること、および著作者の許諾なく商用製品として販売することを禁じます（GPLv3の規定に基づく著作権表示の改変・削除は認められません）。

## 14. 利用許諾・免責事項

【楽曲への利用について】 本ソフトウェアを使用して制作された楽曲・効果音等の音声作品については、商用・非商用を問わず、ロイヤリティフリー（無料）で自由にご利用いただけます。 本ソフトウェアを利用して生成・創作された作品の著作権は、その作品の制作者（利用者ご本人）に帰属します。

【免責事項】 本ソフトウェアは現状のまま提供されます。 本ソフトウェアを利用したことによって生じた、いかなる損害、不利益、トラブル等について、著者は一切の責任を負わないものとします。

【商標について】 VST is a trademark of Steinberg Media Technologies GmbH.

## 15. 連絡先

当方への連絡先は以下にお願いいたします。

- `cyross4github_at_gmail.com`

## 16. SNS他

- [X](https://x.com/cyross4fortnite)
- [Youtube](https://www.youtube.com/@%E3%81%95%E3%81%84%E3%82%8D%E3%81%99)
- [ニコニコ動画](https://www.nicovideo.jp/user/3223933)
- [Piapro](https://piapro.jp/cyross\_p)
- [Booth](https://cyross.booth.pm/)
