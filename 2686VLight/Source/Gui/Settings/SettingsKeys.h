#pragma once

#include<JuceHeader.h>

namespace SettingsKey
{
	static inline const juce::String envCode = "PREF_2686VLight";
	static inline const juce::String language = "language";
	static inline const juce::String uiScaleIndex = "uiScaleIndex";
	static inline const juce::String fileFormat = "fileFormat";
	static inline const juce::String wallpaperPath = "wallpaperPath";
	static inline const juce::String wallpaperMode = "wallpaperMode";
	static inline const juce::String defaultSampleDir = "defaultSampleDir";
	static inline const juce::String defaultPresetDir = "defaultPresetDir";
	static inline const juce::String defaultWavetableDir = "defaultWavetableDir";
	static inline const juce::String defaultFxOrderDir = "defaultFxOrderDir";
	static inline const juce::String defaultFxParamDir = "defaultFxParamDir";
	static inline const juce::String defaultChannelParamDir = "defaultChannelParamDir";
	static inline const juce::String defaultCurveParamDir = "defaultCurveParamDir";
	static inline const juce::String defaultLfoParamDir = "defaultLfoParamDir";
	static inline const juce::String defaultAmpEnvParamDir = "defaultAmpEnvParamDir";
	static inline const juce::String defaultPitchEnvParamDir = "defaultPitchEnvParamDir";
	static inline const juce::String defaultSsgSwEnvParamDir = "defaultSsgSwEnvParamDir";
	static inline const juce::String defaultSsgHwEnvParamDir = "defaultSsgHwEnvParamDir";
	static inline const juce::String defaultDetuneParamDir = "defaultDetuneParamDir";
	static inline const juce::String defaultUnisonParamDir = "defaultUnisonParamDir";
	static inline const juce::String defaultMidiParamDir = "defaultMidiParamDir";
	static inline const juce::String defaultQualityParamDir = "defaultQualityParamDir";
	static inline const juce::String defaultPcmPlayParamDir = "defaultPcmPlayParamDir";
	static inline const juce::String defaultToneNoiseParamDir = "defaultToneNoiseParamDir";
	static inline const juce::String defaultWtModParamDir = "defaultWtModParamDir";
	static inline const juce::String defaultAlgMatrixParamDir = "defaultAlgMatrixParamDir";
	static inline const juce::String defaultColorSettingDir = "defaultColorSettingDir";
	static inline const juce::String showTooltips = "showTooltips";
	static inline const juce::String simpleView = "simpleView";
	static inline const juce::String toggleAlign = "toggleAlign";

	// プリセット・チャンネルパラメータに書く音声・波形の場所の基準 (Io::PathRoot)
	static inline const juce::String relativePathRoot = "relativePathRoot";
	static inline const juce::String useHeadroom = "useHeadRoom";
	static inline const juce::String headroomGain = "headRoomGain";
	static inline const juce::String liveDetune = "liveDetune";

	// 声を CPU スレッドで分けて鳴らす (4.5.0)
	static inline const juce::String voiceThreadsUse = "voiceThreadsUse";
	static inline const juce::String voiceThreadsCount = "voiceThreadsCount";
	static inline const juce::String fmN88Display = "fmN88Display";
	static inline const juce::String fmHwValues = "fmHwValues";
	static inline const juce::String tapLiveGraph = "tapLiveGraph";
	static inline const juce::String tapLiveFps = "tapLiveFps";
	static inline const juce::String paramEnvLiveGraph = "paramEnvLiveGraph";
	static inline const juce::String paramEnvLiveFps = "paramEnvLiveFps";
	static inline const juce::String envLiveGraph = "envLiveGraph";
	static inline const juce::String envLiveFps = "envLiveFps";

	// レベルメーター (4.4.0)
	static inline const juce::String levelMeterShow = "levelMeterShow";
	static inline const juce::String levelMeterFps = "levelMeterFps";
	static inline const juce::String levelMeterStyle = "levelMeterStyle";
	static inline const juce::String levelMeterBands = "levelMeterBands";
	static inline const juce::String levelMeterPeakHold = "levelMeterPeakHold";

	// リアルタイムのオシロの縦の倍率 (4.4.0)
	static inline const juce::String scopeZoom = "scopeZoom";

	// 生成中の波形の窓 (4.4.0)。打鍵の並びと見せ方
	static inline const juce::String stageBpm = "stageBpm";
	static inline const juce::String stageFollowDaw = "stageFollowDaw";
	static inline const juce::String stageBars = "stageBars";
	static inline const juce::String stageIntervalDiv = "stageIntervalDiv";
	static inline const juce::String stageIntervalTriplet = "stageIntervalTriplet";
	static inline const juce::String stageIntervalDotted = "stageIntervalDotted";
	static inline const juce::String stageLengthDiv = "stageLengthDiv";
	static inline const juce::String stageLengthTriplet = "stageLengthTriplet";
	static inline const juce::String stageLengthDotted = "stageLengthDotted";
	static inline const juce::String stageMidiNote = "stageMidiNote";
	static inline const juce::String stageCycles = "stageCycles";
	static inline const juce::String stageFps = "stageFps";
	static inline const juce::String stageLoop = "stageLoop";
	static inline const juce::String stageReleaseTail = "stageReleaseTail";
	static inline const juce::String stageBeatDiv = "stageBeatDiv";
	static inline const juce::String stageBeatCount = "stageBeatCount";

	// 生成過程プレビューの自動生成 (4.4.1)
	static inline const juce::String stageAutoGenerate = "stageAutoGenerate";
	static inline const juce::String stageAutoInterval = "stageAutoInterval";
	static inline const juce::String stageAlwaysOnTop = "stageAlwaysOnTop";

	// 生成過程プレビューを作り終えたらすぐに再生するか・窓の壁紙 (4.5.0)
	static inline const juce::String stageAutoPlay = "stageAutoPlay";
	static inline const juce::String stageWallpaperPath = "stageWallpaperPath";
	static inline const juce::String stageWallpaperMode = "stageWallpaperMode";

	// 3D 波形表示の窓の壁紙 (4.5.0)
	static inline const juce::String wave3dWallpaperPath = "wave3dWallpaperPath";
	static inline const juce::String wave3dWallpaperMode = "wave3dWallpaperMode";
	static inline const juce::String wave3dZoom = "wave3dZoom";
	static inline const juce::String wave3dPeakValues = "wave3dPeakValues";

	// 生成過程プレビュー・ファイルブラウザーの行のプレビューの描画 (2D / 3D。4.5.0)
	static inline const juce::String stageDrawStyle = "stageDrawStyle";
	static inline const juce::String browserDrawStyle = "browserDrawStyle";
	static inline const juce::String browserRowHeight = "browserRowHeight";

	// ファイルブラウザーの行のプレビューの作り方・見せ方と自動生成 (4.4.1)。全フォルダ共通
	static inline const juce::String browserBpm = "browserBpm";
	static inline const juce::String browserFollowDaw = "browserFollowDaw";
	static inline const juce::String browserBars = "browserBars";
	static inline const juce::String browserIntervalDiv = "browserIntervalDiv";
	static inline const juce::String browserIntervalTriplet = "browserIntervalTriplet";
	static inline const juce::String browserIntervalDotted = "browserIntervalDotted";
	static inline const juce::String browserLengthDiv = "browserLengthDiv";
	static inline const juce::String browserLengthTriplet = "browserLengthTriplet";
	static inline const juce::String browserLengthDotted = "browserLengthDotted";
	static inline const juce::String browserMidiNote = "browserMidiNote";
	static inline const juce::String browserCycles = "browserCycles";
	static inline const juce::String browserZoom = "browserZoom";
	static inline const juce::String browserFps = "browserFps";
	static inline const juce::String browserAutoGenerate = "browserAutoGenerate";
	static inline const juce::String showVirtualKeyboard = "showVirtualKeyboard";
	static inline const juce::String fmParameterCopyType = "fmParameterCopyType";
	static inline const juce::String fxOrder = "fxOrder";
};
