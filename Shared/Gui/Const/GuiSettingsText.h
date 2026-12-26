// UI のラベルで使用する文字列を管理

#pragma once

#include<JuceHeader.h>

#include "Shared/Core/Gui/GuiI18n.h"

namespace SettingsGuiText
{
	// SETTINGS の大区分 (4.5.0)。どれも閉じた状態で始める
	namespace Major
	{
		static inline const I18n::Text wallpaper{ u8"壁紙設定(メイン)", u8"Wallpaper (main)" };
		static inline const I18n::Text display{ u8"表示設定", u8"Display" };
		static inline const I18n::Text headroom{ u8"ヘッドルーム設定", u8"Headroom" };
		static inline const I18n::Text fm{ u8"FMパラメーター関連設定", u8"FM parameters" };
		static inline const I18n::Text fps{ u8"各種FPS設定", u8"Frame rates" };
		static inline const I18n::Text browser{ u8"ファイルブラウザー設定", u8"File browser" };
		static inline const I18n::Text stage{ u8"生成過程プレビュー設定", u8"Build process preview" };
		static inline const I18n::Text wave3d{ u8"3D波形プレビュー設定", u8"3D waveform preview" };
	}

	namespace Group
	{
		static inline const I18n::Text settingEnv{ u8"環境設定", u8"Preferences" };
	}

	// 画面に出す文字列の言語
	static inline const I18n::Text language{ u8"言語", u8"Language" };


	// 壁紙の並べ方。頭の英語は選択肢の見分けなので、どちらの言語でも同じ。
	static inline const I18n::Text wpStretch{ u8"Stretch(画面アスペクト比維持・画面全体カバー)", u8"Stretch (keeps the screen ratio, covers it all)" };
	static inline const I18n::Text wpFill{ u8"Fill(画像アスペクト比維持・画面全体カバー)", u8"Fill (keeps the image ratio, covers it all)" };
	static inline const I18n::Text wpFit{ u8"Fit(画像アスペクト比準拠・見切りあり)", u8"Fit (keeps the image ratio, may crop)" };
	static inline const I18n::Text wpOriginal{ u8"Original(入力画像そのまま・センタリング)", u8"Original (as loaded, centred)" };

	static inline const I18n::Text uiScale{ u8"UIスケール", u8"UI scale" };
	static inline const I18n::Text fileFormat{ u8"出力ファイル形式", u8"Output file format" };
	// 大区分をすべて閉じる・開く (4.5.0。開くほうが先に並ぶ)
	static inline const I18n::Text closeAllMajors{ u8"><", u8"><" };
	static inline const I18n::Text closeAllMajorsTooltip{ u8"大区分をすべて閉じる", u8"Close all major categories" };
	static inline const I18n::Text openAllMajors{ u8"<>", u8"<>" };
	static inline const I18n::Text openAllMajorsTooltip{ u8"大区分をすべて開く", u8"Open all major categories" };
	static inline const I18n::Text chooseFile{ u8"ファイル選択", u8"Choose a file" };
	static inline const I18n::Text chooseFolder{ u8"フォルダ選択", u8"Choose a folder" };
	static inline const I18n::Text wallpaper{ u8"壁紙ファイル:", u8"Wallpaper file:" };
	static inline const I18n::Text wallpaperChoose{ u8"ファイルを選択してください", u8"Choose a file" };
	static inline const I18n::Text wallpaperClear{ u8"解除", u8"Clear" };
	static inline const I18n::Text wallpaperMode{ u8"表示スケール:", u8"Fit:" };
	static inline const I18n::Text dirCat{ u8"フォルダ設定", u8"Folders" };
	static inline const I18n::Text simpleView{ u8"簡易表示モード", u8"Simple view" };
	static inline const I18n::Text bypassHidden{ u8"非表示中の区分をバイパス", u8"Bypass hidden sections" };
	static inline const I18n::Text simpleViewCat{ u8"簡易表示モードカスタマイズ(開閉)", u8"Simple view customisation (open/close)" };
	static inline const I18n::Text toggleAlign{ u8"トグルボタン配置", u8"Toggle alignment" };
	static inline const I18n::Text toggleAlignCentred{ u8"中央寄せ", u8"Centred" };
	static inline const I18n::Text toggleAlignLeft{ u8"左寄せ", u8"Left" };
	static inline const I18n::Text showTooltips{ u8"ツールチップを表示", u8"Show tooltips" };
	static inline const I18n::Text useHeadroom{ u8"ヘッドルームを確保", u8"Keep headroom" };
	static inline const I18n::Text headroomGain{ u8"ヘッドルームゲイン", u8"Headroom gain" };
	static inline const I18n::Text fmHwValues{ u8"FM パラメーターのレートと DT を実機に合わせる", u8"Match FM rates and DT to the hardware" };
	static inline const I18n::Text fmHwValuesTooltip{
		u8"入れると次のように鳴らす (切ると 4.4.1 までと同じ)。\n"
		u8"・RR 0・1 を 5 秒に決め打ちせず、ほかの値と同じ式で長さを決める\n"
		u8"・実効レート 60 以上も同じ式で短くする (切っているときは 0.001 秒で打ち切り、56〜59 より遅くなる)\n"
		u8"・OPNA・OPN の DT と OPM の DT1 を、実機と同じ向き (1〜3 で上げ、5〜7 で下げる) と、キーコードで決まる Hz で足す\n"
		u8"OPL・OPL3・OPZX7 はレートだけが変わる (OPZX7 の DT1 は 16 段の独自のものなのでそのまま)",
		u8"When on (off sounds the same as up to 4.4.1):\n"
		u8"- RR 0 and 1 follow the same formula as other values instead of a fixed 5 seconds\n"
		u8"- Effective rates of 60 and above keep getting shorter by the same formula (when off they stop at 0.001 s, slower than 56-59)\n"
		u8"- OPNA / OPN DT and OPM DT1 detune in the hardware direction (1-3 up, 5-7 down) by a key-code-dependent amount in Hz\n"
		u8"OPL, OPL3 and OPZX7 only change their rates (OPZX7 DT1 is its own 16-step design and stays as it is)" };
	static inline const I18n::Text fmHwValuesTooltipOp24{
		u8"入れると次のように鳴らす (切ると 4.4.1 までと同じ)。\n"
		u8"・RR 0・1 を 5 秒に決め打ちせず、ほかの値と同じ式で長さを決める\n"
		u8"・実効レート 60 以上も同じ式で短くする (切っているときは 0.001 秒で打ち切り、56〜59 より遅くなる)\n"
		u8"・OPNA・OPN の DT と OPM の DT1 を、実機と同じ向き (1〜3 で上げ、5〜7 で下げる) と、キーコードで決まる Hz で足す\n"
		u8"OPL・OPL3・OP24 はレートだけが変わる (OP24 の DT1 は 16 段の独自のものなのでそのまま)",
		u8"When on (off sounds the same as up to 4.4.1):\n"
		u8"- RR 0 and 1 follow the same formula as other values instead of a fixed 5 seconds\n"
		u8"- Effective rates of 60 and above keep getting shorter by the same formula (when off they stop at 0.001 s, slower than 56-59)\n"
		u8"- OPNA / OPN DT and OPM DT1 detune in the hardware direction (1-3 up, 5-7 down) by a key-code-dependent amount in Hz\n"
		u8"OPL, OPL3 and OP24 only change their rates (OP24 DT1 is its own 16-step design and stays as it is)" };
	static inline const I18n::Text fmN88Display{ u8"一部の FM パラメータ表示を、N88-BASIC(86) に合わせる", u8"Show some FM parameters as in N88-BASIC(86)" };
	static inline const I18n::Text tapLiveGraph{ u8"TAP SEQUENCER のいまの段を、弾くのに合わせて動かす", u8"Move the current TAP SEQUENCER step as you play" };
	static inline const I18n::Text paramEnvLiveGraph{ u8"PARAM ENV[256] の鳴っている位置を、グラフに動かして出す", u8"Show where PARAM ENV[256] is playing on the graph" };
	static inline const I18n::Text envLiveGraph{ u8"AMP / PITCH ENV・SSG SW ENV・EG の鳴っている位置を、グラフに動かして出す", u8"Show where AMP / PITCH ENV, SSG SW ENV and EG are playing on the graph" };
	static inline const I18n::Text levelMeter{ u8"レベルメーターを表示", u8"Show level meters" };
	static inline const I18n::Text levelMeterStyle{ u8"表示", u8"Style" };
	static inline const I18n::Text levelMeterBands{ u8"帯の数", u8"Bands" };
	static inline const I18n::Text levelMeterPeakHold{ u8"ピークホールド", u8"Peak hold" };
	static inline const I18n::Text stageAutoGenerate{ u8"自動作成", u8"Auto-generate" };
	static inline const I18n::Text stageAutoInterval{ u8"待ち時間", u8"Wait" };
	static inline const I18n::Text stageAutoIntervalUnit{ u8" 秒", u8" s" };
	static inline const I18n::Text stageAlwaysOnTop{ u8"生成過程プレビューを最前面に表示", u8"Keep the build process preview on top" };
	static inline const I18n::Text stageAutoPlay{ u8"生成完了時に即再生", u8"Play as soon as it is built" };
	static inline const I18n::Text stageWallpaper{ u8"壁紙ファイル:", u8"Wallpaper file:" };
	static inline const I18n::Text stageWallpaperChoose{ u8"ファイルを選択してください", u8"Choose a file" };
	static inline const I18n::Text stageWallpaperMode{ u8"表示スケール:", u8"Fit:" };
	static inline const I18n::Text wave3dWallpaper{ u8"壁紙ファイル:", u8"Wallpaper file:" };
	static inline const I18n::Text wave3dWallpaperChoose{ u8"ファイルを選択してください", u8"Choose a file" };
	static inline const I18n::Text wave3dWallpaperMode{ u8"表示スケール:", u8"Fit:" };
	static inline const I18n::Text browserAutoGenerate{ u8"プレビュー一律自動生成", u8"Auto-generate all previews" };
	static inline const I18n::Text liveGraphFps{ u8"速さ", u8"Rate" };
	static inline const I18n::Text voiceThreads{ u8"CPU スレッド別に生成", u8"Render voices on several CPU threads" };
	static inline const I18n::Text voiceThreadsCount{ u8"スレッド数", u8"Threads" };
	static inline const I18n::Text voiceThreadsTooltip{
		u8"同時に鳴っている声を、いくつかの CPU スレッドで分けて鳴らします。UNISON を多くしたときなどの重さを分けられます。"
		u8"音はほぼ変わりません (声を足す順が変わるぶんの、丸めの差だけ)。"
		u8"パッチには入らず、この PC の設定として持ちます。",
		u8"Renders the playing voices on several CPU threads, spreading the load of heavy patches such as large UNISON counts. "
		u8"The sound is practically unchanged (only rounding differences from the summing order). "
		u8"Stored as a setting of this PC, not in the patch." };
	static inline const I18n::Text liveDetune{ u8"MUL/DET・FIX のリアルタイム反映", u8"Apply MUL/DET and FIX in real time" };
	static inline const I18n::Text showVirtualKeyboard{ u8"仮想MIDIキーボード表示", u8"Show the virtual MIDI keyboard" };
	static inline const I18n::Text saveSettings{ u8"設定ファイルに保存", u8"Save to a settings file" };
	static inline const I18n::Text loadSettings{ u8"設定ファイルから読み込み", u8"Load from a settings file" };
	static inline const I18n::Text chooseSettingsFile{ u8"設定ファイルを選択してください", u8"Choose a settings file" };
	static inline const I18n::Text saveStartup{ u8"標準設定として保存", u8"Save as the default" };
	static inline const I18n::Text clearUndoHistory{ u8"アンドゥ・リドゥ履歴の初期化", u8"Clear the undo / redo history" };

	// 簡易表示モードで隠さない区分の札。区分の名前を差し込む。
	static inline const I18n::Text showItem{ u8"%s を表示", u8"Show %s" };

	// 標準設定として保存したあとに出すダイアログ
	static inline const I18n::Text saveStartupOkTitle{ u8"成功", u8"Saved" };
	static inline const I18n::Text saveStartupOkBody{ u8"現在の設定を標準設定として保存しました。", u8"The current settings were saved as the default." };
	static inline const I18n::Text saveStartupNgTitle{ u8"失敗", u8"Not saved" };
	static inline const I18n::Text saveStartupNgBody{ u8"標準設定を保存できませんでした。", u8"The default settings could not be saved." };
	static inline const I18n::Text dialogPlace{ u8"場所: ", u8"Folder: " };
	static inline const I18n::Text dialogFileName{ u8"ファイル名: ", u8"File name: " };

	// 置き場の行。ラベルと、選ぶときのダイアログの見出し。
	namespace Dir
	{
		static inline const I18n::Text sample{ u8"サンプルファイルディレクトリ:", u8"Sample folder:" };
		static inline const I18n::Text sampleChoose{ u8"サンプルファイルディレクトリを選択してください", u8"Choose the sample folder" };
		static inline const I18n::Text preset{ u8"プリセットファイルディレクトリ:", u8"Preset folder:" };
		static inline const I18n::Text presetChoose{ u8"プリセットファイルディレクトリを選択してください", u8"Choose the preset folder" };
		static inline const I18n::Text wavetable{ u8"波形メモリファイルディレクトリ:", u8"Wave memory folder:" };
		static inline const I18n::Text wavetableChoose{ u8"波形メモリファイルディレクトリを選択してください", u8"Choose the wave memory folder" };
		static inline const I18n::Text fxOrder{ u8"FX順番ファイルディレクトリ:", u8"FX order folder:" };
		static inline const I18n::Text fxOrderChoose{ u8"エフェクトオーダーファイルディレクトリを選択してください", u8"Choose the FX order folder" };
		static inline const I18n::Text fxParam{ u8"FXファイルディレクトリ:", u8"FX folder:" };
		static inline const I18n::Text fxParamChoose{ u8"FXファイルディレクトリを選択してください", u8"Choose the FX folder" };
		static inline const I18n::Text channelParam{ u8"CHパラメータファイルディレクトリ:", u8"CH parameter folder:" };
		static inline const I18n::Text channelParamChoose{ u8"CHパラメータファイルディレクトリを選択してください", u8"Choose the CH parameter folder" };
		static inline const I18n::Text curveParam{ u8"カーブ編集パラメータファイルディレクトリ:", u8"Curve parameter folder:" };
		static inline const I18n::Text curveParamChoose{ u8"カーブ編集パラメータファイルディレクトリを選択してください", u8"Choose the curve parameter folder" };
		static inline const I18n::Text lfoParam{ u8"LFOファイルディレクトリ:", u8"LFO folder:" };
		static inline const I18n::Text lfoParamChoose{ u8"LFOファイルディレクトリを選択してください", u8"Choose the LFO folder" };
		static inline const I18n::Text ampEnvParam{ u8"AMP ENVファイルディレクトリ:", u8"AMP ENV folder:" };
		static inline const I18n::Text ampEnvParamChoose{ u8"AMP ENVファイルディレクトリを選択してください", u8"Choose the AMP ENV folder" };
		static inline const I18n::Text pitchEnvParam{ u8"PITCH ENVファイルディレクトリ:", u8"PITCH ENV folder:" };
		static inline const I18n::Text pitchEnvParamChoose{ u8"PITCH ENVファイルディレクトリを選択してください", u8"Choose the PITCH ENV folder" };
		static inline const I18n::Text ssgSwEnvParam{ u8"SSG SW ENVファイルディレクトリ:", u8"SSG SW ENV folder:" };
		static inline const I18n::Text ssgSwEnvParamChoose{ u8"SSG SW ENVファイルディレクトリを選択してください", u8"Choose the SSG SW ENV folder" };
		static inline const I18n::Text ssgHwEnvParam{ u8"SSG HW ENVファイルディレクトリ:", u8"SSG HW ENV folder:" };
		static inline const I18n::Text ssgHwEnvParamChoose{ u8"SSG HW ENVファイルディレクトリを選択してください", u8"Choose the SSG HW ENV folder" };
		static inline const I18n::Text detuneParam{ u8"DETUNE ファイルディレクトリ:", u8"DETUNE folder:" };
		static inline const I18n::Text detuneParamChoose{ u8"DETUNE ファイルディレクトリを選択してください", u8"Choose the DETUNE folder" };
		static inline const I18n::Text unisonParam{ u8"UNISON ファイルディレクトリ:", u8"UNISON folder:" };
		static inline const I18n::Text unisonParamChoose{ u8"UNISON ファイルディレクトリを選択してください", u8"Choose the UNISON folder" };
		static inline const I18n::Text midiParam{ u8"MIDI設定ファイルディレクトリ:", u8"MIDI settings folder:" };
		static inline const I18n::Text midiParamChoose{ u8"MIDI設定ファイルディレクトリを選択してください", u8"Choose the MIDI settings folder" };
		static inline const I18n::Text qualityParam{ u8"音質ファイルディレクトリ:", u8"Quality folder:" };
		static inline const I18n::Text qualityParamChoose{ u8"音質ファイルディレクトリを選択してください", u8"Choose the quality folder" };
		static inline const I18n::Text pcmPlayParam{ u8"PCM再生ファイルディレクトリ:", u8"PCM playback folder:" };
		static inline const I18n::Text pcmPlayParamChoose{ u8"PCM再生ファイルディレクトリを選択してください", u8"Choose the PCM playback folder" };
		static inline const I18n::Text colorSetting{ u8"色の設定ファイルディレクトリ:", u8"Colour settings folder:" };
		static inline const I18n::Text colorSettingChoose{ u8"色の設定ファイルディレクトリを選択してください", u8"Choose the colour settings folder" };
		static inline const I18n::Text toneNoiseParam{ u8"トーン/ノイズファイルディレクトリ:", u8"Tone/noise folder:" };
		static inline const I18n::Text toneNoiseParamChoose{ u8"トーン/ノイズファイルディレクトリを選択してください", u8"Choose the tone/noise folder" };
		static inline const I18n::Text wtModParam{ u8"WT MODファイルディレクトリ:", u8"WT MOD folder:" };
		static inline const I18n::Text wtModParamChoose{ u8"WT MODファイルディレクトリを選択してください", u8"Choose the WT MOD folder" };
		static inline const I18n::Text algMatrixParam{ u8"ALG MATRIXファイルディレクトリ:", u8"ALG MATRIX folder:" };
		static inline const I18n::Text algMatrixParamChoose{ u8"ALG MATRIXファイルディレクトリを選択してください", u8"Choose the ALG MATRIX folder" };
	}

	// 作り置きした波形プレビューの全削除
	static inline const I18n::Text clearWavePreviews{ u8"プレビュー波形の全削除", u8"Clear all previews" };
	static inline const I18n::Text clearWavePreviewsTitle{ u8"プレビュー波形をすべて消しますか", u8"Clear every preview waveform?" };
	static inline const I18n::Text clearWavePreviewsCount{ u8"%d 件あります。消しても、各画面の生成ボタンで作り直せます。", u8"There are %d. You can build them again with the generate button on each screen." };
	static inline const I18n::Text clearWavePreviewsOk{ u8"すべて消す", u8"Clear all" };
	static inline const I18n::Text clearWavePreviewsCancel{ u8"取り消し", u8"Cancel" };
}
