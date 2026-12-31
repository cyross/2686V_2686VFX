#include "./SynthOpzx7.h"

#include "Shared/Core/Synth/SynthHelpers.h"
#include "../../Processor/Opzx7/ProcessorOpzx7Values.h"

// ============================================================================
// マトリクスを簡単に構築するためのヘルパー関数 (全オペ完全対応・拡張フィードバック)
// ============================================================================
Opzx7Core::AlgRouting makeAlgOpzx7(
    std::initializer_list<int> carriers,
    std::initializer_list<std::pair<int, int>> mods,
    std::initializer_list<std::pair<int, int>> fbMods) // NEW: フィードバックの接続リスト
{
    Opzx7Core::AlgRouting r;

    // 出力マトリクスを初期化
    r.out.fill(0.0f);
    for (int c : carriers) r.out[c] = 1.0f;

    // 通常の変調マトリクスを初期化
    for (auto& row : r.mod) row.fill(0.0f);
    for (auto& m : mods) {
        // m.first = 接続元(src), m.second = 接続先(dest)
        r.mod[m.second][m.first] = 1.0f;
    }

    // フィードバック変調マトリクスを初期化
    for (auto& row : r.fbMod) row.fill(0.0f);
    for (auto& m : fbMods) {
        // m.first = 接続元(src), m.second = 接続先(dest)
        r.fbMod[m.second][m.first] = 1.0f;
    }

    return r;
}

// ============================================================================
// アルゴリズムの定義
// ============================================================================
const std::array<Opzx7Core::AlgRouting, Opzx7PrValue::algorithms> Opzx7Core::routings = { {
        makeAlgOpzx7({3}, {{0, 1}, {1, 2}, {2, 3}}, {{0, 0}}), // 00
        makeAlgOpzx7({3}, {{0, 1}, {1, 2}, {2, 3}}, {{1, 0}}), // 01
        makeAlgOpzx7({3}, {{0, 2}, {1, 2}, {2, 3}}, {{0, 0}}), // 02
        makeAlgOpzx7({3}, {{0, 3}, {1, 2}, {2, 3}}, {{0, 0}}), // 03
        makeAlgOpzx7({3}, {{0, 1}, {1, 3}, {2, 3}}, {{0, 0}}), // 04
        makeAlgOpzx7({3}, {{0, 1}, {1, 3}, {2, 3}}, {{1, 0}}), // 05
        makeAlgOpzx7({1, 3}, {{0, 1}, {2, 3}}, {{0, 0}}), // 06
        makeAlgOpzx7({1, 3}, {{0, 1}, {2, 3}}, {{1, 0}}), // 07
        makeAlgOpzx7({0, 3}, {{1, 2}, {2, 3}}, {{0, 0}}), // 08
        makeAlgOpzx7({0, 3}, {{1, 3}, {2, 3}}, {{0, 0}}), // 09
        makeAlgOpzx7({1, 2, 3}, {{0, 1}}, {{0, 0}}), // 10
        makeAlgOpzx7({1, 2, 3}, {{0, 1}}, {{1, 0}}), // 11
        makeAlgOpzx7({1, 2, 3}, {{0, 1}, {0, 2}, {0, 3}}, {{0, 0}}), // 12
        makeAlgOpzx7({0, 2, 3}, {{1, 2}}, {{0, 0}}), // 13
        makeAlgOpzx7({0, 1, 3}, {{0, 1}, { 2, 3 }}, {{0, 0}}), // 14
        makeAlgOpzx7({0, 1, 2, 3}, {}, {{0, 0}}), // 15
        makeAlgOpzx7({2}, {{0,1}, {1,2}}, {{0, 0}}), // 16
        makeAlgOpzx7({2}, {{0,1}, {1,2}}, {{1, 0}}), // 17
        makeAlgOpzx7({2}, {{0,2}, {1,2}}, {{0, 0}}), // 18
        makeAlgOpzx7({0, 2}, {{1,2}}, {{0, 0}}), // 19
        makeAlgOpzx7({1, 2}, {{0,1}}, {{0, 0}}), // 20
        makeAlgOpzx7({1, 2}, {{0,1}}, {{1, 0}}), // 21
        makeAlgOpzx7({0, 1, 2}, {}, {{0, 0}}), // 22
        makeAlgOpzx7({0, 1, 2}, {{0, 1}}, {{0, 0}}), // 23
        makeAlgOpzx7({1}, {{0, 1}}, {{0, 0}}), // 24
        makeAlgOpzx7({1}, {{0, 1}}, {{1, 0}}), // 25
        makeAlgOpzx7({0, 1}, {}, {{0, 0}}), // 26
        makeAlgOpzx7({0, 1}, {{0, 1}}, {{0, 0}}), // 27
        makeAlgOpzx7({1}, {{0, 1}}, {{0, 0}}), // 28
        makeAlgOpzx7({0, 1}, {}, {{0, 0}}), // 29
        makeAlgOpzx7({0, 1, 2, 3}, {}, {{0, 0}, {2, 2}}), // 30
        makeAlgOpzx7({3}, {{0, 3}, {1, 2}, {2, 3}}, {{0, 0}}), // 31
        makeAlgOpzx7({3}, {{0, 1}, {1, 2}, {2, 3}}, {{0, 0}}), // 32
        makeAlgOpzx7({1, 3}, {{0, 1}, {2, 3}}, {{0, 0}, {2, 2}}), // 33
        makeAlgOpzx7({0, 3}, {{1, 2}, {2, 3}}, {{0, 0}}), // 34
        makeAlgOpzx7({0, 2, 3}, {{1, 2}}, {{0, 0}}), // 35
        makeAlgOpzx7({3, 5}, {{0, 1}, {1, 2}, {2, 3}, {4, 5}}, {{0, 0}}), // 36
        makeAlgOpzx7({3, 5}, {{0, 1}, {1, 2}, {2, 3}, {4, 5}}, {{4, 4}}), // 37
        makeAlgOpzx7({2, 5}, {{0, 1}, {1, 2}, {3, 4}, {4, 5}}, {{0, 0}}), // 38
        makeAlgOpzx7({2, 5}, {{0, 1}, {1, 2}, {3, 4}, {4, 5}}, {{2, 0}}), // 39
        makeAlgOpzx7({1, 3, 5}, {{0, 1}, {2, 3}, {4, 5}}, {{0, 0}}), // 40
        makeAlgOpzx7({1, 3, 5}, {{0, 1}, {2, 3}, {4, 5}}, {{1, 0}}), // 41
        makeAlgOpzx7({3, 5}, {{0, 1}, {1, 3}, {2, 3}, {4, 5}}, {{0, 0}}), // 42
        makeAlgOpzx7({3, 5}, {{0, 1}, {1, 3}, {2, 3}, {4, 5}}, {{2, 2}}), // 43
        makeAlgOpzx7({3, 5}, {{0, 1}, {1, 3}, {2, 3}, {4, 5}}, {{4, 4}}), // 44
        makeAlgOpzx7({2, 5}, {{0, 2}, {1, 2}, {3, 4}, {4, 5}}, {{3, 3}}), // 45
        makeAlgOpzx7({2, 5}, {{0, 2}, {1, 2}, {3, 4}, {4, 5}}, {{0, 0}}), // 46
        makeAlgOpzx7({3, 5}, {{0, 3}, {1, 3}, {2, 3}, {4, 5}}, {{4, 4}}), // 47
        makeAlgOpzx7({3, 5}, {{0, 3}, {1, 3}, {2, 3}, {4, 5}}, {{0, 0}}), // 48
        makeAlgOpzx7({3, 5}, {{0, 2}, {1, 2}, {2, 3}, {4, 5}}, {{0, 0}}), // 49
        makeAlgOpzx7({3, 5}, {{0, 2}, {1, 2}, {2, 3}, {4, 5}}, {{4, 4}}), // 50
        makeAlgOpzx7({1, 5}, {{0, 1}, {2, 3}, {3, 5}, {4, 5}}, {{0, 0}}), // 51
        makeAlgOpzx7({1, 5}, {{0, 1}, {2, 3}, {3, 5}, {4, 5}}, {{4, 4}}), // 52
        makeAlgOpzx7({2, 5}, {{0, 1}, {1, 2}, {3, 4}, {4, 5}}, {{3, 3}}), // 53
        makeAlgOpzx7({1, 2, 5}, {{0, 1}, {0, 2}, {3, 4}, {4, 5}}, {{0, 0}}), // 54
        makeAlgOpzx7({2, 4, 5}, {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {3, 5}}, {{3, 3}}), // 55
        makeAlgOpzx7({1, 2, 4, 5}, {{0, 1}, {0, 2}, {3, 4}, {4, 5}}, {{3, 3}}), // 56
        makeAlgOpzx7({1, 2, 3, 5}, {{0, 1}, {0, 2}, {0, 3}, {4, 5}}, {{0, 0}}), // 57
        makeAlgOpzx7({1, 2, 4, 5}, {{0, 1}, {0, 2}, {3, 4}}, {{0, 0}}), // 58
        makeAlgOpzx7({1, 2, 3, 4, 5}, {{0, 1}, {0, 2}, {0, 3}}, {{0, 0}}), // 59
        makeAlgOpzx7({1, 2, 3, 4, 5}, {{0, 1}, {0, 2}}, {{0, 0}}), // 60
        makeAlgOpzx7({2, 4, 5}, {{0, 2}, {1, 2}, {3, 4}}, {{0, 0}}), // 61
        makeAlgOpzx7({2, 4, 5}, {{0, 2}, {1, 2}, {3, 4}}, {{3, 3}}), // 62
        makeAlgOpzx7({0, 3, 5}, {{1, 2}, {2, 3}, {4, 5}}, {{1, 1}}), // 63
        makeAlgOpzx7({1, 3, 4, 5}, {{0, 1}, {2, 3}}, {{0, 0}}), // 64
        makeAlgOpzx7({0, 3, 4, 5}, {{1, 2}, {2, 3}}, {{1, 1}}), // 65
        makeAlgOpzx7({1, 2, 3, 4, 5}, {{0, 1}}, {{0, 0}}), // 66
        makeAlgOpzx7({0, 1, 2, 3, 4, 5}, {}, {{0, 0}}), // 67
        makeAlgOpzx7({0}, {}, {{0, 0}}), // 68
        makeAlgOpzx7({0, 1}, {}, {{0, 0}, {1, 1}}), // 69
        makeAlgOpzx7({1, 3}, {{0, 1}, {2, 3}}, {{1, 0}, {3, 2}}), // 70
        makeAlgOpzx7({0, 1, 2, 3}, {}, {{0, 0}, {1, 1}, {2, 2}, {3, 3}}), // 71
        makeAlgOpzx7({5}, {{0,1},{1,2},{2,3},{3,4},{4,5}}, {{0,0}}), // 72
        makeAlgOpzx7({5}, {{0,1},{1,2},{2,3},{3,4},{4,5}}, {{1,0}}), // 73
        makeAlgOpzx7({5}, {{0,1},{1,2},{2,3},{3,4},{4,5}}, {{2,0}}), // 74
        makeAlgOpzx7({5}, {{0,1},{1,2},{2,3},{3,4},{4,5}}, {{3,0}}), // 75
        makeAlgOpzx7({5}, {{0,1},{1,2},{2,3},{3,4},{4,5}}, {{4,0}}), // 76
        makeAlgOpzx7({0, 1, 2, 3, 4, 5}, {}, {{0,0}, {1,1}, {2,2}, {3,3}, {4,4}, {5,5} }), // 77
        makeAlgOpzx7({4}, {{0,1},{1,2},{2,3},{3,4}}, { {0,0} }), // 78
        makeAlgOpzx7({4}, {{0,1},{1,2},{2,3},{3,4}}, { {1,0} }), // 79
        makeAlgOpzx7({4}, {{0,1},{1,2},{2,3},{3,4}}, { {2,0} }), // 80
        makeAlgOpzx7({4}, {{0,1},{1,2},{2,3},{3,4}}, { {3,0} }), // 81
        makeAlgOpzx7({ 3, 4}, {{0,1},{1,2},{2,3}}, { {0,0} }), // 82
        makeAlgOpzx7({ 3, 4}, {{0,1},{1,2},{2,3}}, { {1,0} }), // 83
        makeAlgOpzx7({ 3, 4}, {{0,1},{1,2},{2,3}}, { {2,0} }), // 84
        makeAlgOpzx7({ 3, 4}, {{0,1},{1,2},{2,3}}, { {4,4} }), // 85
        makeAlgOpzx7({ 3, 4}, {{0,1},{1,2},{2,3}}, { {0,0},{4,4} }), // 86
        makeAlgOpzx7({ 3, 4}, {{0,1},{1,2},{2,3}}, { {1,0},{4,4} }), // 87
        makeAlgOpzx7({ 3, 4}, {{0,1},{1,2},{2,3}}, { {2,0},{4,4} }), // 88
        makeAlgOpzx7({ 2, 4}, {{0,1},{1,2},{3,4}}, { {0,0} }), // 89
        makeAlgOpzx7({ 2, 4}, {{0,1},{1,2},{3,4}}, { {1,0} }), // 90
        makeAlgOpzx7({ 2, 4}, {{0,1},{1,2},{3,4}}, { {3,3} }), // 91
        makeAlgOpzx7({ 2, 4}, {{0,1},{1,2},{3,4}}, { {0,0},{3,3} }), // 92
        makeAlgOpzx7({ 2, 4}, {{0,1},{1,2},{3,4}}, { {1,0},{3,3} }), // 93
        makeAlgOpzx7({ 2, 4}, {{0,1},{0,3},{1,2},{3,4}}, { {0,0} }), // 94
        makeAlgOpzx7({ 0, 3, 4}, {{1,2},{2,3}}, { {0,0} }), // 95
        makeAlgOpzx7({ 0, 3, 4}, {{1,2},{2,3}}, { {1,1} }), // 96
        makeAlgOpzx7({ 0, 3, 4}, {{1,2},{2,3}}, { {2,1} }), // 97
        makeAlgOpzx7({ 0, 3, 4}, {{1,2},{2,3}}, { {0,0},{1,1} }), // 98
        makeAlgOpzx7({ 0, 3, 4}, {{1,2},{2,3}}, { {0,0},{2,1} }), // 99
        makeAlgOpzx7({ 0, 3, 4}, { {1,2},{2,3} }, { {0,0},{4,4} }), // 100
        makeAlgOpzx7({ 0, 3, 4}, { {1,2},{2,3} }, { {0,0},{1,1},{4,4} }), // 101
        makeAlgOpzx7({ 0, 3, 4 }, { {1,2},{2,3} }, { {0,0},{2,1},{4,4} }), // 102
        makeAlgOpzx7({ 0, 3, 4}, { {1,3},{2,3} }, { {1,1} }), // 103
        makeAlgOpzx7({ 0, 3, 4 }, { {1,3},{2,3} }, { { 1, 1},{ 2, 2} }), // 104
        makeAlgOpzx7({ 1, 3, 4}, { {0,1},{2,3} }, { {0,0} }), // 105
        makeAlgOpzx7({ 1, 3, 4 }, { {0,1},{2,3} }, { {0,0}, {2,2} }), // 106
        makeAlgOpzx7({ 1, 2, 3, 4}, { {0,1} }, { {0,0} }), // 107
        makeAlgOpzx7({ 1, 2, 3, 4}, { {0,1} }, { {1,0} }), // 108
        makeAlgOpzx7({ 1, 2, 3, 4}, { {0,1},{0,2} }, { {0,0} }), // 109
        makeAlgOpzx7({ 1, 2, 3, 4 }, { {0,1},{0,2},{0,3} }, { {0,0} }), // 110
        makeAlgOpzx7({ 0, 1, 2, 3, 4 }, {}, { {0,0} }), // 111
        makeAlgOpzx7({ 0, 1, 2, 3, 4 }, {}, { {0,0}, {1,1}, {2,2}, {3,3}, {4,4} }), // 112
        makeAlgOpzx7({ 0, 1 }, { {0, 1}, {0, 2} }, { {0,0} }), // 113
        makeAlgOpzx7({ 1, 2, 3 }, { {0, 1}, {0, 2} }, { {0,0} }), // 114
        makeAlgOpzx7({ 6 }, { {0,1},{1,2},{2,3},{3,4},{4,5},{5,6} }, { {0,0} }), // 115
        makeAlgOpzx7({ 3, 6 }, { {0,1},{1,2},{2,3},{4,5},{5,6} }, { {0,0} }), // 116
        makeAlgOpzx7({ 3, 6 }, { {0,1},{1,3},{2,3},{4,6},{5,6} }, { {0,0} }), // 117
        makeAlgOpzx7({ 2, 4, 6 }, { {0,1},{1,2},{3,4},{5,6} }, { {0,0} }), // 118
        makeAlgOpzx7({ 2, 4, 6 }, { {0,1},{0,3},{1,2},{3,4},{5,6}}, {{0,0}}), // 119
        makeAlgOpzx7({ 1, 3, 5, 6 }, { {0,1},{2,3},{4,5} }, { {0,0} }), // 120
        makeAlgOpzx7({ 0, 1, 2, 3, 4, 5, 6 }, {}, { {0,0} }), // 121
        makeAlgOpzx7({ 7 }, { {0,1},{1,2},{2,3},{3,4},{4,5},{5,6},{6,7} }, { {0,0} }), // 122
        makeAlgOpzx7({ 3, 7 }, { {0,1},{1,2},{2,3},{4,5},{5,6},{6,7} }, { {0,0} }), // 123
        makeAlgOpzx7({ 3, 7 }, { {0,1},{0,2},{2,3},{4,6},{5,6},{6,7} }, { {0,0} }), // 124
        makeAlgOpzx7({ 2, 5, 7 }, { {0,1},{1,2},{3,4},{4,5},{6,7} }, { {0,0} }), // 125
        makeAlgOpzx7({ 2, 5, 7 }, { {0,2},{1,2},{3,5},{4,5},{6,7} }, { {0,0} }), // 126
        makeAlgOpzx7({ 1, 3, 5, 7 }, { {0,1},{2,3},{4,5},{6,7} }, { {0,0} }), // 127
        makeAlgOpzx7({ 1, 3, 5, 6, 7 }, { {0,1},{2,3},{4,5} }, { {0,0} }), // 128
        makeAlgOpzx7({ 0, 1, 2, 3, 4, 5, 6, 7 }, {}, { {0,0} }), // 129
} };

void Opzx7Core::prepare(double sampleRate) {
    if (sampleRate > 0.0) m_hostSampleRate = sampleRate;

    m_targetRate = getTargetRate(m_rateIndex);
    double target = m_targetRate;

    // 高速化のためのループアンローリング
    m_operators[0].prepare(1, target);
    m_operators[1].prepare(2, target);
    m_operators[2].prepare(3, target);
    m_operators[3].prepare(4, target);
    m_operators[4].prepare(5, target);
    m_operators[5].prepare(6, target);
    m_operators[6].prepare(7, target);
    m_operators[7].prepare(8, target);

    m_lfoPhase = 0.0;
    m_rateAccumulator = 1.0;
    m_amSmooth = 0.0f;

    m_lfo.prepare(target);
    m_ssgSwEnv256g.prepare(0, target);
    m_ssgSwPEnv256g.prepare(0, target);

    // オペレータにチップ全体のピッチ倍率の在りかを教える
    for (int i = 0; i < Opzx7PrValue::ops; ++i) {
        m_operators[i].setGlobalPitchRatioSource(&m_globalPitchRatio);
    }
    m_ampEnvG.prepare(target);
    m_ssgHwEnv.prepare(target);
    m_ssgHwPEnv.prepare(target);
}

void Opzx7Core::setCurveCore(CurveCore* p_curveCore)
{
    // 高速化のためのループアンローリング
    m_operators[0].setCurveCore(p_curveCore);
    m_operators[1].setCurveCore(p_curveCore);
    m_operators[2].setCurveCore(p_curveCore);
    m_operators[3].setCurveCore(p_curveCore);
    m_operators[4].setCurveCore(p_curveCore);
    m_operators[5].setCurveCore(p_curveCore);
    m_operators[6].setCurveCore(p_curveCore);
    m_operators[7].setCurveCore(p_curveCore);

    m_ampEnvG.setCurveCore(p_curveCore);
}

void Opzx7Core::setSampleRate(double sampleRate) {
    if (sampleRate > 0.0) {
        m_hostSampleRate = sampleRate;
    }
}

void Opzx7Core::setParameters(const SynthCoreParams& params) {
    // PARAM ENV / TAP PARAM SEQUENCER で置き換えた値 (置き換えが無ければ params.opzx7 そのもの)
    const auto& chipParams = paramModResolve(params, params.opzx7, m_modParams);

    m_level = chipParams.level;
    m_delaySeconds = chipParams.delay;

    m_algorithmParam = chipParams.algFb.algorithm; // Range: 0-27
    m_algEnvEnable = chipParams.algEnvEnable;
    m_algEnv.setParameters(chipParams.algEnv);
    m_algorithm = m_algEnvEnable ? algEnvAlgorithm() : m_algorithmParam;
    m_algorithmCodeBase = m_algorithm << m_algorithmCodeShift; // x16
    m_algMatrix = chipParams.algFb.matrix;

    // ユニゾン・ハーモニー用
    m_isMonoMode = params.monoMode;

    m_lfo.setParameters(chipParams.glLfo);
    m_ssgSwEnv256g.setParameters(chipParams.ssgSwEnv256g);
    m_ssgSwPEnv256g.setParameters(chipParams.ssgSwPEnv256g);
    m_ampEnvG.setParameters(chipParams.ampEnvG);
    m_wtMod.setParameters(chipParams.wtMod);
    m_wtAmpMod.setParameters(chipParams.wtAmpMod);
    m_ssgHwEnv.setParameters(chipParams.ssgHwEnv);
    m_ssgHwPEnv.setParameters(chipParams.ssgHwPEnv);

    m_panpot = chipParams.panpot.pan;
    m_panpot_enable = chipParams.panpot.enable;

    if (m_panpot_enable) {
        float pan = (float)(m_panpot + 1) / 33.0f;

        m_panpot_l_rate = 1.0f - pan;
        m_panpot_r_rate = pan;
    }
    else {
        m_panpot_l_rate = 1.0f;
        m_panpot_r_rate = 1.0f;
    }

    if (m_rateIndex != chipParams.quality.rate) {
        m_rateIndex = chipParams.quality.rate;

        m_targetRate = getTargetRate(m_rateIndex);
        double target = m_targetRate;

        // 高速化のためのループアンローリング
        m_operators[0].setSampleRate(target);
        m_operators[1].setSampleRate(target);
        m_operators[2].setSampleRate(target);
        m_operators[3].setSampleRate(target);
        m_operators[4].setSampleRate(target);
        m_operators[5].setSampleRate(target);
        m_operators[6].setSampleRate(target);
        m_operators[7].setSampleRate(target);

        m_lfo.updateTargetSampleRate(target);
        m_ssgSwEnv256g.updateTargetSampleRate(target);
        m_ssgSwPEnv256g.updateTargetSampleRate(target);
        m_ampEnvG.updateTargetSampleRate(target);
        m_ssgHwEnv.updateTargetSampleRate(target);
        m_ssgHwPEnv.updateTargetSampleRate(target);
    }

    m_quantizeSteps = getTargetBitDepth(chipParams.quality.bit);
	m_interpMode = chipParams.quality.interp;

    // 高速化のためのループアンローリング
    // FM のレートと DT を実機の値にするか (SETTINGS, 4.5.0)
    for (auto& op : m_operators) op.setHardwareValues(params.fmHwValues);

    m_operators[0].setParameters(chipParams.op[0], chipParams.algFb.feedback1);
    m_operators[0].setMonoMode(m_isMonoMode);
    m_operators[0].m_pitchResetOnLegato = params.pitchResetOnLegato;
    m_opMask[0] = chipParams.op[0].mask;
    m_operators[1].setParameters(chipParams.op[1], chipParams.algFb.feedback2);
    m_operators[1].setMonoMode(m_isMonoMode);
    m_operators[1].m_pitchResetOnLegato = params.pitchResetOnLegato;
    m_opMask[1] = chipParams.op[1].mask;
    m_operators[2].setParameters(chipParams.op[2], chipParams.algFb.feedback3);
    m_operators[2].setMonoMode(m_isMonoMode);
    m_operators[2].m_pitchResetOnLegato = params.pitchResetOnLegato;
    m_opMask[2] = chipParams.op[2].mask;
    m_operators[3].setParameters(chipParams.op[3], chipParams.algFb.feedback4);
    m_operators[3].setMonoMode(m_isMonoMode);
    m_operators[3].m_pitchResetOnLegato = params.pitchResetOnLegato;
    m_opMask[3] = chipParams.op[3].mask;
    m_operators[4].setParameters(chipParams.op[4], chipParams.algFb.feedback5);
    m_operators[4].setMonoMode(m_isMonoMode);
    m_operators[4].m_pitchResetOnLegato = params.pitchResetOnLegato;
    m_opMask[4] = chipParams.op[4].mask;
    m_operators[5].setParameters(chipParams.op[5], chipParams.algFb.feedback6);
    m_operators[5].setMonoMode(m_isMonoMode);
    m_operators[5].m_pitchResetOnLegato = params.pitchResetOnLegato;
    m_opMask[5] = chipParams.op[5].mask;
    m_operators[6].setParameters(chipParams.op[6], chipParams.algFb.feedback7);
    m_operators[6].setMonoMode(m_isMonoMode);
    m_operators[6].m_pitchResetOnLegato = params.pitchResetOnLegato;
    m_opMask[6] = chipParams.op[6].mask;
    m_operators[7].setParameters(chipParams.op[7], chipParams.algFb.feedback8);
    m_operators[7].setMonoMode(m_isMonoMode);
    m_operators[7].m_pitchResetOnLegato = params.pitchResetOnLegato;
    m_opMask[7] = chipParams.op[7].mask;

    // オペレーター単位のステレオ化 (4.5.0)
    m_stereo.setEnable(chipParams.opStereo);

    if (m_stereo.enable) {
        for (size_t i = 0; i < (size_t)Opzx7PrValue::ops; ++i) m_stereo.setOp(i, chipParams.op[i].stereo, m_targetRate);
    }

    // アルゴリズムに基づくルーティングのキャッシュを更新
    updateRoutingCache();

    // MUL/DET・FIX を鳴らしている最中にも反映する (SETTINGS)
    if ((params.liveDetune || m_paramModLive)) {
        for (auto& op : m_operators) op.refreshFrequency();
    }
}

void Opzx7Core::noteOn(float freq, float velocity, int midiNote, bool isLegato) {
    int noteNum = (int)(69.0 + 12.0 * std::log2(freq / 440.0));
    float gain = std::max(0.01f, velocity * 0.25f);

    // ユニゾン・ハーモニー用
    // ユニゾンデチューンの計算
    float finalFreq = m_unison.applyDetune(freq);

    m_noteFreq = finalFreq;
    const float phaseOffsetNorm = m_unison.getPhaseOffset();

    // ユニゾン・ハーモニー向けに変更
    // 計算した位相のズレをオペレータに渡す
    m_operators[0].setUnisonPhaseOffset(phaseOffsetNorm);
    m_operators[1].setUnisonPhaseOffset(phaseOffsetNorm);
    m_operators[2].setUnisonPhaseOffset(phaseOffsetNorm);
    m_operators[3].setUnisonPhaseOffset(phaseOffsetNorm);
    m_operators[4].setUnisonPhaseOffset(phaseOffsetNorm);
    m_operators[5].setUnisonPhaseOffset(phaseOffsetNorm);
    m_operators[6].setUnisonPhaseOffset(phaseOffsetNorm);
    m_operators[7].setUnisonPhaseOffset(phaseOffsetNorm);

    m_operators[0].noteOn(finalFreq, gain, noteNum, isLegato);
    m_operators[1].noteOn(finalFreq, gain, noteNum, isLegato);
    m_operators[2].noteOn(finalFreq, gain, noteNum, isLegato);
    m_operators[3].noteOn(finalFreq, gain, noteNum, isLegato);
    m_operators[4].noteOn(finalFreq, gain, noteNum, isLegato);
    m_operators[5].noteOn(finalFreq, gain, noteNum, isLegato);
    m_operators[6].noteOn(finalFreq, gain, noteNum, isLegato);
    m_operators[7].noteOn(finalFreq, gain, noteNum, isLegato);

    m_lfoPhase = 0.0;
    m_rateAccumulator = 0.0;
    m_interp.reset();
    m_interpR.reset();
 
    m_lfo.noteOn();
    m_ssgHwEnv.noteOn();
    m_ssgHwPEnv.noteOn();

    if (!isLegato) {
        m_stereo.reset();
        m_wtMod.reset();
        m_wtAmpMod.reset();

        if (!m_ampEnvG.isBypass()) {
            m_ampEnvGLevel = m_ampEnvG.noteOn();
        }

        if (!m_ssgSwEnv256g.isBypass()) {
            m_ssgSwEnv256g.noteOn();
        }

        if (m_algEnvEnable) m_algEnv.noteOn();

        if (!m_ssgSwPEnv256g.isBypass()) {
            m_ssgSwPEnv256g.noteOn();
        }
    }
}

void Opzx7Core::noteOff()
{
    m_operators[0].noteOff();
    m_operators[1].noteOff();
    m_operators[2].noteOff();
    m_operators[3].noteOff();
    m_operators[4].noteOff();
    m_operators[5].noteOff();
    m_operators[6].noteOff();
    m_operators[7].noteOff();

    if (!m_ampEnvG.isBypass()) {
        m_ampEnvG.noteOff();
    }

    if (!m_ssgSwEnv256g.isBypass()) {
        m_ssgSwEnv256g.noteOff();
    }

    if (m_algEnvEnable) m_algEnv.noteOff();

    if (!m_ssgSwPEnv256g.isBypass()) {
        m_ssgSwPEnv256g.noteOff();
    }
}

bool Opzx7Core::isPlaying() const
{
    // 回していないオペレーターは止まったまま進まないので、鳴り終わりの判定に入れない
    // (入れるとボイスが空かない。出力へ届かないので、外しても音は変わらない)
    for (int i = 0; i < Opzx7PrValue::ops; ++i) {
        if (m_opRun[(size_t)i] && m_operators[(size_t)i].isPlaying()) return true;
    }

    if (m_ampEnvG.isPlaying()) return true;
    if (m_ssgSwEnv256g.isPlaying()) return true;
    if (m_ssgSwPEnv256g.isPlaying()) return true;

    return false;
}

void Opzx7Core::setPitchBend(int pitchWheelValue)
{
    float norm = (float)(pitchWheelValue - 8192) / 8192.0f;
    float semitones = 2.0f;
    float ratio = std::pow(2.0f, (norm * semitones) / 12.0f);

    m_operators[0].setPitchBendRatio(ratio);
    m_operators[1].setPitchBendRatio(ratio);
    m_operators[2].setPitchBendRatio(ratio);
    m_operators[3].setPitchBendRatio(ratio);
    m_operators[4].setPitchBendRatio(ratio);
    m_operators[5].setPitchBendRatio(ratio);
    m_operators[6].setPitchBendRatio(ratio);
    m_operators[7].setPitchBendRatio(ratio);
}

void Opzx7Core::setModulationWheel(int wheelValue)
{
    m_modWheel = (float)wheelValue / 127.0f;

    m_wtMod.setModWheel((float)wheelValue / 127.0f);
    m_wtAmpMod.setModWheel((float)wheelValue / 127.0f);
}

float Opzx7Core::getSample()
{
    float l = 0.0f;
    float r = 0.0f;

    renderFrame(l, r);

    return m_stereo.enable ? (l + r) * 0.5f : l;
}

void Opzx7Core::renderFrame(float& outL, float& outR)
{
    // ALG ENV。鍵ごとに 1 サンプル進め、段の ALG が変わったら繋ぎ方を組み直す
    if (m_algEnvEnable) {
        m_algEnv.updateTargetSampleRate(m_hostSampleRate);
        m_algEnv.process();

        const int alg = algEnvAlgorithm();

        if (alg != m_algorithm) {
            m_algorithm = alg;
            m_algorithmCodeBase = m_algorithm << m_algorithmCodeShift;
            updateRoutingCache();
        }
    }

    const double targetRate = m_targetRate;

    // MODULATION の速度は搬送波に対する比なので、ノートの位相増分を渡す
    float notePhaseDelta = (float)(m_noteFreq / targetRate);
    double stepSize = targetRate / m_hostSampleRate;

    m_rateAccumulator += stepSize;

    float currentOut[Opzx7PrValue::ops];

    while (m_rateAccumulator >= 1.0)
    {
        m_rateAccumulator -= 1.0;

        m_prevSample = m_lastSample;

        // オペレータより先にチップ全体のピッチ倍率を確定させる
        updateGlobalPitchRatio(notePhaseDelta);

        m_lfo.getSample();
        updateGlobalLfoMod();

        currentOut[0] = 0.0f;
        currentOut[1] = 0.0f;
        currentOut[2] = 0.0f;
        currentOut[3] = 0.0f;
        currentOut[4] = 0.0f;
        currentOut[5] = 0.0f;
        currentOut[6] = 0.0f;
        currentOut[7] = 0.0f;

        // finalOut は左。右 (finalR) は OP STEREO が入っているときだけ使う
        float finalOut = 0.0f;
        float finalR = 0.0f;

        // =================================================================
        // オペレータの評価 (OP1からの正順で計算)
        // テンプレートを用いたループ展開 (Loop Unrolling) によりさらに高速化
        // =================================================================
        processAllOperators(std::make_index_sequence<Opzx7PrValue::ops>{}, currentOut, finalOut, finalR);

        // 生成中の波形の窓 (4.4.0)。オペレーターごとの音と、足しただけの音を写す
        if (m_probe != nullptr) {
            for (int i = 0; i < Opzx7PrValue::ops; ++i) m_probeOps[(size_t)i] = currentOut[i];

            m_probeRaw = finalOut * 2.0f;
            m_probeRawR = finalR * 2.0f;
        }

        // =================================================================
        // 履歴 (History) のシフト
        // =================================================================

        // 生配列から std::array へのコピー
        m_history1[0] = currentOut[0];
        m_history1[1] = currentOut[1];
        m_history1[2] = currentOut[2];
        m_history1[3] = currentOut[3];
        m_history1[4] = currentOut[4];
        m_history1[5] = currentOut[5];
        m_history1[6] = currentOut[6];
        m_history1[7] = currentOut[7];

        // 包絡は 1 サンプルに 1 回だけ進め、同じ倍率を左右へ掛ける
        auto applyGain = [&](float gain) {
            finalOut *= gain;
            finalR *= gain;
        };

        // SSGハードウェアエンベロープ(SsgHwEnv)処理
        applyGain(m_ssgHwEnv.process());

        // WT AMP MOD。速さは搬送波との比なので、ノートの位相増分を渡す。
        applyGain(m_wtAmpMod.process(notePhaseDelta));

        // チップ全体の AMP ENV 処理
        if (!m_ampEnvG.isBypass()) {
            m_ampEnvGLevel = m_ampEnvG.process(m_ampEnvGLevel);
            applyGain(m_ampEnvGLevel);
        }
        else {
            if (m_ampEnvG.isRelease()) m_ampEnvG.bypassedReleasedProcess();
        }

        // SSGソフトウェアエンベロープ(SsgSwEnv256)処理
        if (!m_ssgSwEnv256g.isBypass()) {
            applyGain(m_ssgSwEnv256g.process());
        }
        else {
            if (m_ssgSwEnv256g.isRelease()) m_ssgSwEnv256g.bypassedReleasedProcess();
        }

        applyGain(2.0f); // ゲイン補正

        // 量子化 (BIT)。Raw のときは quantizeSample が素通しする
        finalOut = quantizeSample(finalOut, m_quantizeSteps);

        m_lastSample = finalOut;
        m_interp.push(m_lastSample);
        m_interpR.push(m_stereo.enable ? quantizeSample(finalR, m_quantizeSteps) : m_lastSample);
    }

    // m_rateAccumulator は直近に生成したサンプルからの進み具合を
    // ソースサンプル単位 (0.0〜1.0) で保持しているので、そのまま補間係数になる。
    // prev→last を補間する形なので、出力はソース 1 サンプル分だけ遅れる。
    float fraction = (float)m_rateAccumulator;

    outL = m_interp.read(m_interpMode, fraction) * m_level;
    outR = m_stereo.enable ? m_interpR.read(m_interpMode, fraction) * m_level : outL;
}

void Opzx7Core::setPcmBuffer(int opIndex, std::vector<float>* pcmData)
{
    if (opIndex >= 0 && opIndex < Opzx7PrValue::ops) {
        m_operators[opIndex].setPcmBuffer(pcmData);
    }
}

void Opzx7Core::setWtBuffer(int opIndex, std::vector<float>* wtData)
{
    if (opIndex >= 0 && opIndex < Opzx7PrValue::ops) {
        m_operators[opIndex].setWtBuffer(wtData);
    }
}

void Opzx7Core::setWt2Buffer(int opIndex, std::vector<float>* wtData)
{
    if (opIndex >= 0 && opIndex < Opzx7PrValue::ops) {
        m_operators[opIndex].setWt2Buffer(wtData);
    }
}

void Opzx7Core::renderNextBlock(float* outR, float* outL, int startSample, int sampleIdx, bool& isActive)
{
    float sampleL = 0.0f;
    float sampleR = 0.0f;

    renderFrame(sampleL, sampleR);

    // OP STEREO が入っているときだけ、左右を別に写す
    if (m_stereo.enable) probeWriteStereo(sampleL, sampleR);
    else probeWrite(sampleL);

    // ユニゾン・ハーモニー向けに変更
    float basePanL = m_panpot_l_rate;
    float basePanR = m_panpot_r_rate;

    m_unison.applyPan(basePanL, basePanR);

    const float gainComp = m_unison.getGainComp();

    sampleL *= gainComp;
    sampleR *= gainComp;

    outL[startSample + sampleIdx] += sampleL * basePanL;
    outR[startSample + sampleIdx] += sampleR * basePanR;

    isActive = isPlaying() || m_probeHold;
}

void Opzx7Core::clearPcmBuffer(int opIndex) {
    if (opIndex >= 0 && opIndex < Opzx7PrValue::ops) {
        m_operators[opIndex].clearPcmBuffer();
    }
}

void Opzx7Core::clearWtBuffer(int opIndex) {
    if (opIndex >= 0 && opIndex < Opzx7PrValue::ops) {
        m_operators[opIndex].clearWtBuffer();
    }
}

void Opzx7Core::clearWt2Buffer(int opIndex) {
    if (opIndex >= 0 && opIndex < Opzx7PrValue::ops) {
        m_operators[opIndex].clearWt2Buffer();
    }
}
// ALG ENV が固定のアルゴリズムを切り替えていくときは、途中で使うかもしれないので全部残す
bool Opzx7Core::stageOpUsed(int op) const
{
    if (op < 0 || op >= Opzx7PrValue::ops) return false;

    return m_opRun[(size_t)op];
}

void Opzx7Core::updateRunningOps()
{
    if (m_algMatrix.mode != 1 && m_algEnvEnable) m_opRun.fill(true);
    else m_opRun = reachableOps(m_activeRoutings);
}

void Opzx7Core::updateRoutingCache()
{
    bool modeChanged = (m_algMatrix.mode != m_cachedAlgMode);
    bool algChanged = (m_algorithm != m_cachedAlgorithm);

    if (m_algMatrix.mode == 1) {
        Opzx7Core::AlgRouting customRouting;
        customRouting.out.fill(0.0f);
        for (auto& row : customRouting.mod) row.fill(0.0f);
        for (auto& row : customRouting.fbMod) row.fill(0.0f);

        // キャリアの設定
        for (int i = 0; i < Opzx7PrValue::ops; ++i) {
            if (m_algMatrix.isCarrier[i]) {
                customRouting.out[i] = 1.0f;
            }
        }

        // モジュレータの設定 (順方向)
        for (int src = 0; src < Opzx7PrValue::ops; ++src) {
            for (int dest = src + 1; dest < Opzx7PrValue::ops; ++dest) {
                if (m_algMatrix.mod[src][dest]) {
                    customRouting.mod[dest][src] = 1.0f;
                }
            }
        }

        // フィードバックの設定 (逆方向・自身)
        for (int src = 0; src < Opzx7PrValue::ops; ++src) {
            for (int dest = 0; dest <= src; ++dest) {
                if (m_algMatrix.fbMod[src][dest]) {
                    customRouting.fbMod[dest][src] = 1.0f;
                }
            }
        }

        applyRoutingToCache(customRouting);
        m_cachedAlgMode = 1;
    }
    else if (modeChanged || algChanged) {
        // マトリックスモードから戻ってきたか、アルゴリズムが変わった場合のみ更新
        m_cachedAlgMode = 0;
        m_cachedAlgorithm = m_algorithm;

        int algIndex = std::clamp(m_algorithm, 0, Opzx7PrValue::algorithms - 1);
        applyRoutingToCache(routings[algIndex]);
    }

    // ALG ENV の入り切りはつなぎ方を変えないので、毎回決め直す
    updateRunningOps();
}

void Opzx7Core::applyRoutingToCache(const AlgRouting& r)
{
    for (int i = 0; i < Opzx7PrValue::ops; ++i) {
        m_activeRoutings[i].modCount = 0;
        m_activeRoutings[i].fbModCount = 0;
        m_activeRoutings[i].outLevel = r.out[i];

        // 順方向
        for (int src = 0; src < Opzx7PrValue::ops; ++src) {
            if (r.mod[i][src] > 0.0f) {
                auto& conn = m_activeRoutings[i].mods[m_activeRoutings[i].modCount++];
                conn.srcOp = src; conn.amount = r.mod[i][src]; conn.isForward = true;
            }
        }
        // 逆方向(FB)
        for (int src = 0; src < Opzx7PrValue::ops; ++src) {
            if (r.fbMod[i][src] > 0.0f) {
                auto& conn = m_activeRoutings[i].fbMods[m_activeRoutings[i].fbModCount++];
                conn.srcOp = src; conn.amount = r.fbMod[i][src]; conn.isForward = false;
            }
        }
    }
}

template<size_t I>
inline void Opzx7Core::processSingleOperator(float* currentOut, float& finalOut, float& finalR)
{
    // 出力へ届かないオペレーターは回さない (4.5.0)。届く OP はどれもこの OP を読まないので、
    // 音は変わらない
    if (!m_opRun[I]) return;

    float modulator = 0.0f;
    float fbModulator = 0.0f;
    const auto& routing = m_activeRoutings[I];

    // 1. 通常の変調入力 (接続されているもの"だけ"を処理)
    for (int m = 0; m < routing.modCount; ++m) {
        const auto& conn = routing.mods[m];
        float srcVal = conn.isForward ? currentOut[conn.srcOp] : m_history1[conn.srcOp];
        modulator += srcVal * conn.amount;
    }

    // 2. フィードバック変調入力
    for (int f = 0; f < routing.fbModCount; ++f) {
        const auto& conn = routing.fbMods[f];
        float averageFb = m_operators[conn.srcOp].getFeedbackAverage();
        fbModulator += averageFb * conn.amount;
    }

    // 3. オペレータを計算
    // 生成中の波形の窓 (4.4.0)。変調前の音を見るときは、変調を入れずに回す
    if (m_probeNoMod) {
        modulator = 0.0f;
        fbModulator = 0.0f;
    }

    m_operators[I].getSample(currentOut[I], modulator, fbModulator, m_lfo, m_glMod, m_modWheel);

    if (m_opMask[I]) currentOut[I] = 0.0f;

    // 4. そのまま FinalOutput へ加算
    if (!m_stereo.enable) {
        finalOut += currentOut[I] * routing.outLevel;
        return;
    }

    // オペレーター単位のステレオ化 (4.5.0)。変調は currentOut を読むので、ここで位置を付けても変わらない
    if (routing.outLevel > 0.0f) m_stereo.add(I, currentOut[I] * routing.outLevel, finalOut, finalR);
}

// グローバル LFO の倍率。以前は 8 つのオペレーターがそれぞれ同じ式で解いていた (4.5.0)
void Opzx7Core::updateGlobalLfoMod()
{
    // グローバル AM (最大 96dB の減衰)。揺れ幅が 0 のときは 1 倍なので pow を省く
    m_glMod.amGain = 1.0f;

    if (m_lfo.am.enable) {
        const float amDb = m_lfo.value.am * m_lfo.am.depthDb;

        if (amDb != 0.0f) m_glMod.amGain = std::pow(10.0f, -amDb / 20.0f);
    }

    // オペレーターの LFO の PM が切のときの音程。グローバル PM とモジュレーションホイール
    float cents = 0.0f;

    if (m_lfo.pm.enable) cents += m_lfo.value.pm * m_lfo.pm.depthCent;

    cents += m_lfo.value.pm * (m_modWheel * 200.0f);

    m_glMod.pitchRatio = (cents != 0.0f) ? std::pow(2.0f, cents / 1200.0f) : 1.0f;
}

// ALG ENV のいまの段の ALG。値は番号なので丸めて、ALG の範囲へ収める
int Opzx7Core::algEnvAlgorithm() const
{
    return std::clamp((int)std::lround(m_algEnv.value()), 0, Opzx7PrValue::algorithms - 1);
}
