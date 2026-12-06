#pragma once

#include "./WaveHold.h"

struct SsgEgParams {
    int eg = 0;         // SE: 0~15 (SSG-EG)
    // FM SSG-EG Frequency (SSG-EGの周期速度)
    // 0.1Hz(ゆっくり) ～ 50Hz(高速) 程度を想定
    float freq = 1.0f;
};

struct QualityParams {
    // --- Bit Depth ---
    // 0:4bit, 1:5bit, 2:6bit, 3:8bit, 4:Raw
    // Default: Raw (32bit float) or 3 (8bit) depending on preference
    int bit = 4;

    // --- Sampling Rate ---
    // 1:96k, 2:55.5k, 3: 49.7k 4: 48k, 5: 44.1k, 6: 33.08k, 7: 32k 8: 22.05k, 9: 16k, 10: 12k, 11: 11k 12: 8k 13: 5.55k 14: 4.41k 15: 2.21k
    // Default: 55.5kHz (Typical FM Chip Rate)
    int rate = 2;

    // --- Interpolation ---
    // 目標レートで作った波を、ホストのレートへ戻すときの埋め方 (SynthInterp)
    int interp = 1;

    // --- CHIP DAC ---
    // 実機の DAC を通す (ChipDac.h)。FM 音源と SSG だけが使う。
    bool chipDac = false;
};

struct QualityPcmParams {
    int mode = 6; // Default: ADPCM
    // 1:96k, 2:55.5k, 3: 49.7k 4: 48k, 5: 44.1k, 6: 33.08k, 7: 32k 8: 22.05k, 9: 16k, 10: 12k, 11: 11k 12: 8k 13: 5.55k 14: 4.41k 15: 2.21k
    int rate = 7;   // Default: 16kHz
    int interp = 1;

    // ノイズリダクション (GenPcmHelper::resampleClean / PcmNoiseReducer)
    bool nrResample = false;
    bool nrGate = false;
    float nrGateDb = -60.0f;
    int nrLpf = 1;  // 1:切 2:弱 3:中 4:強
};

struct AlgMatrixParams {
    // 0: 従来のアルゴリズム, 1: マトリックスモード
    int mode = 0;

    // キャリア指定 (OP1~OP8)
    std::array<bool, 8> isCarrier = { false };

    // モジュレータ指定 (src から dest への順方向接続 src < dest)
    // [src][dest] の形で管理
    std::array<std::array<bool, 8>, 8> mod = { false };

    // フィードバック指定 (src から dest への逆方向/自己接続 src >= dest)
    std::array<std::array<bool, 8>, 8> fbMod = { false };
};

struct AlgFbParams {
    // --- Algorithm ---
    int algorithm = 0;
    // --- Feedback ---
    int feedback = 0;

    AlgMatrixParams matrix; // マトリックスモードのパラメータ
};

struct Opzx7AlgFbParams {
    // --- Algorithm ---
    int algorithm = 0;
    // --- Feedback ---
    float feedback1 = 0.0f;
    float feedback2 = 0.0f;
    float feedback3 = 0.0f;
    float feedback4 = 0.0f;
    float feedback5 = 0.0f;
    float feedback6 = 0.0f;
    float feedback7 = 0.0f;
    float feedback8 = 0.0f;

    AlgMatrixParams matrix; // マトリックスモードのパラメータ
};

struct Op24AlgFbParams {
    // --- Algorithm ---
    int algorithm = 0;
    // --- Feedback ---
    float feedback1 = 0.0f;
    float feedback2 = 0.0f;
    float feedback3 = 0.0f;
    float feedback4 = 0.0f;
    float feedback5 = 0.0f;
    float feedback6 = 0.0f;
    float feedback7 = 0.0f;
    float feedback8 = 0.0f;

    AlgMatrixParams matrix; // マトリックスモードのパラメータ
};

struct WtModParams {
    bool enable = false;
    float depth = 0.0f;
    float speed = 1.0f; // 搬送波の周波数に対する比率
    int shape = 0;      // WtModShape を参照

    // PCE モード用の変調波形 (32 サンプル / -1.0〜1.0)
    std::array<float, 32> wave = { 0.0f };

    // FdsUser モード用の変調テーブル (32 エントリ / 実機と同じ 3bit のレジスタ値)
    std::array<int, 32> fdsTable = { 0 };
    // ホールドと部分再生
    WaveHoldParams hold;
};

// WT AMP MOD のパラメータ。
//
// 変調波形の種類 (shape) は WT PITCH MOD と同じ WtModShape を使う。
// 違うのは当て先で、こちらは MIN〜MAX の間で音量へ掛かる。
// MIN / MAX は波形スロットをまたいで 1 組だけ持つ。
struct WtAmpModParams {
    bool enable = false;
    float depth = 0.0f;
    float speed = 1.0f; // 搬送波の周波数に対する比率
    int shape = 0;      // WtModShape を参照

    // 出力の下端と上端 (音量の倍率)
    float min = 0.0f;
    float max = 1.0f;

    // PCE モード用の変調波形 (32 サンプル / -1.0〜1.0)
    std::array<float, 32> wave = { 0.0f };

    // FdsUser モード用の変調テーブル (32 エントリ / 実機と同じ 3bit のレジスタ値)
    std::array<int, 32> fdsTable = { 0 };
    // ホールドと部分再生
    WaveHoldParams hold;
};

// MODULATION の変調方式
enum class WtModShape {
    Sine = 0,       // 正弦波 (FDS の簡易版)
    FdsTriangle,    // FDS(2C33) 32ステップ : 対称三角
    FdsSaw,         // FDS(2C33) 32ステップ : 非対称のこぎり
    FdsReset,       // FDS(2C33) 32ステップ : リセットで断ち切る
    FdsPulse,       // FDS(2C33) 32ステップ : 上下端で保持する台形
    WsSweepUp,      // WS ch3 スイープ (上昇)
    WsSweepDown,    // WS ch3 スイープ (下降)
    PceWave,    // PCE LFO (波形メモリで分周器を変調)
    FdsUser,        // FDS(2C33) 32ステップ : ユーザーが編集したテーブル
    Size
};

struct ToneNoiseParams {
    // --- Tone Level ---
    float tone = 1.0f;

    // --- Noise Level ---
    float noiseLevel = 0.0f; // Noise

    // --- Noise Speed Freq ---
    float noiseFreq = 12000.0f; // Noise Frequency (Hz)

    // --- Noise On Note ---
    // ノイズ周波数をMIDIキーで変更
    bool noiseOnNote = false;

    // --- Tone and Noise Mix ---
    // 0.0(Tone) - 1.0(Noise)
    float mix = 0.0f;

    // 鍵盤の周波数へ掛ける倍率。FORM の TONE の VALUE を入れていれば
    // To から決まり (SsgRegister::toneRatio)、切っていれば 1
    float toneRatio = 1.0f;
};

struct PcmParams {
    float offset = 0.0f; // ms
    float ratio = 1.0f;

    // 再生速度。ノートによる速さの変化へ掛ける。 (PcmParams の再生速度)
    float speed = 1.0f;

    // 等速 (4.5.0)。どのキーでも素材の速さのまま鳴らす
    bool fixedSpeed = false;

    // 音色モード (4.5.0)。再生区間 (OFFSET・RATIO) を 1 周期とみなし、
    // キーの周波数で繰り返す。ループポイントは使わない
    bool tone = false;

    // 音色モードの端折り方。0: 間引き、1: スライス、2〜6: 1 周期の表へ作り直す (CPV::Pcm::ToneFit)
    int toneFit = 0;

    // 1 秒モード (4.5.0)。再生区間 (OFFSET・RATIO) を 1 秒の素材にまとめてから
    // いつもどおり (キー・等速で) 鳴らす。ループポイントは使わない。音色モードが優先
    bool oneSec = false;

    // 区間が 1 秒より長いとき。0: 間引き、1: スライス (CPV::Pcm::OneSecLong)
    int oneSecLong = 0;

    // 区間が 1 秒より短いとき。0: 拡張、1: 繰り返し、2: 無音 (CPV::Pcm::OneSecShort)
    int oneSecShort = 0;
};

struct LoopPointParams {
    bool enable = false;
    float start = 0.0f; // 0.0 to 1.0
    float end = 1.0f;   // 0.0 to 1.0

    // 何周したら先へ進むか。0 は無限。(LoopPointParams の回数)
    int count = 0;
};

struct PanpotParams {
    int pan = 0;
    bool enable = false;
};

struct SsgDutyParams {
    // Duty Mode
    // 0: Preset, 1: Variable
    int mode = 0;

    // Duty Preset
    // Index (0-8)
    int preset = 0;

    // Duty Variable Value
    // 0.0-0.5
    float var = 0.5f;

    // Duty Invert Switch
    bool invert = false;

    // FC Mode
    bool fc = false;

    // FC Mode Fluctuation
    float fcFluc = 0.2f;

    // FC / NES (2A03) の鳴り方と、SSG (YM2203 / YM2608B) の鳴り方 (4.3.0)。
    // FC と合わせて 1 つだけ入る想定。重なったときは
    // FC → More Real FC → More Real NES → More Real SSG の順で先のものを使う。
    bool moreFc = false;
    bool moreNes = false;
    bool moreSsg = false;
};

struct SsgTriParams {
    // Triangle Key Track Switch
    bool keyTrack = true;

    // Triangle Peak Position
    // 0.0=SawDown, 0.5=Tri, 1.0=SawUp
    float peak = 0.5f;

    // Triangle Manual Spped Freq
    float freq = 440.0f;

    // FC (2A03) の三角波の鳴り方 (4.3.0)。PEAK は使わない
    bool moreFc = false;
};

// SSG の NOISE グループ (4.3.0)
struct SsgNoiseParams {
    // FC (2A03) のノイズの鳴り方 (15bit LFSR の長周期)
    bool moreFc = false;
};
