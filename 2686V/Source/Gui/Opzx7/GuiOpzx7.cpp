#include <vector>

#include "Shared/Core/Editor/EditorGuiValues.h"
#include "Shared/Core/Editor/EditorGuiText.h"
#include "./GuiOpzx7.h"

#include "Shared/Core/Gui/GuiRefresh.h"

#include "Shared/Core/Io/ParamFile.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat qualityFormat{ "quality", 1 };
	const Io::ParamFormat opzx7Format{ "opzx7", 1 };
	const Io::ParamFormat opzx7OpFormat{ "opzx7Op", 1 };
	const Io::ParamFormat pcmPlayFormat{ "pcmPlay", 1 };
}

#include "Shared/Gui/Components/AlgMatrix/GuiFmAlgMatrixText.h"
#include "Shared/Gui/Components/AlgMatrix/FmAlgFbFile.h"
#include "Shared/Gui/Components/WavePreview/WavePreviewSource.h"

#include "../../Core/Processor/PluginProcessor.h"
#include "../../Core/Editor/PluginEditor.h"

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "Shared/Processor/Opzx7/ProcessorOpzx7Keys.h"
#include "Shared/Processor/Opzx7/ProcessorOpzx7Values.h"
#include "Shared/Effect/Envelope/Amp/Opzx7Adddr/EnvOpzx7AdddrParams.h"
#include "Shared/Core/Const/ConstMmlKeys.h"
#include "Shared/Core/Const/ConstMmlValues.h"
#include "Shared/Core/Const/ConstGlobal.h"

#include "../../Core/Fm/FmRegisterConverter.h"
#include "../../Core/Fm/FmMmlFormatter.h"

#include "Shared/Core/Gui/GuiGraphValues.h"
#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Gui/Const/GuiOpzx7Values.h"
#include "Shared/Gui/Const/GuiOpzx7Text.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "./GuiOpzx7Helpers.h"

#include "../../Core/Processor/PluginProcessorStateKey.h"
#include "../../Core/Gui/GuiPluginContext.h"

static std::vector<SelectItem> opzx7AlgItems = {
    {.name = "000: <OPX-00> / 4OP", .value = 1 },
    {.name = "001: <OPX-01> / 4OP", .value = 2 },
    {.name = "002: <OPX-02> / 4OP", .value = 3 },
    {.name = "003: <OPX-03> / 4OP", .value = 4 },
    {.name = "004: <OPX-04> / 4OP", .value = 5 },
    {.name = "005: <OPX-05> / 4OP", .value = 6 },
    {.name = "006: <OPX-06> / 2OPx2", .value = 7 },
    {.name = "007: <OPX-07> / 2OPx2", .value = 8 },
    {.name = "008: <OPX-08> / 4OP", .value = 9 },
    {.name = "009: <OPX-09> / 4OP", .value = 10 },
    {.name = "010: <OPX-10> / 4OP", .value = 11 },
    {.name = "011: <OPX-11> / 4OP", .value = 12 },
    {.name = "012: <OPX-12> / 4OP", .value = 13 },
    {.name = "013: <OPX-13> / 4OP", .value = 14 },
    {.name = "014: <OPX-14> / 4OP", .value = 15 },
    {.name = "015: <OPX-15> / 4OP", .value = 16 },
    {.name = "016: <OPX-16> / 3OP", .value = 17 },
    {.name = "017: <OPX-17> / 3OP", .value = 18 },
    {.name = "018: <OPX-18> / 3OP", .value = 19 },
    {.name = "019: <OPX-19> / 3OP", .value = 20 },
    {.name = "020: <OPX-20> / 3OP", .value = 21 },
    {.name = "021: <OPX-21> / 3OP", .value = 22 },
    {.name = "022: <OPX-22> / 3OP", .value = 23 },
    {.name = "023: <OPX-23> / 3OP", .value = 24 },
    {.name = "024: <OPX-24> / 2OP", .value = 25 },
    {.name = "025: <OPX-25> / 2OP", .value = 26 },
    {.name = "026: <OPX-26> / 2OP", .value = 27 },
    {.name = "027: <OPX-27> / 2OP", .value = 28 },
    {.name = "028: <MA7-00> / 2OP", .value = 29 },
    {.name = "029: <MA7-01> / 2OP", .value = 30 },
    {.name = "030: <MA7-02> / 2OPx2", .value = 31 },
    {.name = "031: <MA7-03> / 4OP", .value = 32 },
    {.name = "032: <MA7-04> / 4OP", .value = 33 },
    {.name = "033: <MA7-05> / 2OPx2", .value = 34 },
    {.name = "034: <MA7-06> / 4OP", .value = 35 },
    {.name = "035: <MA7-07> / 4OP", .value = 36 },
    {.name = "036: <OPS-00> / 6OP", .value = 37 },
    {.name = "037: <OPS-01> / 6OP", .value = 38 },
    {.name = "038: <OPS-02> / 3OPx2", .value = 39 },
    {.name = "039: <OPS-03> / 3OPx2", .value = 40 },
    {.name = "040: <OPS-04> / 2OPx3", .value = 41 },
    {.name = "041: <OPS-05> / 2OPx3", .value = 42 },
    {.name = "042: <OPS-06> / 6OP", .value = 43 },
    {.name = "043: <OPS-07> / 6OP", .value = 44 },
    {.name = "044: <OPS-08> / 6OP", .value = 45 },
    {.name = "045: <OPS-09> / 6OP", .value = 46 },
    {.name = "046: <OPS-10> / 6OP", .value = 47 },
    {.name = "047: <OPS-11> / 6OP", .value = 48 },
    {.name = "048: <OPS-12> / 6OP", .value = 49 },
    {.name = "049: <OPS-13> / 6OP", .value = 50 },
    {.name = "050: <OPS-14> / 6OP", .value = 51 },
    {.name = "051: <OPS-15> / 6OP", .value = 52 },
    {.name = "052: <OPS-16> / 6OP", .value = 53 },
    {.name = "053: <OPS-17> / 6OP", .value = 54 },
    {.name = "054: <OPS-18> / 6OP", .value = 55 },
    {.name = "055: <OPS-19> / 6OP", .value = 56 },
    {.name = "056: <OPS-20> / 6OP", .value = 57 },
    {.name = "057: <OPS-21> / 6OP", .value = 58 },
    {.name = "058: <OPS-22> / 6OP", .value = 59 },
    {.name = "059: <OPS-23> / 6OP", .value = 60 },
    {.name = "060: <OPS-24> / 6OP", .value = 61 },
    {.name = "061: <OPS-25> / 6OP", .value = 62 },
    {.name = "062: <OPS-26> / 6OP", .value = 63 },
    {.name = "063: <OPS-27> / 6OP", .value = 64 },
    {.name = "064: <OPS-28> / 6OP", .value = 65 },
    {.name = "065: <OPS-29> / 6OP", .value = 66 },
    {.name = "066: <OPS-30> / 6OP", .value = 67 },
    {.name = "067: <OPS-31> / 6OP", .value = 68 },
    {.name = "068: <OPZX7S-000> / 1OP", .value = 69 },
    {.name = "069: <OPZX7S-001> / 1OPx2", .value = 70 },
    {.name = "070: <OPZX7S-002> / 2OPx2", .value = 71 },
    {.name = "071: <OPZX7S-003> / 4OP", .value = 72 },
    {.name = "072: <OPZX7S-004> / 6OP", .value = 73 },
    {.name = "073: <OPZX7S-005> / 6OP", .value = 74 },
    {.name = "074: <OPZX7S-006> / 6OP", .value = 75 },
    {.name = "075: <OPZX7S-007> / 6OP", .value = 76 },
    {.name = "076: <OPZX7S-008> / 6OP", .value = 77 },
    {.name = "077: <OPZX7S-009> / 6OP", .value = 78 },
    {.name = "078: <OPZX7S-010> / 5OP", .value = 79 },
    {.name = "079: <OPZX7S-011> / 5OP", .value = 80 },
    {.name = "080: <OPZX7S-012> / 5OP", .value = 81 },
    {.name = "081: <OPZX7S-013> / 5OP", .value = 82 },
    {.name = "082: <OPZX7S-014> / 5OP", .value = 83 },
    {.name = "083: <OPZX7S-015> / 5OP", .value = 84 },
    {.name = "084: <OPZX7S-016> / 5OP", .value = 85 },
    {.name = "085: <OPZX7S-017> / 5OP", .value = 86 },
    {.name = "086: <OPZX7S-018> / 5OP", .value = 87 },
    {.name = "087: <OPZX7S-019> / 5OP", .value = 88 },
    {.name = "088: <OPZX7S-020> / 5OP", .value = 89 },
    {.name = "089: <OPZX7S-021> / 5OP", .value = 90 },
    {.name = "090: <OPZX7S-022> / 5OP", .value = 91 },
    {.name = "091: <OPZX7S-023> / 5OP", .value = 92 },
    {.name = "092: <OPZX7S-024> / 5OP", .value = 93 },
    {.name = "093: <OPZX7S-025> / 5OP", .value = 94 },
    {.name = "094: <OPZX7S-026> / 5OP", .value = 95 },
    {.name = "095: <OPZX7S-027> / 5OP", .value = 96 },
    {.name = "096: <OPZX7S-028> / 5OP", .value = 97 },
    {.name = "097: <OPZX7S-029> / 5OP", .value = 98 },
    {.name = "098: <OPZX7S-030> / 5OP", .value = 99 },
    {.name = "099: <OPZX7S-031> / 5OP", .value = 100 },
    { .name = "100: <OPZX7S-032> / 5OP", .value = 101 },
    { .name = "101: <OPZX7S-033> / 5OP", .value = 102 },
    { .name = "102: <OPZX7S-034> / 5OP", .value = 103 },
    { .name = "103: <OPZX7S-035> / 5OP", .value = 104 },
    { .name = "104: <OPZX7S-036> / 5OP", .value = 105 },
    { .name = "105: <OPZX7S-037> / 5OP", .value = 106 },
    { .name = "106: <OPZX7S-038> / 5OP", .value = 107 },
    { .name = "107: <OPZX7S-039> / 5OP", .value = 108 },
    { .name = "108: <OPZX7S-040> / 5OP", .value = 109 },
    { .name = "109: <OPZX7S-041> / 5OP", .value = 110 },
    { .name = "110: <OPZX7S-042> / 5OP", .value = 111 },
    { .name = "111: <OPZX7S-043> / 5OP", .value = 112 },
    { .name = "112: <OPZX7S-044> / 5OP", .value = 113 },
    { .name = "113: <OPZX7S-045> / 3OP", .value = 114 },
    { .name = "114: <OPZX7S-046> / 4OP", .value = 115 },
    { .name = "115: <OPZX7S-047> / 7OP", .value = 116 },
    { .name = "116: <OPZX7S-048> / 7OP", .value = 117 },
    { .name = "117: <OPZX7S-049> / 7OP", .value = 118 },
    { .name = "118: <OPZX7S-050> / 7OP", .value = 119 },
    { .name = "119: <OPZX7S-051> / 7OP", .value = 120 },
    { .name = "120: <OPZX7S-052> / 7OP", .value = 121 },
    { .name = "121: <OPZX7S-053> / 7OP", .value = 122 },
    { .name = "122: <OPZX7S-054> / 8OP", .value = 123 },
    { .name = "123: <OPZX7S-055> / 8OP", .value = 124 },
    { .name = "124: <OPZX7S-056> / 8OP", .value = 125 },
    { .name = "125: <OPZX7S-057> / 8OP", .value = 126 },
    { .name = "126: <OPZX7S-058> / 8OP", .value = 127 },
    { .name = "127: <OPZX7S-059> / 8OP", .value = 128 },
    { .name = "128: <OPZX7S-060> / 8OP", .value = 129 },
    { .name = "129: <OPZX7S-061> / 8OP", .value = 130 },
};

static std::vector<SelectItem> multems = {
    { .name = " 0: x  0.5",    .value =  1 },
    { .name = " 1: x  0.891",  .value =  2 },
    { .name = " 2: x  1",      .value =  3 },
    { .name = " 3: x  1.414",  .value =  4 },
    { .name = " 4: x  1.498",  .value =  5 },
    { .name = " 5: x  1.581",  .value =  6 },
    { .name = " 6: x  1.781",  .value =  7 },
    { .name = " 7: x  2",      .value =  8 },
    { .name = " 8: x  3",      .value =  9 },
    { .name = " 9: x  4",      .value = 10 },
    { .name = "10: x  5",      .value = 11 },
    { .name = "11: x  6",      .value = 12 },
    { .name = "12: x  7",      .value = 13 },
    { .name = "13: x  8",      .value = 14 },
    { .name = "14: x  9",      .value = 15 },
    { .name = "15: x 10",      .value = 16 },
    { .name = "16: x 11",      .value = 17 },
    { .name = "17: x 12",      .value = 18 },
    { .name = "18: x 13",      .value = 19 },
    { .name = "19: x 14",      .value = 20 },
    { .name = "20: x 15",      .value = 21 },
    { .name = "21: Use Ratio", .value = 22 }
};

static std::vector<SelectItem> lfoShapeItems = {
    {.name = "0: Sine",                .value = 1 },
    {.name = "1: Saw Up",              .value = 2 },
    {.name = "2: Saw Down",            .value = 3 },
    {.name = "3: Square",              .value = 4 },
    {.name = "4: Triangle",            .value = 5 },
    {.name = "5: Sample & Hold",       .value = 6 },
    {.name = "6: Saw Down & One Shot", .value = 7 },
    {.name = "7: Triangle & One Shot", .value = 8 },
};

static std::vector<SelectItem> opnaSeItems = {
    {.name = "0: Normal",                      .value = 1 },
    {.name = "1: Saw Down",                    .value = 2 },
    {.name = "2: Saw Down & Hold",             .value = 3 },
    {.name = "3: Triangle",                    .value = 4 },
    {.name = "4: Alternative Saw Down & Hold", .value = 5 },
    {.name = "5: Saw Up",                      .value = 6 },
    {.name = "6: Saw Up & Hold",               .value = 7 },
    {.name = "7: Triangle Invert",             .value = 8 },
    {.name = "8: Alternative Saw Up & Hold",   .value = 9 },
};

static std::vector<SelectItem> opzx7WsItems = {
    {.name = "00 [MA-7:00]Sine/OPZ(TX81Z) W1",               .value = 1},
    {.name = "01 [MA-7:01]Half Sine",                        .value = 2},
    {.name = "02 [MA-7:02]Abs Sine",                         .value = 3},
    {.name = "03 [MA-7:03]Quadra Abs Half Sin",              .value = 4},
    {.name = "04 [MA-7:04]Alt Sine",                         .value = 5},
    {.name = "05 [MA-7:05]Alt Abs Sine",                     .value = 6},
    {.name = "06 [MA-7:06]Square",                           .value = 7},
    {.name = "07 [MA-7:07]Log Saw",                          .value = 8},
    {.name = "08 [MA-7:08]Pudding Sine",                     .value = 9},
    {.name = "09 [MA-7:09]Half Pudding Sine",                .value = 10},
    {.name = "10 [MA-7:10]Abs Pudding Sine",                 .value = 11},
    {.name = "11 [MA-7:11]Quad Abs Pudding Sine",            .value = 12},
    {.name = "12 [MA-7:12]Mini Alt Sine",                    .value = 13},
    {.name = "13 [MA-7:13]Mini Alt Abs Sine",                .value = 14},
    {.name = "14 [MA-7:14]Half Square",                      .value = 15},
    {.name = u8"15 ★★ WT File",                   .value = 16},
    {.name = "16 [MA-7:16]Triangle",                         .value = 17},
    {.name = "17 [MA-7:17]Half Triangle",                    .value = 18},
    {.name = "18 [MA-7:18]Abs Triangle",                     .value = 19},
    {.name = "19 [MA-7:19]Quad Abs Triangle",                .value = 20},
    {.name = "20 [MA-7:20]Alt Triangle",                     .value = 21},
    {.name = "21 [MA-7:21]Alt Abs Triangle",                 .value = 22},
    {.name = "22 [MA-7:22]Quad Half Square",                 .value = 23},
    {.name = u8"23 ★★ WT2 File",                  .value = 24},
    {.name = "24 [MA-7:24]Diagram",                          .value = 25},
    {.name = "25 [MA-7:25]Half Diagram",                     .value = 26},
    {.name = "26 [MA-7:26]Abs Half Saw Up",                  .value = 27},
    {.name = "27 [MA-7:27]Quad Abs Half Saw Up",             .value = 28},
    {.name = "28 [MA-7:28]Alt Diagram",                      .value = 29},
    {.name = "29 [MA-7:29]Alt Quad Abs Half Saw Up",         .value = 30},
    {.name = "30 [MA-7:30]Quad Square",                      .value = 31},
    {.name = u8"31 ★★ PCM(Audio) File",           .value = 32},
    {.name = "32 [EX000]Alternating Abs Sine",      .value = 33},
    {.name = "33 [EX001]Derived Square",            .value = 34},
    {.name = "34 [EX002]Saw Down",                  .value = 35},
    {.name = "35 [EX003]Saw Up",                    .value = 36},
    {.name = "36 [EX004]Saw + Sine",                .value = 37},
    {.name = "37 [EX005]Pulse 25%",                 .value = 38},
    {.name = "38 [EX006]Pulse 12.5%",               .value = 39},
    {.name = "39 [EX007]Pulse 6.25%",               .value = 40},
    {.name = "40 [EX008]Round Square",              .value = 41},
    {.name = "41 [EX009]Impulse Train",             .value = 42},
    {.name = "42 [EX010]Comb / Multi-pulse",        .value = 43},
    {.name = "43 [EX011]Resonant Saw (Low)",        .value = 44},
    {.name = "44 [EX012]Resonant Saw (High)",       .value = 45},
    {.name = "45 [EX013]Resonant Triangle",         .value = 46},
    {.name = "46 [EX014]Bulb Sine",                 .value = 47},
    {.name = "47 [EX015]Double Hump",               .value = 48},
    {.name = "48 [EX016]Pseudo Voice Formant 1",    .value = 49},
    {.name = "49 [EX017]Pseudo Voice Formant 2",    .value = 50},
    {.name = "50 [EX018]Metallic 1",                .value = 51},
    {.name = "51 [EX019]Metallic 2",                .value = 52},
    {.name = "52 [EX020]Noise-Like",                .value = 53},
    {.name = "53 [EX021]PD Resonance",              .value = 54},
    {.name = "54 [EX022]PD Resonance High",         .value = 55},
    {.name = "55 [EX023]4-Step Sine",               .value = 56},
    {.name = "56 [EX024]8-Step Sine",               .value = 57},
    {.name = "57 [EX025]Wavefolded Sine (Soft)",    .value = 58},
    {.name = "58 [EX026]Wavefolded Sine (Hard)",    .value = 59},
    {.name = "59 [EX027]Bitwise XOR Fractal",       .value = 60},
    {.name = "60 [EX028]Bitwise AND Texture",       .value = 61},
    {.name = "61 [EX029]Self-Modulated Sine(FB=1)", .value = 62},
    {.name = "62 [EX030]Self-Modulated Sine(FB=2)", .value = 63},
    {.name = "63 [EX031]OPZ(TX81Z) W2",             .value = 64},
    {.name = "64 [EX032]OPZ(TX81Z) W3",             .value = 65},
    {.name = "65 [EX033]OPZ(TX81Z) W4",             .value = 66},
    {.name = "66 [EX034]OPZ(TX81Z) W5",             .value = 67},
    {.name = "67 [EX035]OPZ(TX81Z) W6",             .value = 68},
    {.name = "68 [EX036]OPZ(TX81Z) W7",             .value = 69},
    {.name = "69 [EX037]OPZ(TX81Z) W8",             .value = 70},
    {.name = "70 [EX038]Cubic Triangle",            .value = 71},
    {.name = "71 [EX039]Inverse Circle",            .value = 72},
    {.name = "72 [EX040]Exponential Spike",         .value = 73},
    {.name = u8"73 ★★ PSG/SSG",                     .value = 74},
};

// 音色モードの端折り方 (4.5.0)。値は CPV::Pcm::ToneFit の並び
static std::vector<SelectItem> pcmToneFitItems()
{
    return {
        {.name = I18n::pick(u8"間引き", u8"Decimate"), .value = 1 },
        {.name = I18n::pick(u8"スライス", u8"Slice"), .value = 2 },
        {.name = I18n::pick(u8"圧縮(平均値)", u8"Compress (mean)"), .value = 3 },
        {.name = I18n::pick(u8"圧縮(中央値)", u8"Compress (median)"), .value = 4 },
        {.name = I18n::pick(u8"ピーク", u8"Peak"), .value = 5 },
        {.name = I18n::pick(u8"周期平均", u8"Cycle average"), .value = 6 },
        {.name = I18n::pick(u8"倍音抽出", u8"Harmonics"), .value = 7 }
    };
}

// 1 秒モードで、区間が 1 秒より長いとき・短いときのまとめ方 (4.5.0)。
// 値は CPV::Pcm::OneSecLong / OneSecShort の並び
static std::vector<SelectItem> pcmOneSecLongItems()
{
    return {
        {.name = I18n::pick(u8"間引き", u8"Decimate"), .value = 1 },
        {.name = I18n::pick(u8"スライス", u8"Slice"), .value = 2 }
    };
}

static std::vector<SelectItem> pcmOneSecShortItems()
{
    return {
        {.name = I18n::pick(u8"拡張", u8"Stretch"), .value = 1 },
        {.name = I18n::pick(u8"繰り返し", u8"Repeat"), .value = 2 },
        {.name = I18n::pick(u8"無音", u8"Silence"), .value = 3 }
    };
}

static std::vector<SelectItem> ksModeItems = {
    {.name = "0: MA7", .value = 1 },
    {.name = "1: OPZ", .value = 2 },
    {.name = "2: OPS", .value = 3 }
};

static std::vector<SelectItem> kslMA7Items = {
    {.name = "KSL: 0 OFF",         .value = 1},
    {.name = "KSL: 1 (1.5dB/oct)", .value = 2},
    {.name = "KSL: 2 (3.0dB/oct)", .value = 3},
    {.name = "KSL: 3 (6.0db/oct)", .value = 4}
};

static std::vector<SelectItem> ksCurveItems = {
    {.name = "0: -LIN", .value = 1 },
    {.name = "1: -EXP", .value = 2 },
    {.name = "2: +EXP", .value = 3 },
    {.name = "3: +LIN", .value = 4 }
};

// 言語で名前が変わるので、静的な置き場には持たない。プログラムが
// 始まる前に作ると、言語が決まる前の文字列で固まってしまう。
static std::vector<SelectItem> algModeItems()
{
    return {
        {.name = I18n::pick(u8"0: 組み込みアルゴリズム", u8"0: Built-in algorithm"), .value = 1 },
        {.name = I18n::pick(u8"1: アルゴリズムマトリックス", u8"1: Algorithm matrix"), .value = 2 }
    };
}

GuiOpzx7::GuiOpzx7(const GuiContext& context) :
    GuiBase(context),
    mainGroup(context),
    presetName(context),
    algFbCat(context),
    algModeSelector(context),
    algMatrixComp(context, Opzx7PrValue::ops), // 引数でオペレータ数を渡す
    algGraphAutoHeightBtn(context),
    algMatrixEditBtn(context),
    algMatrixDialog(algMatrixComp, Opzx7PrValue::ops),
    levelComponent(context),
    qualityComponent(context),
    algSelector(context),
    algFbSep(context),
    feedbackTarget(context),
    feedbackSlider(context),
    feedbackNudge(context),
    panCat(context),
    panpotEnableToggle(context),
    panpotSlider(context),
    panToLBtn(context),
    panToCBtn(context),
    panToRBtn(context),
    opStereoToggle(context),
    glLfo(context),
    ampEnvComponent(context),
    modComponent(context),
    ampModComponent(context),
    ssgHwEnv(context),
    ssgHwPEnv(context),
    ssgSwEnv256g(context),
    ssgSwPEnv256g(context),
    unisonComponent(context),
    utilityCat(context),
    opIeToggle(context),
    chIeToggle(context),
    pathRoot(context),
    ampMajorCat(context),
    pitchMajorCat(context),
    tapMajorCat(context),
    tapAmpSeq(context, GuiComponentTapSeq::Kind::Amp),
    tapPitchSeq(context, GuiComponentTapSeq::Kind::Pitch),
    tapParamSeq(context, ParamModCatalog::opzx7()),
    paramEnvMajorCat(context),
    paramEnv(context, GuiComponentParamEnv::channelSpec(ParamModCatalog::opzx7(), Opzx7PrValue::ops)),
    importFmBtn(context),
    broadcastLevelButton(context),
    copyOpParamBtn(context),
    copyOpFromSlider(context),
    copyOpToSlider(context),
    ieOpLfo(context),
    ieOpDetune(context),
    ieOpPitchEnv(context),
    ieOpSsgSwEnv256(context),
    ieOpSsgSwPEnv256(context),
    ieOpSsgHwPEnv(context),
    ieOpWtAmpMod(context),
    ieOpSsgHwEnv(context),
    ieOpWtMod(context),
    ieOpPcmPlay(context),
	ieOpChParam(context),
    targerOpSlider(context),
    uSep003(context),
    ieAlgFb(context),
    ieAmpEnvG(context),
    ieSsgHwEnv(context),
    ieSsgHwPEnv(context),
    ieWtMod(context),
    ieWtAmpMod(context),
    ieSsgSwEnv256(context),
    ieSsgSwPEnv256g(context),
    ieLfo(context),
    ieUnison(context),
    ieQuality(context),
    ieChParam(context),
    opNameLabel(context),
    opTargetSeparator(context),
    colAmp(context),
    colWs(context),
    colSsgHwEnv(context),
    colSsgSwEnv256(context),
    colAmpMod(context),
    colPitchEnv(context),
    colSsgHwPEnv(context),
    colSsgSwPEnv256(context),
    colMod(context),
    colKs(context),
    colParamEnv(context),
    colTapParam(context),
    colLfo(context),
    colMask(context),
    opSsgWave(context),
    mulDetune(context),
    catAmp(context),
    tl(context),
    ar(context),
    d1r(context),
    d1l(context),
    d2r(context),
    rr(context),
    ksCat(context),
    ksEn(context),
    ksMode(context),
    ksrMA7(context),
    kslMA7(context),
    ksrOPZ(context),
    kslOPZ(context),
    ksBp(context),
    ksLc(context),
    ksRc(context),
    ksLd(context),
    ksRd(context),
    ksRs(context),
    catOptional(context),
    bypass(context),
    fix(context),
    catWaveShape(context),
    ws(context),
    wsSeparator(context),
    pcmFixedSpeedSeparator(context),
    pcmToneSeparator(context),
    pcmOneSecSeparator(context),
    pcmLoopPointSeparator(context),
    wsPreview(context),
    loadPcmBtn(context),
    clearPcmBtn(context),
    pcmFileNameLabel(context),
    loopCount(context),
    loopCountButtons(context),
    speed(context),
    pcmOffset(context),
    pcmRatio(context),
    pcmFixedSpeed(context),
    pcmTone(context),
    pcmToneFit(context),
    pcmOneSec(context),
    pcmOneSecLong(context),
    pcmOneSecShort(context),
    loopPointEnable(context),
    loopPointStart(context),
    loopPointEnd(context),
    loadWtBtn(context),
    clearWtBtn(context),
    wtFileNameLabel(context),
    loadWt2Btn(context),
    clearWt2Btn(context),
    wt2FileNameLabel(context),
    catSsgEnv(context),
    se(context),
    seFreq(context),
    sePreview(context),
    lfo(context),
    pitchEnv(context),
	ssgSwEnv256(context),
    ssgSwPEnv256(context),
        ssgHwPEnvOp(context),
        wtAmpModOp(context),
        opParamEnv(context, GuiComponentParamEnv::opSpec(ParamModCatalog::opzx7(), 63.0f)),
        opTapParam(context, ParamModCatalog::opzx7(), true),
        algEnv(context, Opzx7PrValue::algorithms),
        ssgHwEnvOp(context),
        wtModOp(context),
    catPanner(context),
    stereoPan(context),
    stereoDepth(context),
    stereoUseWidth(context),
    stereoWidth(context),
    catMask(context),
    mask(context),
    mmlSeparator(context),
    mml(context),
    rgEn(context),
    rgSeparator(context),
    rgAr(context),
    rgD1r(context),
    rgD2r(context),
    rgD1l(context),
    rgRr(context),
    rgTl(context),
    optionalSeparator(context),
    sus(context),
    opDelay(context),
    opDelayNudge(context),
    opDelaySeparator(context),
    xof(context),
    kor(context),
    alSeparator(context),
    alToggle(context),
    alEnable(context),
    attackLevel(context),
    midiComponent(context),
    editComponent(context),
    opEditComponent(context),
    gGraph(),
    gGraphBtnAmp(context),
    gGraphBtnSsg256(context),
    gGraphBtnSsgP256(context),
    gGraphBtnParam(context),
    gGraphSeparator(context),
    graphBtnAmp(context),
    graphBtnPitch(context),
    graphBtnSsg256(context),
    graphBtnSsgP256(context),
    graphBtnParam(context),
    cells{ GuiTargetCell(context), GuiTargetCell(context), GuiTargetCell(context), GuiTargetCell(context), GuiTargetCell(context), GuiTargetCell(context), GuiTargetCell(context), GuiTargetCell(context) },
    bigCell(context)
{
    setFocusContainerType(FocusContainerType::keyboardFocusContainer);

}

float GuiOpzx7::getFeedbackValue(int opIndex) const
{
    static const juce::String keys[] = { CPK::Fm::fb1, CPK::Fm::fb2, CPK::Fm::fb3, CPK::Fm::fb4,
                                         CPK::Fm::fb5, CPK::Fm::fb6, CPK::Fm::fb7, CPK::Fm::fb8 };

    if (opIndex < 0 || opIndex >= Opzx7PrValue::ops) return 0.0f;

    auto* v = ctx.apvts.getRawParameterValue(Opzx7PrKey::prefix + keys[opIndex]);

    return (v != nullptr) ? v->load() : 0.0f;
}

void GuiOpzx7::setFeedbackValue(int opIndex, float value)
{
    static const juce::String keys[] = { CPK::Fm::fb1, CPK::Fm::fb2, CPK::Fm::fb3, CPK::Fm::fb4,
                                         CPK::Fm::fb5, CPK::Fm::fb6, CPK::Fm::fb7, CPK::Fm::fb8 };

    if (opIndex < 0 || opIndex >= Opzx7PrValue::ops) return;

    if (auto* p = ctx.apvts.getParameter(Opzx7PrKey::prefix + keys[opIndex])) {
        p->setValueNotifyingHost(p->convertTo0to1(value));
    }
}

void GuiOpzx7::resetFeedbackValue(int opIndex)
{
    static const juce::String keys[] = { CPK::Fm::fb1, CPK::Fm::fb2, CPK::Fm::fb3, CPK::Fm::fb4,
                                         CPK::Fm::fb5, CPK::Fm::fb6, CPK::Fm::fb7, CPK::Fm::fb8 };

    if (opIndex < 0 || opIndex >= Opzx7PrValue::ops) return;

    if (auto* p = ctx.apvts.getParameter(Opzx7PrKey::prefix + keys[opIndex])) {
        p->setValueNotifyingHost(p->getDefaultValue());
    }
}

void GuiOpzx7::rebindFeedback()
{
    static const juce::String keys[] = { CPK::Fm::fb1, CPK::Fm::fb2, CPK::Fm::fb3, CPK::Fm::fb4,
                                         CPK::Fm::fb5, CPK::Fm::fb6, CPK::Fm::fb7, CPK::Fm::fb8 };

    const int idx = juce::jlimit(0, Opzx7PrValue::ops - 1, (int)feedbackTarget.getValue() - 1);

    feedbackSlider.getSlider().rebind(Opzx7PrKey::prefix + keys[idx]);

    refreshFeedbackValues();
}

void GuiOpzx7::refreshFeedbackValues()
{
    feedbackValues.labels.clear();
    feedbackValues.values.clear();

    for (int i = 0; i < Opzx7PrValue::ops; ++i) {
        feedbackValues.labels.push_back("OP" + juce::String(i + 1));
        feedbackValues.values.push_back(getFeedbackValue(i));
    }

    feedbackValues.selected = juce::jlimit(0, Opzx7PrValue::ops - 1, (int)feedbackTarget.getValue() - 1);
    feedbackValues.decimals = Global::floatDecimalPlaces;
    feedbackValues.repaint();
}

void GuiOpzx7::setup()
{
    p_curveCore = pluginOf(ctx).getCurveCore();

    auto setupPanBtn = [this](GuiTextButton& btn, const juce::String& text, int& tabOrder)
        {
            mainGroup.contentCanvas.addAndMakeVisible(btn);
            btn.setButtonText(text);
            btn.setWantsKeyboardFocus(true);
            btn.setExplicitFocusOrder(++tabOrder);
        };

    // このタブ(Component)がキーボードフォーカスを受け取れるようにする
    setWantsKeyboardFocus(true);

    const juce::String code = Opzx7PrKey::prefix;
    int tabOrder = 1;

    mainGroup.setup(*this, Opzx7GuiText::Group::mainGroup);

    presetName.setupComponent(*this, tabOrder, pluginOf(ctx).presetName, code);

    levelComponent.setupComponent(mainGroup.contentCanvas, tabOrder, code);

    qualityComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    algFbCat.setupHwCategory({ .parent = mainGroup.contentCanvas, .title = Opzx7GuiText::Category::algFb, .detailVisible = true, .enableChangeDetailVisible = true });

    algModeSelector.setup({ .parent = mainGroup.contentCanvas, .id = "", .title = "Mode", .items = algModeItems(), .isReset = false });
    algModeSelector.setWantsKeyboardFocus(true);
    algModeSelector.setExplicitFocusOrder(++tabOrder);
    algModeSelector.onChange = [this] {
        int mode = algModeSelector.getSelectedItemIndex();

        editorOf(ctx).resized();

        pluginOf(ctx).setOpzx7AlgMode(mode);
        };

    int initialMode = pluginOf(ctx).getOpzx7AlgMode();
    algModeSelector.setSelectedItemIndex(initialMode, juce::dontSendNotification);

    mainGroup.contentCanvas.addAndMakeVisible(&algGraphComp);
    mainGroup.contentCanvas.addAndMakeVisible(&algStaticGraphComp);
    algStaticGraphComp.opTip = NameLabel::opTips(ctx, opLabels());
    algGraphComp.setOpTip(NameLabel::opTips(ctx, opLabels()));
    algMatrixComp.opTip = NameLabel::opTips(ctx, opLabels());

    AlgMatrixState initialState = pluginOf(ctx).getOpzx7AlgMatrix();
    algMatrixComp.setState(initialState);
    algGraphComp.updateState(initialState);

    algMatrixComp.onMatrixChanged = [this](const AlgMatrixState& state) {
        algGraphComp.updateState(state);
        algMatrixDialog.updateGraph(state);

        pluginOf(ctx).setOpzx7AlgMatrix(state);

        updateAlgorithmMatrixDisplay();
        };

    // マトリックスを開くボタン。押すとダイアログで編集し、閉じるとメイングループの OP 図へ反映する
    // OP 図の高さをつながり方に合わせ直すボタン (4.5.0)。幅と高さ・文字の大きさは「編集」と同じ
    algGraphAutoHeightBtn.setup({ .parent = mainGroup.contentCanvas, .title = FmAlgMatrixText::autoHeight,
        .font = juce::Font(juce::FontOptions(GuiFmAlgMatrixDialog::editButtonFontSize, juce::Font::bold)),
        .textColor = GuiColor::AlgMatrix::AutoHeightButtonText, .textOnColor = GuiColor::AlgMatrix::AutoHeightButtonText,
        .bgColor = GuiColor::AlgMatrix::AutoHeightButtonBg, .isReset = false });
    algGraphAutoHeightBtn.setWantsKeyboardFocus(true);
    algGraphAutoHeightBtn.setExplicitFocusOrder(++tabOrder);
    algGraphAutoHeightBtn.onClick = [this] { algGraphComp.resetHeight(); };

    algMatrixEditBtn.setup({ .parent = mainGroup.contentCanvas, .title = Opzx7GuiText::Utility::algMatrixEdit,
        .font = juce::Font(juce::FontOptions(GuiFmAlgMatrixDialog::editButtonFontSize, juce::Font::bold)),
        .textColor = GuiColor::AlgMatrix::EditButtonText, .textOnColor = GuiColor::AlgMatrix::EditButtonText,
        .bgColor = GuiColor::AlgMatrix::EditButtonBg, .isReset = false });
    algMatrixEditBtn.setWantsKeyboardFocus(true);
    algMatrixEditBtn.setExplicitFocusOrder(++tabOrder);
    algMatrixEditBtn.onClick = [this] { algMatrixDialog.open(editorOf(ctx)); };

    algMatrixDialog.onClosed = [this] { algGraphComp.updateState(algMatrixComp.getState()); };

    // OP 図の高さ (4.5.0)。つながり方に合わせて変わり、下端のつまみで決めることもできる。
    // 決めた高さは画面を閉じても覚えておく。変わったら組み直す
    algGraphComp.setUserHeight((int)pluginOf(ctx).apvts.state.getProperty(GuiFmAlgGraphView::heightStateKey, 0));
    algGraphComp.onLayoutHeightChanged = [this] { editorOf(ctx).resized(); };
    algGraphComp.onUserHeightChanged = [this](int height) {
        pluginOf(ctx).apvts.state.setProperty(GuiFmAlgGraphView::heightStateKey, height, nullptr);
        };

    algSelector.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Fm::alg, .title = Opzx7GuiText::Fm::alg, .items = opzx7AlgItems, .isReset = true });
    algSelector.setWantsKeyboardFocus(true);
    algSelector.setExplicitFocusOrder(++tabOrder);
    algSelector.onChange = [this] {
        updateAlgorithmDisplay();
        };

    algFbSep.setupComponent(mainGroup.contentCanvas);

    // OP ごとにつまみを並べる代わりに、対象を選ぶつまみと値のつまみを 1 組ずつ置く。
    // 並びは 対象 → 値 → 各 OP の値。
    feedbackTarget.setup({ .parent = mainGroup.contentCanvas, .title = "FB.TARGET", .isReset = false });
    feedbackTarget.setRange(1.0, (double)Opzx7PrValue::ops, 1.0);
    feedbackTarget.setNumDecimalPlacesToDisplay(0);
    feedbackTarget.setWantsKeyboardFocus(true);
    feedbackTarget.setExplicitFocusOrder(++tabOrder);
    feedbackTarget.onValueChange = [this] { rebindFeedback(); };

    // 繋ぐ先は対象のつまみが決める。ここで空の名前へ繋ぎに行くと、無いパラメータを指して JUCE が止まる。
    feedbackSlider.setupComponent(mainGroup.contentCanvas, "", Opzx7GuiText::Fm::fb, tabOrder, std::nullopt, std::nullopt, false);
    feedbackSlider.getSlider().onValueChange = [this] { refreshFeedbackValues(); };

    feedbackNudge.setupComponent(mainGroup.contentCanvas, feedbackSlider.getSlider(), tabOrder);

    mainGroup.contentCanvas.addAndMakeVisible(feedbackValues);

    // onValueChange は値が変わらないと呼ばれないので、最初の束縛はここで明示的に行う。
    feedbackTarget.setValue(1, juce::dontSendNotification);

    rebindFeedback();

    // ALG ENV。FEEDBACK の下
    algEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder, algEnv.spec(Opzx7PrValue::algorithms).tableKey + "_ENABLE", "Enable", true);
    algEnv.category().onImport = [this] { algEnv.importParams(); };
    algEnv.category().onExport = [this] { algEnv.exportParams(); };
    algEnv.watchFlag([this] { updateStereoEnabled(); });

    panCat.setupHwCategory({ .parent = mainGroup.contentCanvas, .title = Opzx7GuiText::Category::panpot, .enableChangeDetailVisible = true });

    panpotEnableToggle.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::panpot_en, .title = Opzx7GuiText::Fm::panpotEnable, .isReset = true });
    panpotEnableToggle.setWantsKeyboardFocus(true);
    panpotEnableToggle.setExplicitFocusOrder(++tabOrder);

    panpotSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::panpot, .title = Opzx7GuiText::Fm::panpot, .isReset = true });
    panpotSlider.setWantsKeyboardFocus(true);
    panpotSlider.setExplicitFocusOrder(++tabOrder);

    panToLBtn.setup(GuiTextButton::Config{ .parent = mainGroup.contentCanvas, .id = "", .title = Opzx7GuiText::Fm::Pan::l, .isReset = false });
    panToLBtn.setWantsKeyboardFocus(true);
    panToLBtn.setExplicitFocusOrder(++tabOrder);
    panToLBtn.onClick = [this]() {
        panpotEnableToggle.setToggleState(true, juce::sendNotification);
        panpotSlider.setValue(0, juce::sendNotification);
        };

    panToCBtn.setup(GuiTextButton::Config{ .parent = mainGroup.contentCanvas, .id = "", .title = Opzx7GuiText::Fm::Pan::c, .isReset = false });
    panToCBtn.setWantsKeyboardFocus(true);
    panToCBtn.setExplicitFocusOrder(++tabOrder);
    panToCBtn.onClick = [this]() {
        panpotEnableToggle.setToggleState(false, juce::sendNotification);
        panpotSlider.setValue(15, juce::sendNotification);
        };

    panToRBtn.setup(GuiTextButton::Config{ .parent = mainGroup.contentCanvas, .id = "", .title = Opzx7GuiText::Fm::Pan::r, .isReset = false });
    panToRBtn.setWantsKeyboardFocus(true);
    panToRBtn.setExplicitFocusOrder(++tabOrder);
    panToRBtn.onClick = [this]() {
        panpotEnableToggle.setToggleState(true, juce::sendNotification);
        panpotSlider.setValue(31, juce::sendNotification);
        };

    // オペレーター単位のステレオ化 (4.5.0)
    opStereoToggle.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Fm::opStereo, .title = Opzx7GuiText::Fm::opStereo, .isReset = true });
    opStereoToggle.setWantsKeyboardFocus(true);
    opStereoToggle.setExplicitFocusOrder(++tabOrder);
    opStereoToggle.watchToggle([this] { updateStereoEnabled(); });

    glLfo.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    ampEnvComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    modComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    ampModComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    ssgHwEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    ssgHwPEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    ssgSwEnv256g.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::ssgSwEnv256 + CPK::bypass, "Bypass");
    ssgSwPEnv256g.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::ssgSwPEnv256 + CPK::bypass, "Bypass");

    setupGlobalGraph();

    unisonComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    midiComponent.setupComponent(mainGroup.contentCanvas, tabOrder);

    // EDIT。Level -> All Ch などは UTILITY からここへ移した
    editComponent.setupComponent({
        .parent = mainGroup.contentCanvas,
        .code = code,
        .opGroups = GuiComponentEdit::opzx7Groups(),
        .onDuplicateOps = [this](const GuiComponentEdit::OpGroup& from, const GuiComponentEdit::OpGroup& to) {
            duplicateOpsParams(from, to);
            },
        .setMovedVisible = [this](bool visible) {
            broadcastLevelButton.setVisible(visible);
            copyOpParamBtn.setVisible(visible);
            copyOpFromSlider.setVisibleWithLabel(visible);
            copyOpToSlider.setVisibleWithLabel(visible);
            },
        .layoutMoved = [this](juce::Rectangle<int>& r) {
            layoutMain({ .mainRect = r, .component = &broadcastLevelButton });
            layoutMain({ .mainRect = r, .component = &copyOpParamBtn });
            layoutMain({ .mainRect = r, .label = &copyOpFromSlider.label, .component = &copyOpFromSlider });
            layoutMain({ .mainRect = r, .label = &copyOpToSlider.label, .component = &copyOpToSlider });
            },
        }, tabOrder);

    // 大区分。音量と音程にかかわる区分を、それぞれまとめて畳めるようにする。
    // 最初は閉じておく。
    ampMajorCat.setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = CoreGuiText::MajorCategory::ampEnv, .enableChangeDetailVisible = true });
    pitchMajorCat.setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = CoreGuiText::MajorCategory::pitchEnv, .enableChangeDetailVisible = true });

    // [[TAP SEQUENCER]]
    tapMajorCat.setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = CoreGuiText::MajorCategory::tapSeq, .enableChangeDetailVisible = true });
    tapAmpSeq.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    tapAmpSeq.category().onImport = [this] { tapAmpSeq.importParams(); };
    tapAmpSeq.category().onExport = [this] { tapAmpSeq.exportParams(); };
    tapPitchSeq.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    tapPitchSeq.category().onImport = [this] { tapPitchSeq.importParams(); };
    tapPitchSeq.category().onExport = [this] { tapPitchSeq.exportParams(); };
    tapParamSeq.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    tapParamSeq.category().onImport = [this] { tapParamSeq.importParams(); };
    tapParamSeq.category().onExport = [this] { tapParamSeq.exportParams(); };

    // [[PARAM ENV]] の大区分。チャンネルの PARAM ENV[256] (4.3.0)
    paramEnvMajorCat.setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = CoreGuiText::MajorCategory::paramEnv, .enableChangeDetailVisible = true });
    paramEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder, ParamEnv::keys().enable, "Enable", true);
    paramEnv.category().onImport = [this] { paramEnv.importParams(); };
    paramEnv.category().onExport = [this] { paramEnv.exportParams(); };

    // OPNA / OPN / OPL / OPL3 / OPM のパラメータファイルを、OPZX7S の設定へ直して読み込む
    importFmBtn.setup({ .parent = mainGroup.contentCanvas, .title = "[IM]FM Params", .bgColor = GuiColor::Button::CopyBg });
    importFmBtn.setWantsKeyboardFocus(true);
    importFmBtn.setExplicitFocusOrder(++tabOrder);
    importFmBtn.onClick = [this] { importFmParams(); };

    utilityCat.setupOtherCategory({ .parent = mainGroup.contentCanvas, .title = Opzx7GuiText::Category::util, .enableChangeDetailVisible = true });
    opIeToggle.setupComponent(mainGroup.contentCanvas, "OP IM/EX", tabOrder);
    chIeToggle.setupComponent(mainGroup.contentCanvas, "CH IM/EX", tabOrder);

    // 音声・波形ファイルの場所をどこからの相対で書くか (環境設定)
    pathRoot.setupComponent(mainGroup.contentCanvas, tabOrder);

    broadcastLevelButton.setup({ .parent = mainGroup.contentCanvas, .title = Opzx7GuiText::Utility::bcLevel, .textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::MovedButtonBg });
    broadcastLevelButton.setWantsKeyboardFocus(true);
    broadcastLevelButton.setExplicitFocusOrder(++tabOrder);
    broadcastLevelButton.onClick = [this] {
        float level = levelComponent.getLevel();

        editorOf(ctx).breadcastLevel(level);
        };


    copyOpParamBtn.setup({ .parent = mainGroup.contentCanvas, .title = "Duplicate Op Params", .textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::MovedButtonBg });
    copyOpParamBtn.setWantsKeyboardFocus(true);
    copyOpParamBtn.setExplicitFocusOrder(++tabOrder);
    copyOpParamBtn.onClick = [this] {
        int from = copyOpFromSlider.getValue() - 1;
        int to = copyOpToSlider.getValue() - 1;

        editorOf(ctx).copyOpzx7OpParams(from, to);

        // コピー先でロードしていたPCMファイル・波形メモリファイルをアンロードする
        pluginOf(ctx).unloadOpzx7PcmFile(to);
        pluginOf(ctx).unloadOpzx7WtFile(to);
        pluginOf(ctx).unloadOpzx7Wt2File(to);
        };

    copyOpFromSlider.setup({ .parent = mainGroup.contentCanvas, .title = "FROM", .isReset = false });
    copyOpFromSlider.setRange(1.0, (double)Opzx7PrValue::ops, 1.0);
    copyOpFromSlider.setNumDecimalPlacesToDisplay(0);
    copyOpFromSlider.setValue(1, juce::sendNotification);
    copyOpFromSlider.setWantsKeyboardFocus(true);
    copyOpFromSlider.setExplicitFocusOrder(++tabOrder);
    copyOpFromSlider.onValueChange = [this] {
        int from = copyOpFromSlider.getValue() - 1;
        int to = copyOpToSlider.getValue() - 1;

        copyOpParamBtn.setEnabled(from != to);
        };

    copyOpToSlider.setup({ .parent = mainGroup.contentCanvas, .title = "TO", .isReset = false });
    copyOpToSlider.setRange(1.0, (double)Opzx7PrValue::ops, 1.0);
    copyOpToSlider.setNumDecimalPlacesToDisplay(0);
    copyOpToSlider.setValue(2, juce::sendNotification);
    copyOpToSlider.setWantsKeyboardFocus(true);
    copyOpToSlider.setExplicitFocusOrder(++tabOrder);
    copyOpToSlider.onValueChange = [this] {
        int from = copyOpFromSlider.getValue() - 1;
        int to = copyOpToSlider.getValue() - 1;

        copyOpParamBtn.setEnabled(from != to);
        };


    ieOpLfo.setupComponentOp(mainGroup.contentCanvas, tabOrder, "OP LFO");
    ieOpLfo.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOpLfoParam(opIndex); };
    ieOpLfo.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportOpLfoParam(opIndex); };

    ieOpDetune.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Detune");
    ieOpDetune.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importDetuneParam(opIndex); };
    ieOpDetune.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportDetuneParam(opIndex); };

    ieOpPitchEnv.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Pitch Env");
    ieOpPitchEnv.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importPitchEnvParam(opIndex); };
    ieOpPitchEnv.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportPitchEnvParam(opIndex); };


    ieOpSsgSwEnv256.setupComponentOp(mainGroup.contentCanvas, tabOrder, "SSG SW E256");
    ieOpSsgSwEnv256.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importSsgSwEnv256Param(opIndex); };
    ieOpSsgSwEnv256.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportSsgSwEnv256Param(opIndex); };

    ieOpSsgSwPEnv256.setupComponentOp(mainGroup.contentCanvas, tabOrder, "SSG SW P256");
    ieOpSsgSwPEnv256.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importSsgSwPEnv256Param(opIndex); };
    ieOpSsgSwPEnv256.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportSsgSwPEnv256Param(opIndex); };
    ieOpSsgHwPEnv.setupComponentOp(mainGroup.contentCanvas, tabOrder, "SSG HW PEnv");
    ieOpSsgHwPEnv.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOpSsgHwPEnvParam(opIndex); };
    ieOpSsgHwPEnv.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportOpSsgHwPEnvParam(opIndex); };
    ieOpWtAmpMod.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Amp Mod");
    ieOpWtAmpMod.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOpWtAmpModParam(opIndex); };
    ieOpWtAmpMod.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportOpWtAmpModParam(opIndex); };
    ieOpSsgHwEnv.setupComponentOp(mainGroup.contentCanvas, tabOrder, "SSG HW Env");
    ieOpSsgHwEnv.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOpSsgHwEnvParam(opIndex); };
    ieOpSsgHwEnv.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportOpSsgHwEnvParam(opIndex); };
    ieOpWtMod.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Modulation");
    ieOpWtMod.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOpWtModParam(opIndex); };
    ieOpWtMod.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportOpWtModParam(opIndex); };

    ieOpPcmPlay.setupComponentOp(mainGroup.contentCanvas, tabOrder, "PCM Play");
    ieOpPcmPlay.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOpPcmPlayParam(opIndex); };
    ieOpPcmPlay.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportOpPcmPlayParam(opIndex); };

    ieOpChParam.setupComponentOp(mainGroup.contentCanvas, tabOrder, "OP Params");
    ieOpChParam.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOpChParam(opIndex); };
    ieOpChParam.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportOpChParam(opIndex); };

    uSep003.setupComponent(mainGroup.contentCanvas);

    // TARGET。設定ひとそろいの帯へ置く。値が動いたら束縛と枠線を付け替える。
    targerOpSlider.setup({ .parent = *this, .title = "TARGET", .isReset = false });
    targerOpSlider.setRange(1.0, (double)Opzx7PrValue::ops, 1.0);
    targerOpSlider.setNumDecimalPlacesToDisplay(0);
    targerOpSlider.setWantsKeyboardFocus(true);
    targerOpSlider.setExplicitFocusOrder(++tabOrder);
    targerOpSlider.onValueChange = [this] { applyOpTarget(); };

    // ALG/FB (マトリックス) のパラメータファイル (4.5.0)。形は OPZX7 と OP24 で同じ
    ieAlgFb.setupComponent(mainGroup.contentCanvas, tabOrder, "ALG/FB");
    ieAlgFb.bindCategory(algFbCat);
    ieAlgFb.onClickImport = [this] {
        FmAlgFbFile::importWithBrowser(ctx, algFbCat, algMatrixComp,
            [this](int op, std::optional<float> value) {
                if (value.has_value()) setFeedbackValue(op, *value);
                else resetFeedbackValue(op);
            },
            [this] {
            // 読んだつながりで鳴るよう、モードをアルゴリズムマトリックスへ切り替える
            algModeSelector.setSelectedItemIndex(1, juce::sendNotificationSync);

            refreshFeedbackValues();

            if (algMatrixComp.onMatrixChanged) algMatrixComp.onMatrixChanged(algMatrixComp.getState());
            });
    };
    ieAlgFb.onClickExport = [this] {
        FmAlgFbFile::exportWithBrowser(ctx, algFbCat, algMatrixComp, [this](int op) { return getFeedbackValue(op); });
    };

    ieAmpEnvG.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Amp Env", ampEnvComponent);
    ieSsgHwEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG HW Env", ssgHwEnv);
    ieSsgHwPEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG HW PEnv", ssgHwPEnv);
    ieWtMod.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Modulation", modComponent);
    ieWtAmpMod.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Amp Mod", ampModComponent);

    ieSsgSwEnv256.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG SW E256", ssgSwEnv256g);
    ieSsgSwPEnv256g.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG SW P256", ssgSwPEnv256g);

    ieLfo.setupComponentFor(mainGroup.contentCanvas, tabOrder, "LFO", glLfo);

    ieUnison.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Unison", unisonComponent);

    ieQuality.setupComponent(mainGroup.contentCanvas, tabOrder, "Quality");
    ieQuality.onClickImport = [this] { importQualityParam(); };
    ieQuality.onClickExport = [this] { exportQualityParam(); };

    ieChParam.setupComponent(mainGroup.contentCanvas, tabOrder, "CH Params");
    ieChParam.onClickImport = [this] { importChParam(); };
    ieChParam.onClickExport = [this] { exportChParam(); };

    // 区分の見出しの右クリックの IMPORT / EXPORT を、UTILITY の [IM] / [EX] とつなぐ。
    // 部品ごと渡したもの (setupComponentFor) は、そこでつないである。
    ieQuality.bindCategory(qualityComponent.category());
    ieOpPitchEnv.bindCategory(pitchEnv.category());
    ieOpSsgSwEnv256.bindCategory(ssgSwEnv256.category());
    ieOpSsgSwPEnv256.bindCategory(ssgSwPEnv256.category());
    ieOpSsgHwPEnv.bindCategory(ssgHwPEnvOp.category());
    ieOpWtAmpMod.bindCategory(wtAmpModOp.category());
    ieOpSsgHwEnv.bindCategory(ssgHwEnvOp.category());
    ieOpWtMod.bindCategory(wtModOp.category());
    ieOpLfo.bindCategory(lfo.category());
    ieOpDetune.bindCategory(mulDetune.category());


    // Operators
    const juce::String opCode = code + CPK::op;

    // ---- 上の絵と、下の設定 ----
    //
    // 絵はオペレータの数だけ。WS の波形とエンベロープを積む。
    // 設定はひとそろいだけ置き、TARGET で
    // 指し先を切り替える。
    // TARGET の大きな枠。押しても何もしない (見るだけ)
    bigCell.setup(*this, -1, "", true);
    bigCell.setActive(true);

    for (int i = 0; i < Opzx7PrValue::ops; ++i)
    {
        cells[(size_t)i].setup(*this, i, "", true);
        cells[(size_t)i].useNameLabels(opLabels());
        cells[(size_t)i].onSelect = [this](int index) {
            targerOpSlider.setValue(index + 1, juce::sendNotification);
            };
    }

    // 区分は縦に積まず、横へ並べる。1 列 1 区分が基本。
    stripViewport.setViewedComponent(&stripCanvas, false);
    // 帯の枠の無いところを右クリックすると、枠のチェックリストを出す (4.5.0)
    groupFolds.attachStrip(stripViewport);
    stripViewport.setScrollBarsShown(false, true);
    stripViewport.setScrollBarThickness(CoreGuiValue::ScrollBar::horizontal);
    stripViewport.setOpaque(false);

    addAndMakeVisible(stripViewport);

    colAmp.setup(stripCanvas, juce::String("") + "AMP ENV / OPTIONAL / SSG ENVELOPE");
    colWs.setup(stripCanvas, juce::String("") + "WAVE SHAPE");
    colSsgHwEnv.setup(stripCanvas, juce::String("") + "SSG HW AMP ENV");
    colSsgSwEnv256.setup(stripCanvas, juce::String("") + "SSG SW AMP ENV[256]");
    colAmpMod.setup(stripCanvas, juce::String("") + "WT AMP MOD");
    colPitchEnv.setup(stripCanvas, juce::String("") + "PITCH ENV");
    colSsgHwPEnv.setup(stripCanvas, juce::String("") + "SSG HW PITCH ENV");
    colSsgSwPEnv256.setup(stripCanvas, juce::String("") + "SSG SW PITCH ENV[256]");
    colMod.setup(stripCanvas, juce::String("") + "WT PITCH MOD");
    colKs.setup(stripCanvas, juce::String("") + "KEY SCALE / MUL/DET / FIX");
    colParamEnv.setup(stripCanvas, juce::String("") + "PARAM ENV");
    colTapParam.setup(stripCanvas, juce::String("") + "TAP PARAM SEQUENCER");
    colLfo.setup(stripCanvas, juce::String("") + "LFO");
    colMask.setup(stripCanvas, juce::String("") + "MASK / MML");

    // 今どのオペレータを触っているか。名前は rebind で入れ替える。
    opNameLabel.setup(*this, opLabels(), true, tabOrder);

    opTargetSeparator.setupComponent(*this);
    opTargetBoard.setupComponent(*this);

    // どのエンベロープを映すかの切り替え。TARGET のすぐ右へ置く。
    auto setupModeBtn = [this, &tabOrder](GuiToggleButton& btn, const juce::String& text,
        GuiEnvGraphMode mode) {
        btn.setup({ .parent = *this, .title = text, .isReset = false, .isResized = false, .isRadio = true });
        btn.setWantsKeyboardFocus(true);
        btn.setExplicitFocusOrder(++tabOrder);
        btn.onClick = [this, mode] { this->setGraphMode(mode); };
        };

    setupModeBtn(graphBtnAmp, "AMP", GuiEnvGraphMode::Amp);
    setupModeBtn(graphBtnPitch, "PIT", GuiEnvGraphMode::Pitch);
    setupModeBtn(graphBtnSsg256, "S256", GuiEnvGraphMode::SsgSw256);
    setupModeBtn(graphBtnSsgP256, "P256", GuiEnvGraphMode::SsgSwP256);
    setupModeBtn(graphBtnParam, "PRM", GuiEnvGraphMode::ParamEnv256);

    // 枠を全て開く「<>」・全て閉じる「><」。切り替えの右に置く
    groupFolds.setupButtons(*this, tabOrder);

    graphBtnAmp.setToggleState(true, juce::dontSendNotification);

    // 組み立ての間だけ 1 番のオペレータへ繋いでおく。
    // 実際の指し先は、組み上がったあと rebind で入れ替える。
    const int i = 0;

    juce::String paramPrefix = opCode + juce::String(i);

    mulDetune.setupComponent(colKs.contentCanvas, paramPrefix, tabOrder, true);

    catAmp.setupHwCategory({ .parent = colAmp.contentCanvas, .title = Opzx7GuiText::Category::ampEnv, .detailVisible = true, .enableChangeDetailVisible = true });

    rgEn.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgEn, .title = Opzx7GuiText::Fm::Op::RgEn, .isReset = true });
    rgEn.setWantsKeyboardFocus(true);
    rgEn.setExplicitFocusOrder(++tabOrder);
    rgEn.onStateChange = [this] {
        const int op = currentOp();

        updateOpGraph(op); // RG_ENを切り替えるときにアンプエンベロープの内容を切り替える
        editorOf(ctx).resized();
        };

		rgSeparator.setupComponent(colAmp.contentCanvas);

    rgAr.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgAr, .title = Opzx7GuiText::Fm::Op::Ar, .isReset = true });
    rgAr.setWantsKeyboardFocus(true);
    rgAr.setExplicitFocusOrder(++tabOrder);

    rgD1r.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgD1r, .title = Opzx7GuiText::Fm::Op::D1r, .isReset = true });
    rgD1r.setWantsKeyboardFocus(true);
    rgD1r.setExplicitFocusOrder(++tabOrder);

    rgD1l.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgD1l, .title = Opzx7GuiText::Fm::Op::D1l, .isReset = true });
    rgD1l.setWantsKeyboardFocus(true);
    rgD1l.setExplicitFocusOrder(++tabOrder);

    rgD2r.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgD2r, .title = Opzx7GuiText::Fm::Op::D2r, .isReset = true });
    rgD2r.setWantsKeyboardFocus(true);
    rgD2r.setExplicitFocusOrder(++tabOrder);

    rgRr.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgRr, .title = Opzx7GuiText::Fm::Op::Rr, .isReset = true });
    rgRr.setWantsKeyboardFocus(true);
    rgRr.setExplicitFocusOrder(++tabOrder);

    rgTl.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgTl, .title = Opzx7GuiText::Fm::Op::Tl, .isReset = true });
    rgTl.setWantsKeyboardFocus(true);
    rgTl.setExplicitFocusOrder(++tabOrder);

    ar.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::ar, .title = Opzx7GuiText::Fm::Op::Ar, .isReset = true });
    ar.setWantsKeyboardFocus(true);
    ar.setExplicitFocusOrder(++tabOrder);

    d1r.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::d1r, .title = Opzx7GuiText::Fm::Op::D1r, .isReset = true });
    d1r.setWantsKeyboardFocus(true);
    d1r.setExplicitFocusOrder(++tabOrder);

    d1l.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::d1l, .title = Opzx7GuiText::Fm::Op::D1l, .isReset = true });
    d1l.setWantsKeyboardFocus(true);
    d1l.setExplicitFocusOrder(++tabOrder);

    d2r.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::d2r, .title = Opzx7GuiText::Fm::Op::D2r, .isReset = true });
    d2r.setWantsKeyboardFocus(true);
    d2r.setExplicitFocusOrder(++tabOrder);

    rr.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rr, .title = Opzx7GuiText::Fm::Op::Rr, .isReset = true });
    rr.setWantsKeyboardFocus(true);
    rr.setExplicitFocusOrder(++tabOrder);

    tl.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::tl, .title = Opzx7GuiText::Fm::Op::Tl, .isReset = true });
    tl.setWantsKeyboardFocus(true);
    tl.setExplicitFocusOrder(++tabOrder);

    ksCat.setupHwCategory({ .parent = colKs.contentCanvas, .title = Opzx7GuiText::Category::ks, .enableChangeDetailVisible = true });

    ksEn.setup(GuiToggleButton::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksEn, .title = Opzx7GuiText::Fm::Op::KsEn, .isReset = true });
    ksEn.setWantsKeyboardFocus(true);
    ksEn.setExplicitFocusOrder(++tabOrder);

    ksMode.setup(GuiComboBox::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksMode, .title = "Mode", .items = ksModeItems, .isReset = true });
    ksMode.setWantsKeyboardFocus(true);
    ksMode.setExplicitFocusOrder(++tabOrder);
    ksMode.onChange = [this]() {
        editorOf(ctx).resized();
        };

    ksrMA7.setup(GuiToggleButton::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksrMA7, .title = Opzx7GuiText::Fm::Op::Ksr, .isReset = true });
    ksrMA7.setWantsKeyboardFocus(true);
    ksrMA7.setExplicitFocusOrder(++tabOrder);

    kslMA7.setup(GuiComboBox::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::kslMA7, .title = Opzx7GuiText::Fm::Op::Ksl, .items = kslMA7Items, .isReset = true });
    kslMA7.setWantsKeyboardFocus(true);
    kslMA7.setExplicitFocusOrder(++tabOrder);

    ksrOPZ.setup(GuiSlider::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksrOPZ, .title = Opzx7GuiText::Fm::Op::Ksr, .isReset = true });
    ksrOPZ.setWantsKeyboardFocus(true);
    ksrOPZ.setExplicitFocusOrder(++tabOrder);

    kslOPZ.setup(GuiSlider::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::kslOPZ, .title = Opzx7GuiText::Fm::Op::Ksl, .isReset = true });
    kslOPZ.setWantsKeyboardFocus(true);
    kslOPZ.setExplicitFocusOrder(++tabOrder);

    ksBp.setup(GuiSlider::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksBp, .title = "BREAK.PT", .isReset = true});
    ksBp.setWantsKeyboardFocus(true);
    ksBp.setExplicitFocusOrder(++tabOrder);

    ksLc.setup(GuiComboBox::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksLc, .title = "L.CURVE", .items = ksCurveItems, .isReset = true});
    ksLc.setWantsKeyboardFocus(true);
    ksLc.setExplicitFocusOrder(++tabOrder);

    ksRc.setup(GuiComboBox::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksRc, .title = "R.CURVE", .items = ksCurveItems, .isReset = true });
    ksRc.setWantsKeyboardFocus(true);
    ksRc.setExplicitFocusOrder(++tabOrder);

    ksLd.setup(GuiSlider::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksLd, .title = "L.DEPTH", .isReset = true });
    ksLd.setWantsKeyboardFocus(true);
    ksLd.setExplicitFocusOrder(++tabOrder);

    ksRd.setup(GuiSlider::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksRd, .title = "R.DEPTH", .isReset = true });
    ksRd.setWantsKeyboardFocus(true);
    ksRd.setExplicitFocusOrder(++tabOrder);

    ksRs.setup(GuiSlider::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksRs, .title = "RT.SCALE", .isReset = true});
    ksRs.setWantsKeyboardFocus(true);
    ksRs.setExplicitFocusOrder(++tabOrder);

    optionalSeparator.setupComponent(colAmp.contentCanvas);

    sus.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::sus, .title = Opzx7GuiText::Fm::Op::sus, .isReset = true });
    sus.setWantsKeyboardFocus(true);
    sus.setExplicitFocusOrder(++tabOrder);

    opDelay.setupComponent(colAmp.contentCanvas, paramPrefix + CPK::delay, "DELAY", tabOrder, std::nullopt);

    opDelayNudge.setupComponent(colAmp.contentCanvas, opDelay.getSlider(), tabOrder);

    opDelaySeparator.setupComponent(colAmp.contentCanvas);

    xof.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::xof, .title = Opzx7GuiText::Fm::Op::xof, .isReset = true });
    xof.setWantsKeyboardFocus(true);
    xof.setExplicitFocusOrder(++tabOrder);

    kor.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::kor, .title = Opzx7GuiText::Fm::Op::kor, .isReset = true });
    kor.setWantsKeyboardFocus(true);
    kor.setExplicitFocusOrder(++tabOrder);

    // AL (4.5.0)
    alSeparator.setupComponent(colAmp.contentCanvas);
    alToggle.setupComponent(colAmp.contentCanvas, Opzx7GuiText::Fm::Op::alParts, tabOrder);

    alEnable.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::alEnable, .title = Opzx7GuiText::Fm::Op::useAl, .isReset = true });
    alEnable.setWantsKeyboardFocus(true);
    alEnable.setExplicitFocusOrder(++tabOrder);
    alEnable.watchToggle([this] { updateAttackLevelEnabled(); });

    attackLevel.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::al, .title = Opzx7GuiText::Fm::Op::al, .isReset = true });
    attackLevel.setWantsKeyboardFocus(true);
    attackLevel.setExplicitFocusOrder(++tabOrder);

    catWaveShape.setupHwCategory({ .parent = colWs.contentCanvas, .title = Opzx7GuiText::Category::waveShape, .enableChangeDetailVisible = true });

    ws.setup(GuiComboBox::Config{ .parent = colWs.contentCanvas, .id = paramPrefix + CPK::Fm::ws, .title = Opzx7GuiText::Fm::Op::Ws, .items = opzx7WsItems, .isReset = true });
    ws.setWantsKeyboardFocus(true);
    ws.setExplicitFocusOrder(++tabOrder);
    ws.onChange = [this] {
        const int op = currentOp();

        updateOnWsChange();

        editorOf(ctx).resized();
        };

    wsSeparator.setupComponent(colWs.contentCanvas);
    pcmFixedSpeedSeparator.setupComponent(colWs.contentCanvas);
    pcmToneSeparator.setupComponent(colWs.contentCanvas);
    pcmOneSecSeparator.setupComponent(colWs.contentCanvas);
    pcmLoopPointSeparator.setupComponent(colWs.contentCanvas);

    wsPreview.setup(colWs.contentCanvas, GuiColor::WavePreview::WaveMemory);

    loadPcmBtn.setup({ .parent = colWs.contentCanvas, .title = Opzx7GuiText::File::Pcm, .isReset = false, .isResized = true });
    loadPcmBtn.setWantsKeyboardFocus(true);
    loadPcmBtn.setExplicitFocusOrder(++tabOrder);
    loadPcmBtn.onClick = [this] {
        const int op = currentOp();

        // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
        editorOf(ctx).openAudioBrowser(
            [this, op](const juce::File& file) {
                if (file.existsAsFile()) {
                    updatePcmFileName(op, "Loading...");

                    // 発火するころには画面が消えているかもしれないので、弱い参照で見張る。
                    juce::Component::SafePointer<std::remove_pointer_t<decltype(this)>> safe(this);

                    juce::Timer::callAfterDelay(50, [this, safe, op, file]()
                        {
                            // 画面が閉じられていたら何もしない。callAfterDelay は取り消せず、
                            // メッセージが詰まっていれば 50ms よりずっと遅れて発火する。
                            if (safe == nullptr) return;

                            pluginOf(ctx).loadOpzx7PcmFile(op, file);
                            updatePcmFileName(op, file.getFileName());
                            pluginOf(ctx).lastSampleDirectory = file.getParentDirectory();
                        });
                }
            }
        );
        };

    clearPcmBtn.setup({ .parent = colWs.contentCanvas, .title = Opzx7GuiText::File::clear, .textColor = GuiColor::Button::ClearText, .bgColor = GuiColor::Button::ClearBg, .isReset = false, .isResized = true });
    clearPcmBtn.setWantsKeyboardFocus(true);
    clearPcmBtn.setExplicitFocusOrder(++tabOrder);
    clearPcmBtn.onClick = [this] {
        const int op = currentOp();

        pluginOf(ctx).unloadOpzx7PcmFile(op);
        updatePcmFileName(op, Io::empty);
        };

    pcmFileNameLabel.setup({ .parent = colWs.contentCanvas, .title = Io::empty });

    // 区分を右クリックで写すとき、この素材も一緒に写す (持ち主は区分のパラメータから決まる)
    pcmFileNameLabel.getProperties().set(ParamEdit::Property::assetPrefix, ParamEdit::Property::sameOwner);
    if (pluginOf(ctx).opzx7PcmFilePaths[i].isNotEmpty()) {
        updatePcmFileName(i, juce::File(pluginOf(ctx).opzx7PcmFilePaths[i]).getFileName());
    }

    speed.setup(GuiSlider::Config{ .parent = colWs.contentCanvas, .id = paramPrefix + CPK::speed, .title = "SPEED", .isReset = true });
    speed.setWantsKeyboardFocus(true);
    speed.setExplicitFocusOrder(++tabOrder);

    loopCount.setupComponent(colWs.contentCanvas, paramPrefix + CPK::lpCount, "CNT", tabOrder, std::nullopt);

    loopCountButtons.setupComponent(colWs.contentCanvas, loopCount.getSlider(), tabOrder);

    pcmOffset.setup(GuiSlider::Config{ .parent = colWs.contentCanvas, .id = paramPrefix + CPK::pcmOffset, .title = Opzx7GuiText::Fm::Op::PcmOffset, .isReset = true });
    pcmOffset.setWantsKeyboardFocus(true);
    pcmOffset.setExplicitFocusOrder(++tabOrder);

    pcmRatio.setup(GuiSlider::Config{ .parent = colWs.contentCanvas, .id = paramPrefix + CPK::pcmRatio, .title = Opzx7GuiText::Fm::Op::PcmRatio, .isReset = true });
    pcmRatio.setWantsKeyboardFocus(true);
    pcmRatio.setExplicitFocusOrder(++tabOrder);

    pcmFixedSpeed.setup({ .parent = colWs.contentCanvas, .id = paramPrefix + CPK::pcmFixedSpeed, .title = Opzx7GuiText::Fm::Op::pcmFixedSpeed, .isReset = true });
    pcmFixedSpeed.setWantsKeyboardFocus(true);
    pcmFixedSpeed.setExplicitFocusOrder(++tabOrder);

    pcmTone.setup({ .parent = colWs.contentCanvas, .id = paramPrefix + CPK::pcmTone, .title = Opzx7GuiText::Fm::Op::pcmTone, .isReset = true });
    pcmTone.setWantsKeyboardFocus(true);
    pcmTone.setExplicitFocusOrder(++tabOrder);
    pcmTone.onStateChange = [this] { updatePcmToneEnabled(); };

    pcmToneFit.setup(GuiComboBox::Config{ .parent = colWs.contentCanvas, .id = paramPrefix + CPK::pcmToneFit, .title = Opzx7GuiText::Fm::Op::pcmToneFit, .items = pcmToneFitItems(), .isReset = true });
    pcmToneFit.setWantsKeyboardFocus(true);
    pcmToneFit.setExplicitFocusOrder(++tabOrder);

    // 1 秒モードと、長いとき・短いときのまとめ方 (4.5.0)
    pcmOneSec.setup({ .parent = colWs.contentCanvas, .id = paramPrefix + CPK::pcmOneSec, .title = Opzx7GuiText::Fm::Op::pcmOneSec, .isReset = true });
    pcmOneSec.setWantsKeyboardFocus(true);
    pcmOneSec.setExplicitFocusOrder(++tabOrder);
    pcmOneSec.onStateChange = [this] { updatePcmToneEnabled(); };

    pcmOneSecLong.setup(GuiComboBox::Config{ .parent = colWs.contentCanvas, .id = paramPrefix + CPK::pcmOneSecLong, .title = Opzx7GuiText::Fm::Op::pcmOneSecLong, .items = pcmOneSecLongItems(), .isReset = true });
    pcmOneSecLong.setWantsKeyboardFocus(true);
    pcmOneSecLong.setExplicitFocusOrder(++tabOrder);

    pcmOneSecShort.setup(GuiComboBox::Config{ .parent = colWs.contentCanvas, .id = paramPrefix + CPK::pcmOneSecShort, .title = Opzx7GuiText::Fm::Op::pcmOneSecShort, .items = pcmOneSecShortItems(), .isReset = true });
    pcmOneSecShort.setWantsKeyboardFocus(true);
    pcmOneSecShort.setExplicitFocusOrder(++tabOrder);

    loopPointEnable.setup({ .parent = colWs.contentCanvas, .id = paramPrefix + CPK::lpEnable, .title = Opzx7GuiText::Fm::Op::loopPointEnable, .isReset = true });
    loopPointEnable.setWantsKeyboardFocus(true);
    loopPointEnable.setExplicitFocusOrder(++tabOrder);

    loopPointStart.setup(GuiSlider::Config{ .parent = colWs.contentCanvas, .id = paramPrefix + CPK::lpStart, .title = Opzx7GuiText::Fm::Op::loopPointStart, .isReset = true });
    loopPointStart.setWantsKeyboardFocus(true);
    loopPointStart.setExplicitFocusOrder(++tabOrder);

    loopPointEnd.setup(GuiSlider::Config{ .parent = colWs.contentCanvas, .id = paramPrefix + CPK::lpEnd, .title = Opzx7GuiText::Fm::Op::loopPointEnd, .isReset = true });
    loopPointEnd.setWantsKeyboardFocus(true);
    loopPointEnd.setExplicitFocusOrder(++tabOrder);

    // 切り出しとループの設定が変わったら、プレビューも合わせる
    auto refreshWsPreview = [this]() { this->updateWsPreview(); };

    pcmOffset.onValueChange = refreshWsPreview;
    pcmRatio.onValueChange = refreshWsPreview;
    loopPointStart.onValueChange = refreshWsPreview;
    loopPointEnd.onValueChange = refreshWsPreview;
    loopPointEnable.onStateChange = refreshWsPreview;

    loadWtBtn.setup({ .parent = colWs.contentCanvas, .title = "WT", .isReset = false, .isResized = true });
    loadWtBtn.setWantsKeyboardFocus(true);
    loadWtBtn.setExplicitFocusOrder(++tabOrder);
    loadWtBtn.onClick = [this] {
        const int op = currentOp();

        // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
        editorOf(ctx).openWaveBrowser({ EditorGuiText::ParamBrowser::waveWt },
            [this, op](const juce::File& file) {
                if (file.existsAsFile()) {
                    updateWtFileName(op, "Loading...");

                    // 発火するころには画面が消えているかもしれないので、弱い参照で見張る。
                    juce::Component::SafePointer<std::remove_pointer_t<decltype(this)>> safe(this);

                    juce::Timer::callAfterDelay(50, [this, safe, op, file]()
                        {
                            // 画面が閉じられていたら何もしない。callAfterDelay は取り消せず、
                            // メッセージが詰まっていれば 50ms よりずっと遅れて発火する。
                            if (safe == nullptr) return;

                            pluginOf(ctx).loadOpzx7WtFile(op, file);
                            updateWtFileName(op, file.getFileName());
                        });
                }
            }
        );
        };

    clearWtBtn.setup({ .parent = colWs.contentCanvas, .title = Opzx7GuiText::File::clear, .textColor = GuiColor::Button::ClearText, .bgColor = GuiColor::Button::ClearBg, .isReset = false, .isResized = true });
    clearWtBtn.setWantsKeyboardFocus(true);
    clearWtBtn.setExplicitFocusOrder(++tabOrder);
    clearWtBtn.onClick = [this] {
        const int op = currentOp();

        pluginOf(ctx).unloadOpzx7WtFile(op);
        updateWtFileName(op, Io::empty);
        };

    wtFileNameLabel.setup({ .parent = colWs.contentCanvas, .title = Io::empty });

    // 区分を右クリックで写すとき、この素材も一緒に写す (持ち主は区分のパラメータから決まる)
    wtFileNameLabel.getProperties().set(ParamEdit::Property::assetPrefix, ParamEdit::Property::sameOwner);
    if (pluginOf(ctx).opzx7WtFilePaths[i].isNotEmpty()) {
        updateWtFileName(i, juce::File(pluginOf(ctx).opzx7WtFilePaths[i]).getFileName());
    }

    loadWt2Btn.setup({ .parent = colWs.contentCanvas, .title = "WT2", .isReset = false, .isResized = true });
    loadWt2Btn.setWantsKeyboardFocus(true);
    loadWt2Btn.setExplicitFocusOrder(++tabOrder);
    loadWt2Btn.onClick = [this] {
        const int op = currentOp();

        // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
        editorOf(ctx).openWaveBrowser({ EditorGuiText::ParamBrowser::waveWt2 },
            [this, op](const juce::File& file) {
                if (file.existsAsFile()) {
                    updateWt2FileName(op, "Loading...");

                    // 発火するころには画面が消えているかもしれないので、弱い参照で見張る。
                    juce::Component::SafePointer<std::remove_pointer_t<decltype(this)>> safe(this);

                    juce::Timer::callAfterDelay(50, [this, safe, op, file]()
                        {
                            // 画面が閉じられていたら何もしない。callAfterDelay は取り消せず、
                            // メッセージが詰まっていれば 50ms よりずっと遅れて発火する。
                            if (safe == nullptr) return;

                            pluginOf(ctx).loadOpzx7Wt2File(op, file);
                            updateWt2FileName(op, file.getFileName());
                        });
                }
            }
        );
        };

    clearWt2Btn.setup({ .parent = colWs.contentCanvas, .title = Opzx7GuiText::File::clear, .textColor = GuiColor::Button::ClearText, .bgColor = GuiColor::Button::ClearBg, .isReset = false, .isResized = true });
    clearWt2Btn.setWantsKeyboardFocus(true);
    clearWt2Btn.setExplicitFocusOrder(++tabOrder);
    clearWt2Btn.onClick = [this] {
        const int op = currentOp();

        pluginOf(ctx).unloadOpzx7Wt2File(op);
        updateWt2FileName(op, Io::empty);
        };

    wt2FileNameLabel.setup({ .parent = colWs.contentCanvas, .title = Io::empty });

    // 区分を右クリックで写すとき、この素材も一緒に写す (持ち主は区分のパラメータから決まる)
    wt2FileNameLabel.getProperties().set(ParamEdit::Property::assetPrefix, ParamEdit::Property::sameOwner);
    // 出すのは WT2 の名前なので、有無も WT2 側で見る
    if (pluginOf(ctx).opzx7Wt2FilePaths[i].isNotEmpty()) {
        updateWt2FileName(i, juce::File(pluginOf(ctx).opzx7Wt2FilePaths[i]).getFileName());
    }

    catOptional.setupSwCategory({ .parent = colAmp.contentCanvas, .title = Opzx7GuiText::Category::optional, .enableChangeDetailVisible = true });

    bypass.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::bypass, .title = Opzx7GuiText::Fm::Op::bypass, .isReset = true });
    bypass.setWantsKeyboardFocus(true);
    bypass.setExplicitFocusOrder(++tabOrder);

    // 左右と前後の位置と、横幅 (4.5.0)。OPTIONAL の下に置く
    catPanner.setupSwCategory({ .parent = colAmp.contentCanvas, .title = Opzx7GuiText::Category::panner, .enableChangeDetailVisible = true });

    stereoPan.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::stereoPan, .title = Opzx7GuiText::Fm::Op::StereoPan, .isReset = true });
    stereoPan.setTextValueSuffix(Opzx7GuiText::Fm::Op::StereoUnit);
    stereoPan.setValueBoxSample(Opzx7GuiText::Fm::Op::StereoWidest);
    stereoPan.setWantsKeyboardFocus(true);
    stereoPan.setExplicitFocusOrder(++tabOrder);

    stereoDepth.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::stereoDepth, .title = Opzx7GuiText::Fm::Op::StereoDepth, .isReset = true });
    stereoDepth.setTextValueSuffix(Opzx7GuiText::Fm::Op::StereoUnit);
    stereoDepth.setValueBoxSample(Opzx7GuiText::Fm::Op::StereoWidest);
    stereoDepth.setWantsKeyboardFocus(true);
    stereoDepth.setExplicitFocusOrder(++tabOrder);

    stereoUseWidth.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::stereoUseWidth, .title = Opzx7GuiText::Fm::Op::StereoUseWidth, .isReset = true });
    stereoUseWidth.setWantsKeyboardFocus(true);
    stereoUseWidth.setExplicitFocusOrder(++tabOrder);
    stereoUseWidth.watchToggle([this] { updateStereoEnabled(); });

    stereoWidth.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::stereoWidth, .title = Opzx7GuiText::Fm::Op::StereoWidth, .isReset = true });
    stereoWidth.setTextValueSuffix(Opzx7GuiText::Fm::Op::StereoUnit);
    stereoWidth.setValueBoxSample(Opzx7GuiText::Fm::Op::StereoWidest);
    stereoWidth.setWantsKeyboardFocus(true);
    stereoWidth.setExplicitFocusOrder(++tabOrder);

    catSsgEnv.setupSwCategory({ .parent = colAmp.contentCanvas, .title = Opzx7GuiText::Category::ssgEnv, .enableChangeDetailVisible = true });

    se.setup(GuiComboBox::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::se, .title = Opzx7GuiText::Fm::Op::SEnv, .items = opnaSeItems, .isReset = true });
    se.setWantsKeyboardFocus(true);
    se.setExplicitFocusOrder(++tabOrder);

    seFreq.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::seFreq, .title = Opzx7GuiText::Fm::Op::SFreq, .isReset = true });
    seFreq.setWantsKeyboardFocus(true);
    seFreq.setExplicitFocusOrder(++tabOrder);

    sePreview.setup(colAmp.contentCanvas, GuiColor::WavePreview::AmpEnv);

    // 形と周期のどちらが変わっても描き直す
    se.onChange = [this] { updateSePreview(); };
    seFreq.onValueChange = [this] { updateSePreview(); };

    updateSePreview();

    pitchEnv.setupComponent(colPitchEnv.contentCanvas, paramPrefix, tabOrder, CPK::PitchAdsr::enable, Opzx7GuiText::PitchAdsr::enable, true);


    ssgSwEnv256.setupComponent(colSsgSwEnv256.contentCanvas, paramPrefix, tabOrder, CPK::SsgSwEnv256::enable, Opzx7GuiText::SsgSwEnv256::enable, true);

    ssgSwPEnv256.setupComponent(colSsgSwPEnv256.contentCanvas, paramPrefix, tabOrder, CPK::SsgSwPEnv256::enable, Opzx7GuiText::SsgSwPEnv256::enable, true);
    ssgHwPEnvOp.setupComponent(colSsgHwPEnv.contentCanvas, paramPrefix, tabOrder);
    wtAmpModOp.setupComponent(colAmpMod.contentCanvas, paramPrefix, tabOrder);

    opParamEnv.setupComponent(colParamEnv.contentCanvas, paramPrefix, tabOrder, ParamEnv::keys().enable, "Enable", true);
    opParamEnv.category().onImport = [this] { opParamEnv.importParams(); };
    opParamEnv.category().onExport = [this] { opParamEnv.exportParams(); };

    opTapParam.setupComponent(colTapParam.contentCanvas, paramPrefix, tabOrder);
    opTapParam.category().onImport = [this] { opTapParam.importParams(); };
    opTapParam.category().onExport = [this] { opTapParam.exportParams(); };
    ssgHwEnvOp.setupComponent(colSsgHwEnv.contentCanvas, paramPrefix, tabOrder);
    wtModOp.setupComponent(colMod.contentCanvas, paramPrefix, tabOrder);

    // PSG/SSG (4.5.0)。ほかの波形の設定と同じく WAVE SHAPE のグループに置く。
    // 値が動いたら WAVE SHAPE のプレビューを描き直す
    opSsgWave.setupComponent(colWs.contentCanvas, paramPrefix, tabOrder, pluginOf(ctx).defaultToneNoiseParamDir,
        [this] { updateWsPreview(); });

    lfo.setupComponent(colLfo.contentCanvas, paramPrefix, tabOrder);

    fix.setupComponent(colKs.contentCanvas, paramPrefix, tabOrder, Opzx7GuiText::Fm::Op::Opzx7FreqTo440, 440);

    catMask.setupHwCategory({ .parent = colMask.contentCanvas, .title = Opzx7GuiText::Category::mask, .enableChangeDetailVisible = true });

    mask.setup(GuiToggleButton::Config{ .parent = colMask.contentCanvas, .id = paramPrefix + CPK::Fm::mask, .title = Opzx7GuiText::Fm::Op::Mask, .isReset = true });
    mask.setWantsKeyboardFocus(true);
    mask.setExplicitFocusOrder(++tabOrder);

    // TARGET で選んでいるオペレーターを単位にする
    opEditComponent.setupComponent(colMask.contentCanvas, Opzx7PrKey::prefix,
        [this] { return "OP" + juce::String((int)targerOpSlider.getValue() - 1); }, tabOrder);

    mmlSeparator.setupComponent(colMask.contentCanvas);

    mml.setup({ .parent = colMask.contentCanvas, .title = I18n::pick(u8"MML風入力", u8"MML-style input"), .isReset = false, .isResized = false });
    mml.setWantsKeyboardFocus(true);
    mml.setExplicitFocusOrder(++tabOrder);
    // 札は TARGET が指しているオペレータへ入れる。番号は rebind で
    // 入れ替わるので、ここでは押されたときに引き直す。
    mml.onClick = [this] {
        const int op = currentOp();

        GuiMml::openDialog(this, op, mmlHint,
            [this](juce::String text) { this->applyMmlString(text); });
        };

    setupOpGraphWiring();

    // 区分の中身は最初から開いておく。1 列 1 区分にしたので、
    // 畳んだままだと見出しだけの列が並ぶことになる。
    for (auto [group, foldName] : std::initializer_list<std::pair<GuiScrollGroup*, const char*>>{
        { &colAmp, "amp" }, { &colWs, "ws" }, { &colSsgHwEnv, "ssgHwEnv" },
        { &colSsgSwEnv256, "ssgSwEnv256" }, { &colAmpMod, "ampMod" }, { &colPitchEnv, "pitchEnv" }, { &colSsgHwPEnv, "ssgHwPEnv" },
        { &colSsgSwPEnv256, "ssgSwPEnv256" }, { &colMod, "mod" }, { &colKs, "ks" }, { &colParamEnv, "paramEnv" }, { &colTapParam, "tapParam" }, { &colLfo, "lfo" },
        { &colMask, "mask" },
        })
    {
        // 畳み具合は見出しの文字ではなく、決まった名前で覚える (見出しを直しても消えない)
        groupFolds.add(*group, foldName);

        for (auto* child : group->contentCanvas.getChildren())
        {
            if (auto* cat = dynamic_cast<GuiCategoryLabel*>(child)) cat->setDetailVisible(true);
        }
    }

    // 前に開いていたときの指し先から始める。
    const int saved = (int)pluginOf(ctx).apvts.state.getProperty(ProcessorStateKey::opzx7Target, 0);

    targerOpSlider.setValue(juce::jlimit(0, Opzx7PrValue::ops - 1, saved) + 1, juce::dontSendNotification);

    applyOpTarget();

    // 区分のラベル (4.5.0)。読み込み・書き出しのつなぎが済んでから付ける
    CategoryLabel::attachAll(ctx, *this, &mainGroup, code + "_");
}

void GuiOpzx7::layout(juce::Rectangle<int> content)
{
    auto pageArea = content.withZeroOrigin();

    // タブの下辺とグループの見出しが詰まって見えるので、少しだけ離す。
    // ここで取るのは、上の withZeroOrigin() が渡された位置を捨てるため。
    pageArea.removeFromTop(EditorGuiValue::Group::gapFromTabBar);

    auto mainArea = pageArea.removeFromLeft(Opzx7GuiValue::MainGroup::width);
    mainArea.removeFromBottom(40);
    mainGroup.setBounds(mainArea);
    auto mmRect = mainArea.reduced(Opzx7GuiValue::Group::Padding::width, Opzx7GuiValue::Group::Padding::height);
    mmRect.removeFromTop(Opzx7GuiValue::Group::TitlePaddingTop);

    presetName.layoutComponent(mmRect);

    // グラフはスクロールさせない固定ヘッダに置く。
    // 他のチャンネルやオペレータと同じく、プリセット名の下に来る。
    layoutGlobalGraph(mmRect);
    updateGlobalGraph();

    // 固定ヘッダーを配置して残った「mmRect」を、Viewportの領域としてセットする
    // (mainArea の左上座標を引いて、グループ内での相対座標に変換しています)
    mainGroup.setViewportCustomBounds(mmRect.translated(-mainArea.getX(), -mainArea.getY()));

    // キャンバスの中身のレイアウトは常に Y=0 からスタートさせる
    juce::Rectangle<int> mRect(0, 0, mainGroup.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

    levelComponent.layoutComponent(mRect);

    layoutMainCategory({ .mainRect = mRect, .label = &algFbCat });

    // 開閉できる。閉じているあいだは中身を出さず、縦の場所も取らない。
    // 開いているときのアルゴリズムの部品は、下でモードを見て出し分ける。
    const bool algFbOpen = algFbCat.isDetailVisible();

    algModeSelector.setVisibleWithLabel(algFbOpen);
    algFbSep.setVisible(algFbOpen);
    feedbackTarget.setVisibleWithLabel(algFbOpen);
    feedbackSlider.setVisibles(algFbOpen);
    feedbackValues.setVisible(algFbOpen);

    if (!algFbOpen)
    {
        algSelector.setVisibleWithLabel(false);
        algStaticGraphComp.setVisible(false);
        algGraphComp.setVisible(false);
        algGraphAutoHeightBtn.setVisible(false);
        algMatrixEditBtn.setVisible(false);
        feedbackNudge.setVisibles(false);
    }

    if (algFbOpen)
    {
        layoutMain({ .mainRect = mRect, .label = &algModeSelector.label, .component = &algModeSelector });

        int currentAlgMode = algModeSelector.getSelectedItemIndex();

        if (currentAlgMode == 0) {
            // 従来のアルゴリズムモード
            algGraphComp.setVisible(false);
            algGraphAutoHeightBtn.setVisible(false);
            algMatrixEditBtn.setVisible(false);
            algSelector.setVisibleWithLabel(true);
            algStaticGraphComp.setVisible(true);

            layoutMain({ .mainRect = mRect, .label = &algSelector.label, .component = &algSelector });
            mRect.removeFromTop(Opzx7GuiValue::Category::paddingTop);
            auto graphArea = mRect.removeFromTop(GuiFmAlgGraph::preferredHeight(Opzx7PrValue::ops)); // 描画領域確保
            algStaticGraphComp.setBounds(graphArea.reduced(10));
        }
        else {
            // マトリックスモード
            algSelector.setVisibleWithLabel(false);
            algStaticGraphComp.setVisible(false);
            algGraphComp.setVisible(true);
            algGraphAutoHeightBtn.setVisible(true);
            algMatrixEditBtn.setVisible(true);

            mRect.removeFromTop(Opzx7GuiValue::Category::paddingTop);

            // メイングループには OP 図だけを出す。マトリックスは「編集」で開くダイアログにある。
            // 高さは図のつながり方 (か、つまみで決めた高さ) に合わせる
            auto graphArea = mRect.removeFromTop(algGraphComp.getLayoutHeight() + 20);
            algGraphComp.setBounds(graphArea.reduced(10));

            layoutMain({ .mainRect = mRect, .component = &algGraphAutoHeightBtn, .rowHeight = GuiFmAlgMatrixDialog::editButtonHeight });
            layoutMain({ .mainRect = mRect, .component = &algMatrixEditBtn, .rowHeight = GuiFmAlgMatrixDialog::editButtonHeight });
        }

        algFbSep.layoutComponent(mRect);

        layoutMain({ .mainRect = mRect, .label = &feedbackTarget.label, .component = &feedbackTarget });
        feedbackSlider.layoutComponent(mRect);
        feedbackNudge.setVisibles(feedbackSlider.isVisibleNudge());
        if (feedbackSlider.isVisibleNudge()) feedbackNudge.layoutComponent(mRect);
        feedbackValues.setBounds(mRect.removeFromTop(feedbackValues.getNaturalHeight()));

        mRect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }

    // ALG ENV。FEEDBACK の下。ALGORITHM/FEEDBACK を閉じているあいだは出さない
    algEnv.setCategoryVisible(algFbOpen);
    algEnv.layoutComponent(mRect);

    // [[AMP ENV]] の大区分。閉じているあいだは、中の区分を見出しごと出さない。
    const bool ampOpen = layoutMajorCategory(ampMajorCat, mRect,
        pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv)
        || pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv)
        || pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256)
        || pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod));

    ampEnvComponent.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv));
    ampEnvComponent.layoutComponent(mRect);
    ssgHwEnv.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv));
    ssgHwEnv.layoutComponent(mRect);
    ssgSwEnv256g.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256));
    ssgSwEnv256g.layoutComponent(mRect);
    ampModComponent.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod));
    ampModComponent.layoutComponent(mRect);

    ampMajorCat.endMajor(mRect);

    // [[PITCH ENV]] の大区分。閉じているあいだは、中の区分を見出しごと出さない。
    const bool pitchOpen = layoutMajorCategory(pitchMajorCat, mRect,
        pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv)
        || pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256)
        || pluginOf(ctx).isSimpleShown(SimpleView::WtPitchMod));

    ssgHwPEnv.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv));
    ssgHwPEnv.layoutComponent(mRect);
    ssgSwPEnv256g.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256));
    ssgSwPEnv256g.layoutComponent(mRect);
    modComponent.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::WtPitchMod));
    modComponent.layoutComponent(mRect);

    pitchMajorCat.endMajor(mRect);

    // [[PARAM ENV]] の大区分。チャンネルの PARAM ENV[256] (4.3.0)
    const bool paramEnvOpen = layoutMajorCategory(paramEnvMajorCat, mRect, pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv));

    paramEnv.setCategoryVisible(paramEnvOpen && pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv));
    paramEnv.layoutComponent(mRect);

    paramEnvMajorCat.endMajor(mRect);

    // [[TAP SEQUENCER]] の大区分。鍵を押すたびに段を進めて音量・音程を補正する
    const bool tapOpen = layoutMajorCategory(tapMajorCat, mRect, pluginOf(ctx).isSimpleShown(SimpleView::TapSeq) || pluginOf(ctx).isSimpleShown(SimpleView::TapParam));

    tapAmpSeq.setCategoryVisible(tapOpen && pluginOf(ctx).isSimpleShown(SimpleView::TapSeq));
    tapAmpSeq.layoutComponent(mRect);
    tapPitchSeq.setCategoryVisible(tapOpen && pluginOf(ctx).isSimpleShown(SimpleView::TapSeq));
    tapPitchSeq.layoutComponent(mRect);
    tapParamSeq.setCategoryVisible(tapOpen && pluginOf(ctx).isSimpleShown(SimpleView::TapParam));
    tapParamSeq.layoutComponent(mRect);

    tapMajorCat.endMajor(mRect);

    glLfo.layoutComponent(mRect);

    layoutPanpotCat(mRect);

    unisonComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::Unison));
    unisonComponent.layoutComponent(mRect);

    layoutQualityCat(mRect);

    midiComponent.layoutComponent(mRect);

    editComponent.layoutComponent(mRect);

    layoutUtilityCat(mRect);

    int usedHeight = CoreGuiValue::Canvas::layoutHeight - mRect.getHeight();

    // 下部の余白を足して、キャンバスの最終的な高さをセット
    mainGroup.setContentHeight(usedHeight + 20);

    // ---- 上は絵、下は設定 ----
    //
    // 絵は横 4 枚ずつ並べる。オペレータが 4 の倍数でないときは、
    // 足りないところを空けたままにする (詰めると番号と場所がずれる)。
    // 4.0.0: 左に TARGET の大きな枠、右に全部の小さな枠 (横 4 枚ずつ) を並べる。
    GuiTargetCell::layoutBigAndSmall(pageArea, bigCell, cells, Opzx7PrValue::ops, true, 4);

    for (int i = 0; i < Opzx7PrValue::ops; ++i) {
        updateOpGraph(i);
        updateCellWs(i);
    }

    bigCell.follow(&cells[(size_t)juce::jlimit(0, Opzx7PrValue::ops - 1, currentOp())]);

    // 残りはすべて設定。
    layoutOpPanel(pageArea);
    int mode = algModeSelector.getSelectedItemIndex();

    if (mode == 0) {
        updateAlgorithmDisplay();
    }
    else {
        updateAlgorithmMatrixDisplay();
    }
}

// ==============================================================================
// MML Parsing Logic (Template to handle different GuiSets)
// ==============================================================================
void GuiOpzx7::applyMmlString(const juce::String& mml)
{
    std::vector<RegisterUnit> units = RegisterConverter::convertToRegisterUnit(mml);
    bool rgMode = rgEn.getToggleState();

    // 文字列キーと、実行する処理(ラムダ式)とのマップ
    std::map<juce::String, std::function<void(int)>> actionMap = {
        // --- 基本パラメータ ---
        { mmlPrefixMul,  [&](int v) { mulDetune.setMul(RegisterConverter::convertFmMulOpzx7(v)); } },
        { mmlPrefixMl,   [&](int v) { mulDetune.setMul(RegisterConverter::convertFmMulOpzx7(v)); } },
        { mmlPrefixDt,   [&](int v) { mulDetune.setDt1(RegisterConverter::convertFmDtOpzx7(v)); } },
        { mmlPrefixDt1,   [&](int v) { mulDetune.setDt1(RegisterConverter::convertFmDtOpzx7(v)); } },
        { mmlPrefixDto,   [&](int v) { mulDetune.setDt1(RegisterConverter::convertFmDtOpzx7(v)); } },
        { mmlPrefixDt2,  [&](int v) { mulDetune.setDt2(RegisterConverter::convertMmlDt2ToReg(v)); } },
        { mmlPrefixDtt,  [&](int v) { mulDetune.setDt2(RegisterConverter::convertMmlDt2ToReg(v)); } },
        { mmlPrefixMask, [&](int v) { mask.setToggleState(RegisterConverter::convertFmMask(v), juce::sendNotification); } },

        // --- TL系 (RGモードで分岐) ---
        { mmlPrefixTl,   [&](int v) {
            rgMode ? rgTl.setDisplayedValue(RegisterConverter::convertFmRg127(v), juce::sendNotification)
                   : tl.setValue(RegisterConverter::convertFmTl(v), juce::sendNotification);
        }},
        { mmlPrefixO,    [&](int v) {
            rgMode ? rgTl.setDisplayedValue(RegisterConverter::convertFmRg127(v), juce::sendNotification)
                   : tl.setValue(RegisterConverter::convertFmTl(v), juce::sendNotification);
        }},
        { mmlPrefixOl,   [&](int v) {
            rgMode ? rgTl.setDisplayedValue(RegisterConverter::convertFmRg127(v), juce::sendNotification)
                   : tl.setValue(RegisterConverter::convertFmTl(v), juce::sendNotification);
        }},

        // --- エンベロープ系 (RGモードで分岐) ---
        { mmlPrefixAr,   [&](int v) {
            rgMode ? rgAr.setDisplayedValue(RegisterConverter::convertFmRg31(v), juce::sendNotification)
                   : ar.setValue(RegisterConverter::convertFmAr(v), juce::sendNotification);
        }},
        { mmlPrefixD1r,   [&](int v) {
            rgMode ? rgD1r.setDisplayedValue(RegisterConverter::convertFmRg31(v), juce::sendNotification)
                   : d1r.setValue(RegisterConverter::convertFmDr(v), juce::sendNotification);
        }},
        { mmlPrefixD2r,   [&](int v) {
            rgMode ? rgD2r.setDisplayedValue(RegisterConverter::convertFmRg31(v), juce::sendNotification)
                   : d2r.setValue(RegisterConverter::convertFmSr(v), juce::sendNotification);
        }},
        { mmlPrefixD1l,   [&](int v) {
            rgMode ? rgD1l.setDisplayedValue(RegisterConverter::convertFmRg15(v), juce::sendNotification)
                   : d1l.setValue(RegisterConverter::convertFmSl(v), juce::sendNotification);
        }},
        { mmlPrefixRr,   [&](int v) {
            rgMode ? rgRr.setDisplayedValue(RegisterConverter::convertFmRg15(v), juce::sendNotification)
                   : rr.setValue(RegisterConverter::convertFmRr(v), juce::sendNotification);
        }}
    };

    for (const auto& rUnit : units)
    {
        // actionMapの中に rUnit.key と一致するものがあるか検索
        auto it = actionMap.find(rUnit.key);

        if (it != actionMap.end())
        {
            // 見つかったら、そこに登録されたラムダ式(関数)に value を渡して実行
            it->second(rUnit.value);
        }
    }
}

// 鳴っていないオペレータは触れないようにする。
//
// つまみは TARGET のぶんしか無いので、指しているオペレータの話で
// なければ何もしない。指し先を変えたときに引き直す。
void GuiOpzx7::updateOpEnable(int idx, bool enable)
{
    if (idx != currentOp()) return;

    mulDetune.setEnables(enable);
    ar.setEnabledWithLabel(enable);
    d1r.setEnabledWithLabel(enable);
    d1l.setEnabledWithLabel(enable);
    rr.setEnabledWithLabel(enable);
    d2r.setEnabledWithLabel(enable);
    tl.setEnabledWithLabel(enable);
    ksEn.setEnabled(enable);
    ksrMA7.setEnabled(enable);
    kslMA7.setEnabledWithLabel(enable);
    ksrOPZ.setEnabled(enable);
    kslOPZ.setEnabledWithLabel(enable);
    ksBp.setEnabled(enable);
    ksBp.setEnabledWithLabel(enable);
    ksLc.setEnabled(enable);
    ksLc.setEnabledWithLabel(enable);
    ksRc.setEnabled(enable);
    ksRc.setEnabledWithLabel(enable);
    ksLd.setEnabled(enable);
    ksLd.setEnabledWithLabel(enable);
    ksRd.setEnabled(enable);
    ksRd.setEnabledWithLabel(enable);
    ksRs.setEnabled(enable);
    ksRs.setEnabledWithLabel(enable);
    se.setEnabledWithLabel(enable);
    seFreq.setEnabledWithLabel(enable);
    catOptional.setEnabled(enable);
    bypass.setEnabled(enable);
    fix.setEnables(enable);
    lfo.setEnabled(enable);
    catWaveShape.setEnabled(enable);
    ws.setEnabledWithLabel(enable);
    loadPcmBtn.setEnabled(enable);
    clearPcmBtn.setEnabled(enable);
    pcmFileNameLabel.setEnabled(enable);
    loopCount.setEnabledWithLabel(enable);
    loopCountButtons.setEnables(enable);
    speed.setEnabledWithLabel(enable);
    pcmOffset.setEnabledWithLabel(enable);
    pcmRatio.setEnabledWithLabel(enable);
    pcmFixedSpeed.setEnabled(enable);
    pcmTone.setEnabled(enable);
    pcmToneFit.setEnabledWithLabel(enable);
    pcmOneSec.setEnabled(enable);
    pcmOneSecLong.setEnabledWithLabel(enable);
    pcmOneSecShort.setEnabledWithLabel(enable);
    if (enable) updatePcmToneEnabled();
    loadWtBtn.setEnabled(enable);
    clearWtBtn.setEnabled(enable);
    wtFileNameLabel.setEnabled(enable);
    loadWt2Btn.setEnabled(enable);
    clearWt2Btn.setEnabled(enable);
    wt2FileNameLabel.setEnabled(enable);
    catPanner.setEnabled(enable);
    updateStereoEnabled();
    catMask.setEnabled(enable);
    mask.setEnabled(enable);
    mmlSeparator.setEnabled(enable);
    mml.setEnabled(enable);
    rgEn.setEnabled(enable);
	rgSeparator.setEnabled(enable);
    rgAr.setEnabledWithLabel(enable);
    rgD1r.setEnabledWithLabel(enable);
    rgD1r.setEnabledWithLabel(enable);
    rgD1l.setEnabledWithLabel(enable);
    rgD1l.setEnabledWithLabel(enable);
    rgD2r.setEnabledWithLabel(enable);
    rgD2r.setEnabledWithLabel(enable);
    rgRr.setEnabledWithLabel(enable);
    rgRr.setEnabled(enable);
    rgTl.setEnabledWithLabel(enable);
    rgTl.setEnabled(enable);
	optionalSeparator.setEnabled(enable);
    sus.setEnabled(enable);
    opDelay.setEnabled(enable);
    opDelayNudge.setEnables(enable);
    xof.setEnabled(enable);
    kor.setEnabled(enable);
    alSeparator.setEnabled(enable);
    alToggle.setEnabled(enable);
    alEnable.setEnabled(enable);
    attackLevel.setEnabledWithLabel(enable && alEnable.getToggleState());
    pitchEnv.setEnabled(enable);
    opParamEnv.setEnabled(enable);
    opTapParam.setEnabled(enable);
    ssgSwEnv256.setEnabled(enable);
    ssgSwPEnv256.setEnabled(enable);
    catSsgEnv.setEnabled(enable);
    se.setEnabled(enable);
    seFreq.setEnabled(enable);
}

// 設定の束にある WS の波形を描き直す。
//
// 描画のたびに計算すると重いので、形が変わったときだけここを通す。
// 上の枠のうち、TARGET が指している 1 枚も同じ形なので一緒に描く。
void GuiOpzx7::updateWsPreview()
{
    // 読み込み中は溜めておき、読み終えてから 1 度だけ作り直す。
    if (GuiRefresh::defer(this, [this] { updateWsPreview(); })) return;

    const int opIndex = currentOp();

    fillWsPreview(wsPreview, opIndex);
    fillWsPreview(cells[(size_t)opIndex].preview(), opIndex);
}

// 上の枠 1 枚ぶんの WS の波形を描き直す。
//
// 素材の読み込みやプリセットの切り替えでは、TARGET が指していない
// オペレータの形も変わる。その 1 枚だけを引き直すときに使う。
void GuiOpzx7::updateCellWs(int opIndex)
{
    auto& cell = cells[(size_t)opIndex];

    // 枠ごとに溜める。まとめて 1 つの持ち主にすると、後から来たオペレータの
    // 求めで前のぶんが上書きされて、描かれない枠が残る。
    if (GuiRefresh::defer(&cell, [this, opIndex] { updateCellWs(opIndex); })) return;

    fillWsPreview(cell.preview(), opIndex);
}

// オペレータ 1 つぶんの WS の波形を、渡された表示へ描く。
//
// TARGET が指しているオペレータはつまみから読む。つまみを動かした
// 直後は、パラメータへ値が届く前にここへ来ることがあるため。
// ほかのオペレータはつまみを持たないので、パラメータから直に採る。
void GuiOpzx7::fillWsPreview(GuiWavePreview& preview, int opIndex)
{
    auto& apvts = pluginOf(ctx).apvts;

    const juce::String code = Opzx7PrKey::prefix + CPK::op + juce::String(opIndex);

    const bool isTarget = opIndex == currentOp();

    // WS は 0 始まりの整数のパラメータなので、値がそのまま並びの番号になる。
    const int shape = isTarget
        ? ws.getSelectedItemIndex()
        : juce::roundToInt(GuiGraphValues::value(apvts, code + CPK::Fm::ws));

    const float offset = isTarget
        ? (float)pcmOffset.getValue()
        : GuiGraphValues::value(apvts, code + CPK::pcmOffset);

    const float ratio = isTarget
        ? (float)pcmRatio.getValue()
        : GuiGraphValues::value(apvts, code + CPK::pcmRatio);

    const bool loopOn = isTarget
        ? loopPointEnable.getToggleState()
        : GuiGraphValues::flag(apvts, code + CPK::lpEnable);

    // PSG/SSG (4.5.0) は FORM やデューティ比で形が変わる。選んでいるときだけ設定を引く
    const bool isSsg = shape == Opzx7PrValue::ssgIndex;
    const FmSsgWaveParams ssgParams = isSsg ? GuiComponentOpSsgWave::paramsOf(apvts, code) : FmSsgWaveParams{};

    // 波形そのものは処理側が持っている。
    // 波形メモリと PCM は未読込なら空。音源側と同じくサイン波になる。
    // PCM のときだけ P.OF / P.RT で切り出す範囲が変わるので、一緒に渡す。
    preview.setPoints(
        WavePreviewSource::opzx7Ws(
            shape,
            pluginOf(ctx).opzx7WtBuffers[opIndex],
            pluginOf(ctx).opzx7Wt2Buffers[opIndex],
            pluginOf(ctx).opzx7PcmBuffers[opIndex],
            offset,
            ratio,
            pluginOf(ctx).getSampleRate(),
            isSsg ? &ssgParams : nullptr),
        true);

    // 同じ枠が波形メモリとオーディオファイルの両方を映すので、
    // 何を出しているかに合わせて線の色も変える。
    const bool isPcm = shape == Opzx7PrValue::pcmIndex;

    preview.setLineColour(isPcm
        ? GuiColor::WavePreview::AudioFile
        : GuiColor::WavePreview::WaveMemory);

    // ループ位置は PCM のときだけ意味を持つ。切り出した範囲に対する 0.0〜1.0。
    std::vector<float> markers;

    if (isPcm && loopOn) {
        markers.push_back(isTarget
            ? (float)loopPointStart.getValue()
            : GuiGraphValues::value(apvts, code + CPK::lpStart));
        markers.push_back(isTarget
            ? (float)loopPointEnd.getValue()
            : GuiGraphValues::value(apvts, code + CPK::lpEnd));
    }

    preview.setMarkers(markers);
}

// OP STEREO が入っていて、TARGET のオペレーターがキャリアのときだけ動かせる (4.5.0)
void GuiOpzx7::updateStereoEnabled()
{
    const int op = currentOp();
    const bool inRange = op >= 0 && op < Opzx7PrValue::ops;
    const bool active = inRange && opActive[(size_t)op];
    const bool carrier = inRange && opCarrier[(size_t)op];

    // ALG ENV は鳴っている最中に ALG を替えるので、いまの ALG ではキャリアでない OP も動かせる
    const bool algMoves = algModeSelector.getSelectedItemIndex() == 0 && !algEnv.isCategoryBypassed();
    const bool enable = opStereoToggle.getToggleState() && active && (carrier || algMoves);

    stereoPan.setEnabledWithLabel(enable);
    stereoDepth.setEnabledWithLabel(enable);
    stereoUseWidth.setEnabled(enable);
    stereoWidth.setEnabledWithLabel(enable && stereoUseWidth.getToggleState());
}

// AL は USE AL が入っていて、TARGET のオペレーターが使われているときだけ動かせる (4.5.0)
void GuiOpzx7::updateAttackLevelEnabled()
{
    const int op = currentOp();
    const bool active = op >= 0 && op < Opzx7PrValue::ops && opActive[(size_t)op];

    attackLevel.setEnabledWithLabel(active && alEnable.getToggleState());
}

// 音色モード (4.5.0) では等速とループポイントが効かないので、使えない表示にする。
// 端折り方は音色モードのときだけ使える。
// 1 秒モード (4.5.0) ではループポイントが効かない (等速は効く)。
// 音色モードが優先するので、音色モードのあいだは 1 秒モードも使えない
void GuiOpzx7::updatePcmToneEnabled()
{
    const bool tone = pcmTone.getToggleState();
    const bool oneSec = !tone && pcmOneSec.getToggleState();
    const bool loopPoint = !tone && !oneSec;

    pcmFixedSpeed.setEnabled(!tone);
    pcmToneFit.setEnabledWithLabel(tone);
    pcmOneSec.setEnabled(!tone);
    pcmOneSecLong.setEnabledWithLabel(oneSec);
    pcmOneSecShort.setEnabledWithLabel(oneSec);
    loopPointEnable.setEnabled(loopPoint);
    loopPointStart.setEnabledWithLabel(loopPoint);
    loopPointEnd.setEnabledWithLabel(loopPoint);
    loopCount.setEnabledWithLabel(loopPoint);
    loopCountButtons.setEnables(loopPoint);
}

void GuiOpzx7::updateOnWsChange()
{
    updateWsPreview();

    int selectedWs = ws.getSelectedItemIndex();
    bool visible = catWaveShape.isDetailVisible();
    if (selectedWs == Opzx7PrValue::wtIndex)
    {
        // WT関連だけ表示
        wsSeparator.setVisible(visible);
        speed.setVisibleWithLabel(visible);
        loadPcmBtn.setVisible(false);
        clearPcmBtn.setVisible(false);
        pcmFileNameLabel.setVisible(false);
        loopCount.setVisibleWithLabel(false);
        loopCountButtons.setVisibles(false);
        pcmOffset.setVisibleWithLabel(false);
        pcmRatio.setVisibleWithLabel(false);
        pcmFixedSpeed.setVisible(false);
        pcmFixedSpeedSeparator.setVisible(false);
        pcmToneSeparator.setVisible(false);
        pcmOneSecSeparator.setVisible(false);
        pcmLoopPointSeparator.setVisible(false);
        pcmTone.setVisible(false);
        pcmToneFit.setVisibleWithLabel(false);
        pcmOneSec.setVisible(false);
        pcmOneSecLong.setVisibleWithLabel(false);
        pcmOneSecShort.setVisibleWithLabel(false);
        loopPointEnable.setVisible(false);
        loopPointStart.setVisibleWithLabel(false);
        loopPointEnd.setVisibleWithLabel(false);
        loadWtBtn.setVisible(visible);
        clearWtBtn.setVisible(visible);
        wtFileNameLabel.setVisible(visible);
        loadWt2Btn.setVisible(false);
        clearWt2Btn.setVisible(false);
        wt2FileNameLabel.setVisible(false);
    }
    else if (selectedWs == Opzx7PrValue::wt2Index)
    {
        // WT2関連だけ表示
        wsSeparator.setVisible(visible);
        speed.setVisibleWithLabel(visible);
        loadPcmBtn.setVisible(false);
        clearPcmBtn.setVisible(false);
        pcmFileNameLabel.setVisible(false);
        loopCount.setVisibleWithLabel(false);
        loopCountButtons.setVisibles(false);
        pcmOffset.setVisibleWithLabel(false);
        pcmRatio.setVisibleWithLabel(false);
        pcmFixedSpeed.setVisible(false);
        pcmFixedSpeedSeparator.setVisible(false);
        pcmToneSeparator.setVisible(false);
        pcmOneSecSeparator.setVisible(false);
        pcmLoopPointSeparator.setVisible(false);
        pcmTone.setVisible(false);
        pcmToneFit.setVisibleWithLabel(false);
        pcmOneSec.setVisible(false);
        pcmOneSecLong.setVisibleWithLabel(false);
        pcmOneSecShort.setVisibleWithLabel(false);
        loopPointEnable.setVisible(false);
        loopPointStart.setVisibleWithLabel(false);
        loopPointEnd.setVisibleWithLabel(false);
        loadWtBtn.setVisible(false);
        clearWtBtn.setVisible(false);
        wtFileNameLabel.setVisible(false);
        loadWt2Btn.setVisible(visible);
        clearWt2Btn.setVisible(visible);
        wt2FileNameLabel.setVisible(visible);
    }
    else if (selectedWs == Opzx7PrValue::pcmIndex)
    {
        // PCM関連だけ表示
        wsSeparator.setVisible(visible);
        speed.setVisibleWithLabel(visible);
        loadPcmBtn.setVisible(visible);
        clearPcmBtn.setVisible(visible);
        pcmFileNameLabel.setVisible(visible);
        loopCount.setVisibleWithLabel(visible);
        loopCountButtons.setVisibles(visible && loopCount.isVisibleNudge());
        pcmOffset.setVisibleWithLabel(visible);
        pcmRatio.setVisibleWithLabel(visible);
        pcmFixedSpeed.setVisible(visible);
        pcmFixedSpeedSeparator.setVisible(visible);
        pcmToneSeparator.setVisible(visible);
        pcmOneSecSeparator.setVisible(visible);
        pcmLoopPointSeparator.setVisible(visible);
        pcmTone.setVisible(visible);
        pcmToneFit.setVisibleWithLabel(visible);
        pcmOneSec.setVisible(visible);
        pcmOneSecLong.setVisibleWithLabel(visible);
        pcmOneSecShort.setVisibleWithLabel(visible);
        loopPointEnable.setVisible(visible);
        loopPointStart.setVisibleWithLabel(visible);
        loopPointEnd.setVisibleWithLabel(visible);
        loadWtBtn.setVisible(false);
        clearWtBtn.setVisible(false);
        wtFileNameLabel.setVisible(false);
        loadWt2Btn.setVisible(false);
        clearWt2Btn.setVisible(false);
        wt2FileNameLabel.setVisible(false);
    }
    else {
        // 全関連非表示
        wsSeparator.setVisible(false);
        speed.setVisibleWithLabel(false);
        loadPcmBtn.setVisible(false);
        clearPcmBtn.setVisible(false);
        pcmFileNameLabel.setVisible(false);
        loopCount.setVisibleWithLabel(false);
        loopCountButtons.setVisibles(false);
        pcmOffset.setVisibleWithLabel(false);
        pcmRatio.setVisibleWithLabel(false);
        pcmFixedSpeed.setVisible(false);
        pcmFixedSpeedSeparator.setVisible(false);
        pcmToneSeparator.setVisible(false);
        pcmOneSecSeparator.setVisible(false);
        pcmLoopPointSeparator.setVisible(false);
        pcmTone.setVisible(false);
        pcmToneFit.setVisibleWithLabel(false);
        pcmOneSec.setVisible(false);
        pcmOneSecLong.setVisibleWithLabel(false);
        pcmOneSecShort.setVisibleWithLabel(false);
        loopPointEnable.setVisible(false);
        loopPointStart.setVisibleWithLabel(false);
        loopPointEnd.setVisibleWithLabel(false);
        loadWtBtn.setVisible(false);
        clearWtBtn.setVisible(false);
        wtFileNameLabel.setVisible(false);
        loadWt2Btn.setVisible(false);
        clearWt2Btn.setVisible(false);
        wt2FileNameLabel.setVisible(false);
    }
}

void GuiOpzx7::updateAlgorithmDisplay()
{
    int algIndex = algSelector.getSelectedItemIndex();

    if (algIndex < 0 || algIndex > Opzx7PrValue::Alg::max)
        return;

    // Coreのルーティング情報から FmAlgState を生成
    const auto& routing = Opzx7Core::routings[algIndex];
    FmAlgState s;
    s.numOps = Opzx7PrValue::ops;

    for (int i = 0; i < s.numOps; ++i) { // i = src
        s.isCarrier[i] = (routing.out[i] > 0.0f);
        for (int j = 0; j < s.numOps; ++j) { // j = dest
            s.mod[i][j] = (routing.mod[j][i] > 0.0f);
            s.fbMod[i][j] = (routing.fbMod[j][i] > 0.0f);
        }
    }

    // 生成したステートでグラフを描画
    algStaticGraphComp.updateState(s);

    // AlgRouting から出力に到達可能なオペレータを動的に判定
    auto activeOps = s.getActiveOperators();

    for (int i = 0; i < Opzx7PrValue::ops; ++i)
    {
        // 配列を使わず、到達可能性から判定したフラグをセット
        opActive[(size_t)i] = activeOps[i];
        opCarrier[(size_t)i] = s.isCarrier[(size_t)i];

        updateOpEnable(i, activeOps[i]);
    }
}

void GuiOpzx7::updateAlgorithmMatrixDisplay()
{
    FmAlgState s = algMatrixComp.getState();
    auto activeOps = s.getActiveOperators();

    for (int i = 0; i < Opzx7PrValue::ops; ++i)
    {
        opActive[(size_t)i] = activeOps[i];
        opCarrier[(size_t)i] = s.isCarrier[(size_t)i];

        updateOpEnable(i, activeOps[i]);
    }
}

void GuiOpzx7::updateRgDisplayAsOp(bool rgMode)
{
    rgAr.setVisibleWithLabel(rgMode);
    rgD1r.setVisibleWithLabel(rgMode);
    rgD1l.setVisibleWithLabel(rgMode);
    rgD2r.setVisibleWithLabel(rgMode);
    rgRr.setVisibleWithLabel(rgMode);
    rgTl.setVisibleWithLabel(rgMode);

    ar.setVisibleWithLabel(!rgMode);
    d1r.setVisibleWithLabel(!rgMode);
    d1l.setVisibleWithLabel(!rgMode);
    d2r.setVisibleWithLabel(!rgMode);
    rr.setVisibleWithLabel(!rgMode);
    tl.setVisibleWithLabel(!rgMode);
}

// TARGET が今どのオペレータを指しているか (0 から数える)。
int GuiOpzx7::currentOp() const
{
    return juce::jlimit(0, Opzx7PrValue::ops - 1, (int)targerOpSlider.getValue() - 1);
}

// TARGET が指すオペレータへ、設定の束縛を丸ごと移す。
//
// オペレータごとに部品を並べるのをやめたので、指し先はここで差し替える。
// 見た目は組み直さない。
void GuiOpzx7::rebind(int opIndex)
{
    const juce::String code = Opzx7PrKey::prefix + CPK::op + juce::String(opIndex);

    opNameLabel.setIndex(opIndex);

    mulDetune.rebind(code);

    rgEn.rebind(code + CPK::Fm::rgEn);

    rgAr.rebind(code + CPK::Fm::rgAr);
    rgD1r.rebind(code + CPK::Fm::rgD1r);
    rgD1l.rebind(code + CPK::Fm::rgD1l);
    rgD2r.rebind(code + CPK::Fm::rgD2r);
    rgRr.rebind(code + CPK::Fm::rgRr);
    rgTl.rebind(code + CPK::Fm::rgTl);

    ar.rebind(code + CPK::Fm::ar);
    d1r.rebind(code + CPK::Fm::d1r);
    d1l.rebind(code + CPK::Fm::d1l);
    d2r.rebind(code + CPK::Fm::d2r);
    rr.rebind(code + CPK::Fm::rr);
    tl.rebind(code + CPK::Fm::tl);

    sus.rebind(code + CPK::Fm::sus);
    xof.rebind(code + CPK::Fm::xof);
    kor.rebind(code + CPK::Fm::kor);
    alEnable.rebind(code + CPK::Fm::alEnable);
    attackLevel.rebind(code + CPK::Fm::al);

    ksEn.rebind(code + CPK::Fm::ksEn);
    ksMode.rebind(code + CPK::Fm::ksMode);
    ksrMA7.rebind(code + CPK::Fm::ksrMA7);
    kslMA7.rebind(code + CPK::Fm::kslMA7);
    ksrOPZ.rebind(code + CPK::Fm::ksrOPZ);
    kslOPZ.rebind(code + CPK::Fm::kslOPZ);
    ksBp.rebind(code + CPK::Fm::ksBp);
    ksLc.rebind(code + CPK::Fm::ksLc);
    ksRc.rebind(code + CPK::Fm::ksRc);
    ksLd.rebind(code + CPK::Fm::ksLd);
    ksRd.rebind(code + CPK::Fm::ksRd);
    ksRs.rebind(code + CPK::Fm::ksRs);

    opDelay.getSlider().rebind(code + CPK::delay);
    bypass.rebind(code + CPK::Fm::bypass);

    ws.rebind(code + CPK::Fm::ws);
    speed.rebind(code + CPK::speed);
    loopCount.getSlider().rebind(code + CPK::lpCount);
    pcmOffset.rebind(code + CPK::pcmOffset);
    pcmRatio.rebind(code + CPK::pcmRatio);
    pcmFixedSpeed.rebind(code + CPK::pcmFixedSpeed);
    pcmTone.rebind(code + CPK::pcmTone);
    pcmToneFit.rebind(code + CPK::pcmToneFit);
    pcmOneSec.rebind(code + CPK::pcmOneSec);
    pcmOneSecLong.rebind(code + CPK::pcmOneSecLong);
    pcmOneSecShort.rebind(code + CPK::pcmOneSecShort);
    loopPointEnable.rebind(code + CPK::lpEnable);
    loopPointStart.rebind(code + CPK::lpStart);
    loopPointEnd.rebind(code + CPK::lpEnd);
    updatePcmToneEnabled();

    se.rebind(code + CPK::Fm::se);
    seFreq.rebind(code + CPK::Fm::seFreq);

    mask.rebind(code + CPK::Fm::mask);

    stereoPan.rebind(code + CPK::Fm::stereoPan);
    stereoDepth.rebind(code + CPK::Fm::stereoDepth);
    stereoUseWidth.rebind(code + CPK::Fm::stereoUseWidth);
    stereoWidth.rebind(code + CPK::Fm::stereoWidth);
    updateStereoEnabled();

    pitchEnv.rebind(code);
    ssgSwEnv256.rebind(code);
    ssgSwPEnv256.rebind(code);
    ssgHwPEnvOp.rebind(code);
    wtAmpModOp.rebind(code);
    opParamEnv.rebind(code);
    opTapParam.rebind(code);
    ssgHwEnvOp.rebind(code);
    wtModOp.rebind(code);
    opSsgWave.rebind(code);
    lfo.rebind(code);
    fix.rebind(code);

    // 読み込んである素材の名前は APVTS ではなく処理側が持っている。
    // 指し先が変わったら、名前もプレビューも引き直す。
    pcmFileNameLabel.setText(juce::File(pluginOf(ctx).opzx7PcmFilePaths[opIndex]).getFileName(), juce::dontSendNotification);
    wtFileNameLabel.setText(juce::File(pluginOf(ctx).opzx7WtFilePaths[opIndex]).getFileName(), juce::dontSendNotification);
    wt2FileNameLabel.setText(juce::File(pluginOf(ctx).opzx7Wt2FilePaths[opIndex]).getFileName(), juce::dontSendNotification);

    updateSePreview();
    updateWsPreview();
}

// 指し先を切り替える。
//
// 設定の束縛を移し、枠線を付け替える。開き直したときに続きから
// 触れるよう、指し先は覚えておく。
void GuiOpzx7::applyOpTarget()
{
    const int op = currentOp();

    pluginOf(ctx).apvts.state.setProperty(ProcessorStateKey::opzx7Target, op, nullptr);

    rebind(op);

    for (int i = 0; i < Opzx7PrValue::ops; ++i) cells[(size_t)i].setActive(i == op);

    // 大きな枠は指した枠を写す
    bigCell.follow(&cells[(size_t)op]);

    // 鳴っていないオペレータは触れないようにしてある。指し先が変わったので
    // 入り切りを引き直す。
    if (algModeSelector.getSelectedItemIndex() == 0) updateAlgorithmDisplay();
    else updateAlgorithmMatrixDisplay();
}

// 指し先を一時的に動かして何かをする。
//
// 設定はひとそろいしか無いので、TARGET が指していないオペレータを
// 読み書きするには、いったんそこへ繋ぎ替えるしかない。
// 終わったら必ず元へ戻す。
void GuiOpzx7::withOp(int opIndex, const std::function<void()>& fn)
{
    const int keep = currentOp();

    if (opIndex != keep) rebind(opIndex);

    fn();

    if (opIndex != keep) rebind(keep);
}

// 絵をまとめて切り替える。
//
// どれを映すかは絵ごとではなく、全部そろえる。並べた絵を見比べる
// ためのものなので、一枚ずつ違うものを映しても比べようがない。
void GuiOpzx7::setGraphMode(GuiEnvGraphMode mode)
{
    currentGraphMode = mode;

    // 札は排他。押したものだけを入れる。
    graphBtnAmp.setToggleState(mode == GuiEnvGraphMode::Amp, juce::dontSendNotification);
    graphBtnPitch.setToggleState(mode == GuiEnvGraphMode::Pitch, juce::dontSendNotification);
    graphBtnSsg256.setToggleState(mode == GuiEnvGraphMode::SsgSw256, juce::dontSendNotification);
    graphBtnSsgP256.setToggleState(mode == GuiEnvGraphMode::SsgSwP256, juce::dontSendNotification);
    graphBtnParam.setToggleState(mode == GuiEnvGraphMode::ParamEnv256, juce::dontSendNotification);

    for (int i = 0; i < Opzx7PrValue::ops; ++i) updateOpGraph(i);
}

void GuiOpzx7::updatePresetName(const juce::String& name)
{
    presetName.updatePresetName(name);
}

bool GuiOpzx7::keyPressed(const juce::KeyPress& key)
{
    // Ctrl を押しているときは TARGET を動かす。数字だけを押したときの
    // MML より先に見ること。あちらは修飾キーを見ていないので、
    // 後ろへ置くと Ctrl + 数字まで MML が食べてしまう。
    if (moveTargetByKey(targerOpSlider, key)) return true;

    int opIndex = -1;
    int code = key.getKeyCode();
    juce::ModifierKeys metaKeys = key.getModifiers();

    // 通常の 1〜8キー、または テンキーの 1〜8 を判定。
    // OPZX7 は 8 オペレータなので、7 と 8 まで受ける。
    if (code == '1' || code == juce::KeyPress::numberPad1) opIndex = 0;
    else if (code == '2' || code == juce::KeyPress::numberPad2) opIndex = 1;
    else if (code == '3' || code == juce::KeyPress::numberPad3) opIndex = 2;
    else if (code == '4' || code == juce::KeyPress::numberPad4) opIndex = 3;
    else if (code == '5' || code == juce::KeyPress::numberPad5) opIndex = 4;
    else if (code == '6' || code == juce::KeyPress::numberPad6) opIndex = 5;
    else if (code == '7' || code == juce::KeyPress::numberPad7) opIndex = 6;
    else if (code == '8' || code == juce::KeyPress::numberPad8) opIndex = 7;

    if (opIndex == -1) return false; // 他のキーなら無視（通常処理へ）

    // 数字はそのままオペレータ番号を指す。TARGET は動かさない。
    //
    // 設定はひとそろいしか無いので、ここで指し先を動かすと、MML を
    // 入れるつもりで押しただけで今見ているオペレータが入れ替わる。
    //
    // 鳴っていないオペレータには何もしない。以前はつまみが押せるかどうかで
    // 見ていたが、つまみは TARGET のぶんしか無くなったので、
    // アルゴリズムから出した表を見る。
    if (!opActive[(size_t)opIndex]) return true;

    const juce::String opPrefix = Opzx7PrKey::prefix + CPK::op + juce::String(opIndex);

    // Altキーを押しながら -> マスクのON/OFF、それ以外 -> MML の窓
    if (metaKeys.isAltDown()) {
        const juce::String id = opPrefix + CPK::Fm::mask;

        setParamValue(id, getParamValue(id) >= 0.5f ? 0.0f : 1.0f);
    }
    else {
        GuiMml::openDialog(this, opIndex, mmlHint,
            [this, opIndex](juce::String mml) {
                // 書き込む先は押された番号のオペレータ。TARGET は元へ戻す。
                withOp(opIndex, [this, mml] { this->applyMmlString(mml); });
            });
    }

    return true; // キー入力を消費したことをJUCEに伝える
}

void GuiOpzx7::copyFmParamsToString()
{
    // オペレータごとに部品を並べるのをやめたので、値はつまみからではなく
    // パラメータから直に採る。画面へ出ているのは TARGET の 1 本だけで、
    // MML には 4 本ぶんが要る。
    //
    // 選ぶ形のパラメータは、つまみの選択番号と同じ値を持っている。
    auto& apvts = pluginOf(ctx).apvts;

    auto opVal = [&apvts](int index, const juce::String& key) {
        return (int)GuiGraphValues::value(apvts, Opzx7PrKey::prefix + CPK::op + juce::String(index) + key);
        };

    auto formatOpExt = [&opVal](int index) {
        // ' MUL AR DR SL RR TL KSR KSL
        return juce::String::formatted(
            u8"MUL%d DT1%+d DT2+%d AR%d D1R%d D1L%d D2R%d RR%d TL%d\n",
            opVal(index, CPK::mul),
            opVal(index, CPK::dt),
            opVal(index, CPK::dt2),
            opVal(index, CPK::Fm::rgAr),
            opVal(index, CPK::Fm::rgD1r),
            opVal(index, CPK::Fm::rgD1l),
            opVal(index, CPK::Fm::rgD2r),
            opVal(index, CPK::Fm::rgRr),
            opVal(index, CPK::Fm::rgTl)
        );
        };
    auto formatOpsExt = [&formatOpExt]() {
        return formatOpExt(0) + formatOpExt(1) + formatOpExt(2) + formatOpExt(3);
        };

    juce::String mml = juce::String("[OPZX7]\n")
        + FmMml::extMmlHeader
        + formatOpsExt();
    juce::SystemClipboard::copyTextToClipboard(mml);
}

void GuiOpzx7::copyFmParamsToObject()
{

}

void GuiOpzx7::pasteFmParamsFromObject()
{

}

void GuiOpzx7::initParams()
{
    pluginOf(ctx).initParams("OPZX7_");

    for (int i = 0; i < Opzx7PrValue::ops; i++)
    {
        pluginOf(ctx).unloadOpzx7PcmFile(i);
        updatePcmFileName(i, Io::empty);

        pluginOf(ctx).unloadOpzx7WtFile(i);
        updateWtFileName(i, Io::empty);

        pluginOf(ctx).unloadOpzx7Wt2File(i);
        updateWt2FileName(i, Io::empty);
    }
}

// 設定ひとそろいの置き方。
//
// 一番上が TARGET の帯、その下に区切り線、そこから下が区分。
// 区分は縦に積まず横へ並べ、あふれたぶんは横の送り棒で送る。
void GuiOpzx7::layoutOpPanel(juce::Rectangle<int> area)
{
    {
        auto row = area.removeFromTop(20);
        const auto rowAll = row;
        auto slot = row.removeFromLeft(Opzx7GuiValue::Fm::Op::Col::targetWidth);

        layoutMain({ .mainRect = slot, .label = &targerOpSlider.label, .component = &targerOpSlider });

        row.removeFromLeft(Opzx7GuiValue::Fm::Op::Col::targetGap);

        // TARGET のすぐ右が、いま指しているものの名前。
        opNameLabel.setBounds(row.removeFromLeft(Opzx7GuiValue::Fm::Op::Col::nameWidth).withHeight(18));

        // 名前と切り替えの間だけを空ける。
        row.removeFromLeft(Opzx7GuiValue::Fm::Op::Col::nameGap);

        // その右が、どのエンベロープを映すかの切り替え。
        {
            const int w = Opzx7GuiValue::ParamGroup::Graph::ModeButtonWidth;

            auto btnRow = row.removeFromLeft(w * 5).withHeight(Opzx7GuiValue::ParamGroup::Graph::ButtonHeight);

            graphBtnAmp.setBounds(btnRow.removeFromLeft(w));
            graphBtnPitch.setBounds(btnRow.removeFromLeft(w));
            graphBtnSsg256.setBounds(btnRow.removeFromLeft(w));
            graphBtnSsgP256.setBounds(btnRow.removeFromLeft(w));
            graphBtnParam.setBounds(btnRow);
        }

        // 少し空けて、枠を全て開く・全て閉じる
        groupFolds.layoutButtons(row, Opzx7GuiValue::ParamGroup::Graph::ButtonHeight);

        // 帯の背後へ板を敷く。左端から切り替えの右端まで
        opTargetBoard.setBounds(rowAll.withRight(row.getX()).expanded(2, 1));
    }

    opTargetSeparator.layoutComponent(area);

    stripViewport.setBounds(area);

    const int colW = Opzx7GuiValue::Fm::Op::Col::width;
    const int colGap = Opzx7GuiValue::Fm::Op::Col::gap;

    // 横の送り棒が出るぶんだけ、中身の丈を短くする。
    const int colH = juce::jmax(1, area.getHeight() - stripViewport.getScrollBarThickness());

    int x = 0;

    // 1 列を切り出して、中身を上から積む。
    // 簡易表示モードで隠す区分は、列ごと出さない。隠したぶんだけ
    // 右の列が左へ詰まる。
    auto layoutCol = [&](GuiScrollGroup& group, bool show, auto&& body)
        {
            // 非表示にした枠 (4.5.0) も列ごと出さない
            if (!show || group.isGroupHidden()) {
                group.setVisible(false);

                return;
            }

            group.setVisible(true);

            juce::Rectangle<int> colArea(x, 0, colW, colH);

            x += group.columnWidth(colW) + colGap;

            group.setBounds(colArea.withWidth(group.columnWidth(colW)));

            auto inner = colArea.reduced(Opzx7GuiValue::Group::Padding::width, Opzx7GuiValue::Group::Padding::height);

            inner.removeFromTop(Opzx7GuiValue::Group::TitlePaddingTop);

            group.setViewportCustomBounds(inner.translated(-colArea.getX(), -colArea.getY()));

            juce::Rectangle<int> rect(0, 0, group.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

            body(rect);

            group.setContentHeight(rect.getY() + 20);
        };

    const auto shown = [this](SimpleView::Cat cat) { return pluginOf(ctx).isSimpleShown(cat); };

    // レジスタの値で触るかどうかと、選んでいる波形。どちらも区分の中身を
    // 変えるので、先に引いておく。
    const bool rgMode = rgEn.getToggleState();
    const int selectedWs = ws.getSelectedItemIndex();

    layoutCol(colAmp, true, [&](juce::Rectangle<int>& rect) {
        layoutOpAmpCat(rect, rgMode);

        layoutOpOptionalCat(rect);
        layoutOpPannerCat(rect);
        layoutOpSsgEnvCat(rect);
        });

    layoutCol(colKs, true, [&](juce::Rectangle<int>& rect) {
        layoutOpKsCat(rect, rgMode);

        mulDetune.setCategoryVisible(true);
        mulDetune.layoutComponent(rect);

        fix.setCategoryVisible(shown(SimpleView::Fix));
        fix.layoutComponent(rect);
        });

    // PARAM ENV[256] (4.0.0 の TL ENV の代わり)。KEY SCALE / MUL/DET / FIX の右に、独立した列で置く
    layoutCol(colParamEnv, pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv), [&](juce::Rectangle<int>& rect) {
        opParamEnv.setCategoryVisible(true);
        opParamEnv.layoutComponent(rect);
        });

    // TAP PARAM SEQUENCER (オペレーター)。PARAM ENV の右
    layoutCol(colTapParam, pluginOf(ctx).isSimpleShown(SimpleView::TapParam), [&](juce::Rectangle<int>& rect) {
        opTapParam.setCategoryVisible(true);
        opTapParam.layoutComponent(rect);
        });

    layoutCol(colWs, true, [&](juce::Rectangle<int>& rect) {
        layoutOpWsCat(rect, selectedWs);

        // PSG/SSG (4.5.0) を選んでいるときだけ、SSG の区分を WAVE SHAPE の区分に続けて並べる。
        // PCM・WT の設定と同じく、WAVE SHAPE の区分を畳んだら一緒に隠す。
        // DUTY と TRIANGLE / SAW は FORM で出し分ける。PSG/SSG へ切り替えたときは区分を閉じる
        opSsgWave.layoutComponent(rect, selectedWs == Opzx7PrValue::ssgIndex, catWaveShape.isDetailVisible());
        });

    layoutCol(colSsgHwEnv, shown(SimpleView::SsgHwAmpEnv), [&](juce::Rectangle<int>& rect) {
        ssgHwEnvOp.setCategoryVisible(true);
        ssgHwEnvOp.layoutComponent(rect);
        });

    layoutCol(colSsgSwEnv256, shown(SimpleView::SsgSwAmpEnv256), [&](juce::Rectangle<int>& rect) {
        ssgSwEnv256.setCategoryVisible(true);
        ssgSwEnv256.layoutComponent(rect);
        });

    layoutCol(colAmpMod, shown(SimpleView::WtAmpMod), [&](juce::Rectangle<int>& rect) {
        wtAmpModOp.setCategoryVisible(true);
        wtAmpModOp.layoutComponent(rect);
        });

    layoutCol(colPitchEnv, shown(SimpleView::PitchEnv), [&](juce::Rectangle<int>& rect) {
        pitchEnv.setCategoryVisible(true);
        pitchEnv.layoutComponent(rect);
        });

    layoutCol(colSsgHwPEnv, shown(SimpleView::SsgHwPitchEnv), [&](juce::Rectangle<int>& rect) {
        ssgHwPEnvOp.setCategoryVisible(true);
        ssgHwPEnvOp.layoutComponent(rect);
        });

    layoutCol(colSsgSwPEnv256, shown(SimpleView::SsgSwPitchEnv256), [&](juce::Rectangle<int>& rect) {
        ssgSwPEnv256.setCategoryVisible(true);
        ssgSwPEnv256.layoutComponent(rect);
        });

    layoutCol(colMod, shown(SimpleView::WtPitchMod), [&](juce::Rectangle<int>& rect) {
        wtModOp.setCategoryVisible(true);
        wtModOp.layoutComponent(rect);
        });

    layoutCol(colLfo, true, [&](juce::Rectangle<int>& rect) {
        lfo.setCategoryVisible(true);
        lfo.layoutComponent(rect);
        });

    // MASK と MML の札も 1 列へまとめてある。
    layoutCol(colMask, true, [&](juce::Rectangle<int>& rect) {
        layoutOpMaskCat(rect);

        mmlSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .component = &mml, .paddingBottom = 0 });
        });

    stripCanvas.setSize(juce::jmax(1, x - colGap), colH);

    updateOnWsChange();
}

void GuiOpzx7::layoutUtilityCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &utilityCat });

    bool visible = utilityCat.isDetailVisible();

    // IM/EX のまとまりの出し入れ (4.5.0)。隠しても、まとまりの上の区切り線は残す
    const bool opIeShown = visible && opIeToggle.isShown();
    const bool chIeShown = visible && chIeToggle.isShown();
    opIeToggle.setVisible(visible);
    chIeToggle.setVisible(visible);

    pathRoot.setVisible(visible);

    importFmBtn.setVisible(chIeShown);

    ieOpLfo.setVisible(opIeShown);
    ieOpDetune.setVisible(opIeShown);
    ieOpPitchEnv.setVisible(opIeShown);
    ieOpSsgSwEnv256.setVisible(opIeShown);
    ieOpSsgSwPEnv256.setVisible(opIeShown);
    ieOpSsgHwPEnv.setVisible(opIeShown);
    ieOpWtAmpMod.setVisible(opIeShown);
    ieOpSsgHwEnv.setVisible(opIeShown);
    ieOpWtMod.setVisible(opIeShown);
    ieOpPcmPlay.setVisible(opIeShown);
    ieOpChParam.setVisible(opIeShown);
    uSep003.setVisible(visible);
    ieAlgFb.setVisible(chIeShown);
    ieAmpEnvG.setVisible(chIeShown);
    ieSsgHwEnv.setVisible(chIeShown);
    ieSsgHwPEnv.setVisible(chIeShown);
    ieWtMod.setVisible(chIeShown);
    ieWtAmpMod.setVisible(chIeShown);
    ieSsgSwEnv256.setVisible(chIeShown);
    ieSsgSwPEnv256g.setVisible(chIeShown);
    ieLfo.setVisible(chIeShown);
    ieUnison.setVisible(chIeShown);
    ieQuality.setVisible(chIeShown);
    ieChParam.setVisible(chIeShown);

    if (visible)
    {
        pathRoot.layoutComponent(rect);


        // 出し入れのボタンは中身の上
        opIeToggle.layoutComponent(rect);

        if (opIeShown) {
            ieOpLfo.layoutComponent(rect);
            rect.removeFromTop(4);
            ieOpDetune.layoutComponent(rect);
            rect.removeFromTop(4);
            ieOpPitchEnv.layoutComponent(rect);
            rect.removeFromTop(4);
            ieOpSsgSwEnv256.layoutComponent(rect);
            rect.removeFromTop(4);
            ieOpSsgSwPEnv256.layoutComponent(rect);
            ieOpSsgHwPEnv.layoutComponent(rect);
            ieOpWtAmpMod.layoutComponent(rect);
            ieOpSsgHwEnv.layoutComponent(rect);
            ieOpWtMod.layoutComponent(rect);
            rect.removeFromTop(4);
            ieOpPcmPlay.layoutComponent(rect);
            rect.removeFromTop(4);
            ieOpChParam.layoutComponent(rect);
        }
        rect.removeFromTop(4);

        // 出し入れのボタンは区切り線の下・中身の上
        uSep003.layoutComponent(rect);

        chIeToggle.layoutComponent(rect);

        if (chIeShown) {
            ieAlgFb.layoutComponent(rect);
            rect.removeFromTop(4);
            ieAmpEnvG.layoutComponent(rect);
            rect.removeFromTop(4);
            ieSsgHwEnv.layoutComponent(rect);
            ieSsgHwPEnv.layoutComponent(rect);
            rect.removeFromTop(4);
            ieWtMod.layoutComponent(rect);
            ieWtAmpMod.layoutComponent(rect);
            rect.removeFromTop(4);
            ieSsgSwEnv256.layoutComponent(rect);
            rect.removeFromTop(4);
            ieSsgSwPEnv256g.layoutComponent(rect);
            rect.removeFromTop(4);
            ieLfo.layoutComponent(rect);
            rect.removeFromTop(4);
            ieUnison.layoutComponent(rect);
            rect.removeFromTop(4);
            ieQuality.layoutComponent(rect);
            rect.removeFromTop(4);
            ieChParam.layoutComponent(rect);

            rect.removeFromTop(4);

            layoutMain({ .mainRect = rect, .component = &importFmBtn });
        }

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpzx7::layoutOpMaskCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &catMask });

    bool visibleMask = catMask.isDetailVisible();

    mask.setVisible(visibleMask);

    if (visibleMask)
    {
        layoutRow({ .rowRect = rect, .component = &mask });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }

    // MASK の下に EDIT
    opEditComponent.layoutComponentRow(rect);

    // EDIT の後ろには分類の外の行 (セパレータや MML) が続くので、
    // 板をここで閉じないと 1 行ぶん下まで伸びてしまう。
    closeCategoryBackdrops(opEditComponent.category().getParentComponent(), rect.getY());
}

void GuiOpzx7::layoutQualityCat(juce::Rectangle<int>& rect) {
    qualityComponent.layoutComponent(rect);
}

void GuiOpzx7::layoutPanpotCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &panCat });

    bool visible = panCat.isDetailVisible();

    panpotEnableToggle.setVisible(visible);
    panpotSlider.setVisibleWithLabel(visible);
    panToLBtn.setVisible(visible);
    panToCBtn.setVisible(visible);
    panToRBtn.setVisible(visible);
    opStereoToggle.setVisible(visible);

    if (visible)
    {
        layoutMain({ .mainRect = rect, .component = &panpotEnableToggle });
        layoutMain({ .mainRect = rect, .label = &panpotSlider.label, .component = &panpotSlider });
        layoutMainThreeComps({ .rect = rect, .comp1 = &panToLBtn, .comp2 = &panToCBtn, .comp3 = &panToRBtn });
        layoutMain({ .mainRect = rect, .component = &opStereoToggle });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

// オペレータの SSG HW ENV の形を描き直す。
//
// 選べる並びは先頭が「掛けない」で、そのあとに実機の 8 種類が続く。
// 実際の形の番号は 1 つずれるので、そのぶんを引いて渡す。
void GuiOpzx7::updateSePreview()
{
    int selected = se.getSelectedItemIndex();

    if (selected <= 0)
    {
        // 掛けないときは平らな線にする
        sePreview.setPoints(std::vector<float>(2, 1.0f), false);

        return;
    }

    sePreview.setPoints(
        WavePreviewSource::ssgHwEnv(selected - 1, 0.0f, 1.0f, false), false);
}

void GuiOpzx7::layoutOpSsgEnvCat(juce::Rectangle<int>& rect)
{
    layoutRowCategory({ .rowRect = rect, .component = &catSsgEnv });

    bool visible = catSsgEnv.isDetailVisible();

    se.setVisibleWithLabel(visible);
    seFreq.setVisibleWithLabel(visible);
    sePreview.setVisible(visible);

    if (visible)
    {
        layoutRow({ .rowRect = rect, .label = &se.label, .component = &se });
        layoutRow({ .rowRect = rect, .label = &seFreq.label, .component = &seFreq, });

        sePreview.setBounds(rect.removeFromTop(GuiWavePreview::defaultHeight));
        rect.removeFromTop(3);

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

// ============================================================================
// チップ全体のエンベロープを見るグラフ
// ============================================================================
// オペレータごとのグラフと同じ作りで、対象がチップ全体の 3 つになる。
// 値が変わったときだけ描き直すので、常時の負荷は無い。
void GuiOpzx7::setupGlobalGraph()
{
    addAndMakeVisible(&gGraph);

    // 4.0.0: 横方向の拡大 (x1〜x32、ホイール、右ボタンで送る)
    gGraph.setZoomable(true);

    gGraphBtnAmp.setup({ .parent = *this, .title = "AMP", .isReset = false, .isResized = false, .isRadio = true });
    gGraphBtnAmp.setToggleState(true, juce::dontSendNotification);
    gGraphBtnAmp.onClick = [this] { setGlobalGraphMode(GlobalGraphMode::Amp); };

    gGraphBtnSsg256.setup({ .parent = *this, .title = "S256", .isReset = false, .isResized = false, .isRadio = true });
    gGraphBtnSsg256.onClick = [this] { setGlobalGraphMode(GlobalGraphMode::SsgSw256); };

    gGraphBtnSsgP256.setup({ .parent = *this, .title = "P256", .isReset = false, .isResized = false, .isRadio = true });
    gGraphBtnSsgP256.onClick = [this] { setGlobalGraphMode(GlobalGraphMode::SsgSwP256); };

    // PARAM ENV[256] (4.3.0)。鳴っている位置も出す
    gGraphBtnParam.setup({ .parent = *this, .title = "PRM", .isReset = false, .isResized = false, .isRadio = true });
    gGraphBtnParam.onClick = [this] { setGlobalGraphMode(GlobalGraphMode::ParamEnv256); };

    auto repaintGraph = [this]() {
        if (this->isUpdatingGraph) return;

        // 旗は必ず下ろす。途中で抜けたときに立ちっぱなしになると、
        // 以後グラフの更新が全部素通りしてしまうため。
        const juce::ScopedValueSetter<bool> guard(this->isUpdatingGraph, true);

        this->updateGlobalGraph();
        };

    ampEnvComponent.setupGraph(repaintGraph);
    ssgSwEnv256g.setupGraph(repaintGraph);
    ssgSwPEnv256g.setupGraph(repaintGraph);
    paramEnv.setupGraph(repaintGraph);

    gGraphSeparator.setupComponent(*this);
}

void GuiOpzx7::layoutGlobalGraph(juce::Rectangle<int>& rect)
{
    auto mainArea = rect.removeFromTop(Opzx7GuiValue::MainGroup::Graph::height + NormalSeparator::getHeight());

    gGraphSeparator.layoutComponentBottom(mainArea);

    auto btnArea = mainArea.removeFromBottom(Opzx7GuiValue::MainGroup::Graph::ButtonHeight);
    int btnWidth = btnArea.getWidth() / 4;

    gGraphBtnAmp.setBounds(btnArea.removeFromLeft(btnWidth));
    gGraphBtnSsg256.setBounds(btnArea.removeFromLeft(btnWidth));
    gGraphBtnSsgP256.setBounds(btnArea.removeFromLeft(btnWidth));
    gGraphBtnParam.setBounds(btnArea);

    gGraph.setBounds(mainArea);
}

void GuiOpzx7::updateGlobalGraph()
{
    // カーブモードが有効かどうかを判定
    // カーブを使うかどうかは処理側が持っている。画面から引くと、
    // どのタブを開いても Curve タブまで一緒に組み上がってしまう。
    bool isCurveMode = pluginOf(ctx).prCurve.getEnable();
    if (currentGlobalGraphMode == GlobalGraphMode::SsgSw256) {
        ssgSwEnv256g.updateGraph(gGraph, p_curveCore, isCurveMode, 0);
    }
    else if (currentGlobalGraphMode == GlobalGraphMode::SsgSwP256) {
        ssgSwPEnv256g.updateGraph(gGraph, p_curveCore, isCurveMode, 0);
    }
    else if (currentGlobalGraphMode == GlobalGraphMode::ParamEnv256) {
        paramEnv.updateGraph(gGraph, p_curveCore, isCurveMode, 0);
    }
    else {
        ampEnvComponent.updateGraph(gGraph, p_curveCore, isCurveMode, 0);
    }
}

void GuiOpzx7::setGlobalGraphMode(GlobalGraphMode mode)
{
    currentGlobalGraphMode = mode;

    // ラジオボタン的な排他制御
    gGraphBtnAmp.setToggleState(mode == GlobalGraphMode::Amp, juce::dontSendNotification);
    gGraphBtnSsg256.setToggleState(mode == GlobalGraphMode::SsgSw256, juce::dontSendNotification);
    gGraphBtnSsgP256.setToggleState(mode == GlobalGraphMode::SsgSwP256, juce::dontSendNotification);
    gGraphBtnParam.setToggleState(mode == GlobalGraphMode::ParamEnv256, juce::dontSendNotification);

    updateGlobalGraph();
}

// つまみが動いたら、上の絵を描き直してもらうためのつなぎ。
//
// グラフそのものはここには無い。オペレータの数だけ同時に出るので、
// 設定の側で持つわけにいかない。描き直すのは TARGET が指している
// 1 枚だけでよい。ほかのオペレータの値は変わっていない。
void GuiOpzx7::setupOpGraphWiring()
{
    auto repaintGraph = [this]() {
        if (this->isUpdatingGraph) return; // 既に更新中なら無視

        // 旗は必ず下ろす。途中で抜けたときに立ちっぱなしになると、
        // 以後グラフの更新が全部素通りしてしまうため。
        const juce::ScopedValueSetter<bool> guard(this->isUpdatingGraph, true);

        this->updateOpGraph(this->currentOp());
        };

    bypass.onStateChange = repaintGraph;
    xof.onStateChange = repaintGraph;
    kor.onStateChange = repaintGraph;
    sus.onStateChange = repaintGraph;
    alEnable.onStateChange = repaintGraph;
    attackLevel.onValueChange = repaintGraph;

    // 生の値とレジスタの値、どちらを使っていてもグラフは描き直す。
    ar.onValueChange = repaintGraph;
    d1r.onValueChange = repaintGraph;
    d1l.onValueChange = repaintGraph;
    d2r.onValueChange = repaintGraph;
    rr.onValueChange = repaintGraph;
    tl.onValueChange = repaintGraph;

    rgAr.onValueChange = repaintGraph;
    rgD1r.onValueChange = repaintGraph;
    rgD1l.onValueChange = repaintGraph;
    rgD2r.onValueChange = repaintGraph;
    rgRr.onValueChange = repaintGraph;
    rgTl.onValueChange = repaintGraph;

    pitchEnv.setupGraph(repaintGraph);
    ssgSwEnv256.setupGraph(repaintGraph);
    ssgSwPEnv256.setupGraph(repaintGraph);
    opParamEnv.setupGraph(repaintGraph);
}

void GuiOpzx7::layoutOpKsCat(juce::Rectangle<int>& rect, bool rgMode) {
    layoutRowCategory({ .rowRect = rect, .component = &ksCat });

    bool visible = ksCat.isDetailVisible();
    Opzx7AdddrKeyScaleMode mode = (Opzx7AdddrKeyScaleMode)(ksMode.getSelectedItemIndex());

    ksEn.setVisible(visible && !rgMode);
    ksMode.setVisibleWithLabel(visible);
    ksrMA7.setVisible(visible && mode == Opzx7AdddrKeyScaleMode::MA7);
    kslMA7.setVisibleWithLabel(visible && mode == Opzx7AdddrKeyScaleMode::MA7);
    ksrOPZ.setVisibleWithLabel(visible && mode == Opzx7AdddrKeyScaleMode::OPZ);
    kslOPZ.setVisibleWithLabel(visible && mode == Opzx7AdddrKeyScaleMode::OPZ);
    ksBp.setVisibleWithLabel(visible && mode == Opzx7AdddrKeyScaleMode::OPS);
    ksBp.setVisibleWithLabel(visible && mode == Opzx7AdddrKeyScaleMode::OPS);
    ksLc.setVisibleWithLabel(visible && mode == Opzx7AdddrKeyScaleMode::OPS);
    ksRc.setVisibleWithLabel(visible && mode == Opzx7AdddrKeyScaleMode::OPS);
    ksLd.setVisibleWithLabel(visible && mode == Opzx7AdddrKeyScaleMode::OPS);
    ksRd.setVisibleWithLabel(visible && mode == Opzx7AdddrKeyScaleMode::OPS);
    ksRs.setVisibleWithLabel(visible && mode == Opzx7AdddrKeyScaleMode::OPS);

    if (visible) {
        if (!rgMode) {
            layoutRow({ .rowRect = rect, .component = &ksEn });
        }

        layoutRow({ .rowRect = rect, .label = &ksMode.label, .component = &ksMode });

        switch (mode) {
        case Opzx7AdddrKeyScaleMode::MA7:
            layoutRow({ .rowRect = rect, .component = &ksrMA7 });
            layoutRow({ .rowRect = rect, .label = &kslMA7.label, .component = &kslMA7 });
            break;
        case Opzx7AdddrKeyScaleMode::OPZ:
            layoutRow({ .rowRect = rect, .label = &ksrOPZ.label, .component = &ksrOPZ });
            layoutRow({ .rowRect = rect, .label = &kslOPZ.label, .component = &kslOPZ });
            break;
        case Opzx7AdddrKeyScaleMode::OPS:
            layoutRow({ .rowRect = rect, .label = &ksBp.label, .component = &ksBp });
            layoutRow({ .rowRect = rect, .label = &ksLc.label, .component = &ksLc });
            layoutRow({ .rowRect = rect, .label = &ksRc.label, .component = &ksRc });
            layoutRow({ .rowRect = rect, .label = &ksLd.label, .component = &ksLd });
            layoutRow({ .rowRect = rect, .label = &ksRd.label, .component = &ksRd });
            layoutRow({ .rowRect = rect, .label = &ksRs.label, .component = &ksRs });
            break;
        }

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpzx7::layoutOpAmpCat(juce::Rectangle<int>& rect, bool rgMode) {
    layoutRowCategory({ .rowRect = rect, .component = &catAmp });

    bool visible = catAmp.isDetailVisible();

    rgEn.setVisible(visible);
	rgSeparator.setVisible(visible);
    rgAr.setVisibleWithLabel(visible && rgMode);
    rgD1r.setVisibleWithLabel(visible && rgMode);
    rgD1l.setVisibleWithLabel(visible && rgMode);
    rgD2r.setVisibleWithLabel(visible && rgMode);
    rgRr.setVisibleWithLabel(visible && rgMode);
    rgTl.setVisibleWithLabel(visible && rgMode);
    ar.setVisibleWithLabel(visible && !rgMode);
    d1r.setVisibleWithLabel(visible && !rgMode);
    d1l.setVisibleWithLabel(visible && !rgMode);
    d2r.setVisibleWithLabel(visible && !rgMode);
    rr.setVisibleWithLabel(visible && !rgMode);
    tl.setVisibleWithLabel(visible && !rgMode);
	optionalSeparator.setVisible(visible);
    sus.setVisible(visible);
    xof.setVisible(visible);
    kor.setVisible(visible);

    const bool alShown = visible && alToggle.isShown();

    alSeparator.setVisible(visible);
    alToggle.setVisible(visible);
    alEnable.setVisible(alShown);
    attackLevel.setVisibleWithLabel(alShown);

    if (visible) {
        layoutRow({ .rowRect = rect, .component = &rgEn });
		rgSeparator.layoutComponent(rect);
        updateRgDisplayAsOp(rgMode);
        if (rgMode)
        {
            layoutRow({ .rowRect = rect, .label = &rgAr.label, .component = &rgAr });
            layoutRow({ .rowRect = rect, .label = &rgD1r.label, .component = &rgD1r });
            layoutRow({ .rowRect = rect, .label = &rgD1l.label, .component = &rgD1l });
            layoutRow({ .rowRect = rect, .label = &rgD2r.label, .component = &rgD2r });
            layoutRow({ .rowRect = rect, .label = &rgRr.label, .component = &rgRr });
            layoutRow({ .rowRect = rect, .label = &rgTl.label, .component = &rgTl });
        }
        else
        {
            layoutRow({ .rowRect = rect, .label = &ar.label, .component = &ar });
            layoutRow({ .rowRect = rect, .label = &d1r.label, .component = &d1r });
            layoutRow({ .rowRect = rect, .label = &d1l.label, .component = &d1l });
            layoutRow({ .rowRect = rect, .label = &d2r.label, .component = &d2r });
            layoutRow({ .rowRect = rect, .label = &rr.label, .component = &rr });
            layoutRow({ .rowRect = rect, .label = &tl.label, .component = &tl });
        }

		optionalSeparator.layoutComponent(rect);
        layoutRow({ .rowRect = rect, .component = &sus });
        layoutRow({ .rowRect = rect, .component = &xof });
        layoutRow({ .rowRect = rect, .component = &kor });

        // AL (4.5.0)
        alSeparator.layoutComponent(rect);
        alToggle.layoutComponentRow(rect);

        if (alShown) {
            layoutRow({ .rowRect = rect, .component = &alEnable });
            layoutRow({ .rowRect = rect, .label = &attackLevel.label, .component = &attackLevel });
        }

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpzx7::layoutOpWsCat(juce::Rectangle<int>& rect, int selectedWs) {
    layoutRowCategory({ .rowRect = rect, .component = &catWaveShape });

    bool visible = catWaveShape.isDetailVisible();

    // 速さという概念があるのは、素材を回して鳴らす 3 つだけ
    const bool isSampleWs = selectedWs == Opzx7PrValue::pcmIndex
        || selectedWs == Opzx7PrValue::wtIndex
        || selectedWs == Opzx7PrValue::wt2Index;

    ws.setVisibleWithLabel(visible);
    wsPreview.setVisible(visible);
    speed.setVisibleWithLabel(visible && isSampleWs);
    wsSeparator.setVisible(visible && selectedWs == Opzx7PrValue::pcmIndex);
    loadPcmBtn.setVisible(visible && selectedWs == Opzx7PrValue::pcmIndex);
    pcmFileNameLabel.setVisible(visible && selectedWs == Opzx7PrValue::pcmIndex);
    clearPcmBtn.setVisible(visible && selectedWs == Opzx7PrValue::pcmIndex);
    loopCount.setVisibleWithLabel(visible && selectedWs == Opzx7PrValue::pcmIndex);
    loopCountButtons.setVisibles((visible && selectedWs == Opzx7PrValue::pcmIndex) && loopCount.isVisibleNudge());
    pcmOffset.setVisibleWithLabel(visible && selectedWs == Opzx7PrValue::pcmIndex);
    pcmRatio.setVisibleWithLabel(visible && selectedWs == Opzx7PrValue::pcmIndex);
    pcmFixedSpeed.setVisible(visible && selectedWs == Opzx7PrValue::pcmIndex);
    pcmFixedSpeedSeparator.setVisible(visible && selectedWs == Opzx7PrValue::pcmIndex);
    pcmToneSeparator.setVisible(visible && selectedWs == Opzx7PrValue::pcmIndex);
    pcmOneSecSeparator.setVisible(visible && selectedWs == Opzx7PrValue::pcmIndex);
    pcmLoopPointSeparator.setVisible(visible && selectedWs == Opzx7PrValue::pcmIndex);
    pcmTone.setVisible(visible && selectedWs == Opzx7PrValue::pcmIndex);
    pcmToneFit.setVisibleWithLabel(visible && selectedWs == Opzx7PrValue::pcmIndex);
    pcmOneSec.setVisible(visible && selectedWs == Opzx7PrValue::pcmIndex);
    pcmOneSecLong.setVisibleWithLabel(visible && selectedWs == Opzx7PrValue::pcmIndex);
    pcmOneSecShort.setVisibleWithLabel(visible && selectedWs == Opzx7PrValue::pcmIndex);
    loopPointEnable.setVisible(visible && selectedWs == Opzx7PrValue::pcmIndex);
    loopPointStart.setVisibleWithLabel(visible && selectedWs == Opzx7PrValue::pcmIndex);
    loopPointEnd.setVisibleWithLabel(visible && selectedWs == Opzx7PrValue::pcmIndex);
    loadWtBtn.setVisible(visible && selectedWs == Opzx7PrValue::wtIndex);
    wtFileNameLabel.setVisible(visible && selectedWs == Opzx7PrValue::wtIndex);
    clearWtBtn.setVisible(visible && selectedWs == Opzx7PrValue::wtIndex);
    loadWt2Btn.setVisible(visible && selectedWs == Opzx7PrValue::wt2Index);
    wt2FileNameLabel.setVisible(visible && selectedWs == Opzx7PrValue::wt2Index);
    clearWt2Btn.setVisible(visible && selectedWs == Opzx7PrValue::wt2Index);

    if (visible) {
        layoutRow({ .rowRect = rect, .label = &ws.label, .component = &ws });

        wsPreview.setBounds(rect.removeFromTop(GuiWavePreview::defaultHeight));
        rect.removeFromTop(2);

        if (isSampleWs) {
            layoutRow({ .rowRect = rect, .label = &speed.label, .component = &speed });
        }

        if (selectedWs == Opzx7PrValue::pcmIndex)
        {
            wsSeparator.layoutComponent(rect);
            layoutRowOpzx7File({ .rect = rect, .loadPcmBtn = &loadPcmBtn, .pcmFileNameLabel = &pcmFileNameLabel, .clearPcmBtn = &clearPcmBtn });
            loopCount.layoutComponentRow(rect);
            if (loopCount.isVisibleNudge()) loopCountButtons.layoutComponentRow(rect);
            layoutRow({ .rowRect = rect, .label = &pcmOffset.label, .component = &pcmOffset });
            layoutRow({ .rowRect = rect, .label = &pcmRatio.label, .component = &pcmRatio });
            pcmFixedSpeedSeparator.layoutComponent(rect);
            layoutRow({ .rowRect = rect, .component = &pcmFixedSpeed });
            pcmToneSeparator.layoutComponent(rect);
            layoutRow({ .rowRect = rect, .component = &pcmTone });
            layoutRow({ .rowRect = rect, .label = &pcmToneFit.label, .component = &pcmToneFit });
            pcmOneSecSeparator.layoutComponent(rect);
            layoutRow({ .rowRect = rect, .component = &pcmOneSec });
            layoutRow({ .rowRect = rect, .label = &pcmOneSecLong.label, .component = &pcmOneSecLong });
            layoutRow({ .rowRect = rect, .label = &pcmOneSecShort.label, .component = &pcmOneSecShort });
            pcmLoopPointSeparator.layoutComponent(rect);
            layoutRow({ .rowRect = rect, .component = &loopPointEnable });
            layoutRow({ .rowRect = rect, .label = &loopPointStart.label, .component = &loopPointStart, });
            layoutRow({ .rowRect = rect, .label = &loopPointEnd.label, .component = &loopPointEnd, });
        } 

        if (selectedWs == Opzx7PrValue::wtIndex)
        {
            wsSeparator.layoutComponent(rect);
            layoutRowOpzx7File({ .rect = rect, .loadPcmBtn = &loadWtBtn, .pcmFileNameLabel = &wtFileNameLabel, .clearPcmBtn = &clearWtBtn });
        }

        if (selectedWs == Opzx7PrValue::wt2Index)
        {
            wsSeparator.layoutComponent(rect);
            layoutRowOpzx7File({ .rect = rect, .loadPcmBtn = &loadWt2Btn, .pcmFileNameLabel = &wt2FileNameLabel, .clearPcmBtn = &clearWt2Btn });
        }

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

// すべてのオペレータの枠を描き直す。
//
// つまみから描き直すのは TARGET で選んでいるオペレータだけなので、
// ファイルを読み込んだあとは、ほかの枠が前の値のまま残っていた。
void GuiOpzx7::updateOpGraphs()
{
    for (int i = 0; i < Opzx7PrValue::ops; ++i) updateOpGraph(i);
}

// 枠に出すエンベロープを描き直す。
//
// 枠はオペレータの数だけ同時に出るので、値をつまみから読むわけには
// いかない。接頭辞を頼りにパラメータから直に採る。
void GuiOpzx7::updateOpGraph(int opIndex)
{
    auto& apvts = pluginOf(ctx).apvts;
    auto& graph = cells[(size_t)opIndex].graph();

    const juce::String code = Opzx7PrKey::prefix + CPK::op + juce::String(opIndex);

    // カーブモードが有効かどうかを判定
    // カーブを使うかどうかは処理側が持っている。画面から引くと、
    // どのタブを開いても Curve タブまで一緒に組み上がってしまう。
    bool isCurveMode = pluginOf(ctx).prCurve.getEnable();

    int posIdx = opIndex + 1; // Position::Op1 = 1, Op2 = 2 ... (Common=0) に合わせる

    // -------------------------------------------------------------
    // Helper: 幅の計算 (Amp 用)
    // -------------------------------------------------------------
    auto rateToWidth = [](float rateValue, float maxRate, float maxWidth = 150.0f) {
        if (maxRate <= 0.0001f) return maxWidth;

        if (rateValue <= 0.0f) return maxWidth;

        float norm = 1.0f - (rateValue / maxRate);

        return maxWidth * norm;
        };

    // -------------------------------------------------------------
    // Helper: カーブ関数を生成する
    // -------------------------------------------------------------
    auto getCurveFunc = [this, isCurveMode](int posIdx, int targetIdx, int prmIdx) {
        return [this, isCurveMode, posIdx, targetIdx, prmIdx](float progress) -> float {
            if (!isCurveMode || p_curveCore == nullptr) return progress;
            return p_curveCore->process(posIdx, targetIdx, prmIdx, progress);
            };
        };

    // =============================================================
    // Pitch Env
    // =============================================================
    if (currentGraphMode == GuiEnvGraphMode::Pitch) {
        // KEEP のときはカーブを効かせない。音の側も補間そのものを止めてある。
        const bool keepOn = GuiGraphValues::pitchEnvKeep(apvts, code);

        // オペレータの区分は「入れる」札なので、切ってあるときが素通し。
        graph.updateBypass(!GuiGraphValues::flag(apvts, code + CPK::PitchAdsr::enable));
        graph.setKeepLevels(keepOn);
        graph.updatePitchEnv(GuiGraphValues::pitchEnv(apvts, code),
            keepOn ? nullptr : p_curveCore, keepOn ? false : isCurveMode, posIdx);
        graph.setLiveSource(GuiGraphValues::liveOf(ctx.audioProcessor.stepTables, code + LiveKey::pitchEnv), ctx.audioProcessor.envLiveRate());
    }
    // =============================================================
    // SSG SW Env 11
    // =============================================================
    else if (currentGraphMode == GuiEnvGraphMode::SsgSw256) {
        const auto v = GuiGraphValues::ssgSwEnv256(apvts, ctx.audioProcessor.stepTables, code);
        const bool keepOn = GuiGraphValues::ssgSwEnv256Keep(apvts, code);

        graph.updateBypass(!GuiGraphValues::flag(apvts, code + CPK::SsgSwEnv256::enable));
        graph.setKeepLevels(keepOn);
        graph.updateSsgSwEnv256(v,
            keepOn ? nullptr : p_curveCore, keepOn ? false : isCurveMode, posIdx);
        graph.setLiveSource(GuiGraphValues::liveOfTable(ctx.audioProcessor.stepTables, ctx.audioProcessor.patterns.tableKeyFor(code + CPK::ssgSwEnv256)), ctx.audioProcessor.envLiveRate());
    }
    // =============================================================
    // SSG SW PEnv 11
    // =============================================================
    else if (currentGraphMode == GuiEnvGraphMode::SsgSwP256) {
        const auto v = GuiGraphValues::ssgSwPEnv256(apvts, ctx.audioProcessor.stepTables, code);
        const bool keepOn = GuiGraphValues::ssgSwPEnv256Keep(apvts, code);

        graph.updateBypass(!GuiGraphValues::flag(apvts, code + CPK::SsgSwPEnv256::enable));
        graph.setKeepLevels(keepOn);
        graph.updateSsgSwPEnv256(v,
            keepOn ? nullptr : p_curveCore, keepOn ? false : isCurveMode, posIdx);
        graph.setLiveSource(GuiGraphValues::liveOfTable(ctx.audioProcessor.stepTables, ctx.audioProcessor.patterns.tableKeyFor(code + CPK::ssgSwPEnv256)), ctx.audioProcessor.envLiveRate());
    }
    // =============================================================
    // PARAM ENV[256] (4.3.0)。値は TARGET の組から。鳴っている位置も出す
    // =============================================================
    else if (currentGraphMode == GuiEnvGraphMode::ParamEnv256) {
        GuiComponentStepEnv::drawParamGraph(graph, ctx, opParamEnv.getSpec(), code);
    }
    // =============================================================
    // Amp Env
    // =============================================================
    else {
        bool isBypass = GuiGraphValues::flag(apvts, code + CPK::Fm::bypass);

        graph.updateBypass(isBypass);

        if (isBypass) {
            graph.repaint();

            return;
        }

        // OPZX7 は「生の値」と「レジスタの値」の二本立て。RG_EN で
        // どちらを使うかが変わるので、読む先の名前も変わる。
        bool isRg = GuiGraphValues::flag(apvts, code + CPK::Fm::rgEn);
        bool isSus = GuiGraphValues::flag(apvts, code + CPK::Fm::sus);
        bool isXof = GuiGraphValues::flag(apvts, code + CPK::Fm::xof);
        bool isKor = GuiGraphValues::flag(apvts, code + CPK::Fm::kor);

        auto key = [&code, isRg](const juce::String& rgKey, const juce::String& realKey) {
            return code + (isRg ? rgKey : realKey);
            };

        const juce::String arId = key(CPK::Fm::rgAr, CPK::Fm::ar);
        const juce::String d1rId = key(CPK::Fm::rgD1r, CPK::Fm::d1r);
        const juce::String d2rId = key(CPK::Fm::rgD2r, CPK::Fm::d2r);
        const juce::String d1lId = key(CPK::Fm::rgD1l, CPK::Fm::d1l);
        const juce::String rrId = key(CPK::Fm::rgRr, CPK::Fm::rr);
        const juce::String tlId = key(CPK::Fm::rgTl, CPK::Fm::tl);

        float arMax = GuiGraphValues::maxOf(apvts, arId);
        float d1rMax = GuiGraphValues::maxOf(apvts, d1rId);
        float d2rMax = GuiGraphValues::maxOf(apvts, d2rId);
        float d1lMax = GuiGraphValues::maxOf(apvts, d1lId);
        float rrMax = GuiGraphValues::maxOf(apvts, rrId);
        float tlMax = GuiGraphValues::maxOf(apvts, tlId);

        float arVal = GuiGraphValues::value(apvts, arId);
        float d1rVal = GuiGraphValues::value(apvts, d1rId);
        float d2rVal = GuiGraphValues::value(apvts, d2rId);
        float d1lVal = GuiGraphValues::value(apvts, d1lId);
        float rrVal = GuiGraphValues::value(apvts, rrId);
        float tlVal = GuiGraphValues::value(apvts, tlId);

        float sl = isRg ? (d1lMax - d1lVal) / d1lMax : d1lVal / d1lMax; // 15=0.0, 0=1.0
        float tlScale = isRg ? 1.0f - (tlVal / tlMax) : tlVal / tlMax; // TL=127で無音

        // アタックが登り着くレベル (AL。4.5.0)。使わなければ 1.0
        const bool alInUse = GuiGraphValues::flag(apvts, code + CPK::Fm::alEnable);
        const float peak = alInUse ? juce::jlimit(0.0f, 1.0f, GuiGraphValues::value(apvts, code + CPK::Fm::al)) : 1.0f;

        std::vector<GuiEnvelopeGraph::PhaseDef> phases;
        GuiColor::Ref color = GuiColor::FmEnvGraph::Fill;
        int targetIdx = (int)CurveParams::Target::AmpEnv; // または RegValue

        float currentTotalWidth = 0.0f;

        // 1. Attack
        float attackWidth = rateToWidth(arVal, arMax);

        // AR・D1R がいちばん速いと幅が 0 になり、AL の角が見えなくなる
        if (alInUse) attackWidth = std::max(attackWidth, GuiEnvelopeGraph::attackLevelMinWidthPx);
        phases.push_back({
            .widthPx = attackWidth, .startLevel = 0.0f, .endLevel = peak * tlScale, .color = color,
            .curveFunc = getCurveFunc(posIdx, targetIdx, (int)CurveParams::TargetAmpEnv::Ar),
            .phaseLineColor = GuiColor::FmEnvGraph::AttackLine, .liveStep = LivePosition::attack
            });
        currentTotalWidth += attackWidth;

        // 2. Decay 1
        float decayWidth = rateToWidth(d1rVal, d1rMax);

        if (alInUse) decayWidth = std::max(decayWidth, GuiEnvelopeGraph::attackLevelMinWidthPx);
        phases.push_back({
            .widthPx = decayWidth, .startLevel = peak * tlScale, .endLevel = sl * tlScale, .color = color,
            .curveFunc = getCurveFunc(posIdx, targetIdx, (int)CurveParams::TargetAmpEnv::Dr),
            .phaseLineColor = GuiColor::FmEnvGraph::DecayLine, .liveStep = LivePosition::decay
            });
        currentTotalWidth += decayWidth;

        // 3. Sustain (D2R) の実線部分 (キーオン中)
        float releaseStartLevel = sl;
        float keyOnWidth = 60.0f;
        float sustainTotalWidth = 0.0f;

        if (d2rVal > 0.0f && d2rVal < d2rMax) {
            sustainTotalWidth = rateToWidth(d2rVal, d2rMax, 300.0f);

            // カーブを加味したレベル計算
            auto curveFunce = getCurveFunc(posIdx, targetIdx, (int)CurveParams::TargetAmpEnv::Sr);
            float rrCurvedRatio = curveFunce(0.5f);
            releaseStartLevel = sl - (sl * rrCurvedRatio);

            phases.push_back({
                .widthPx = sustainTotalWidth, .startLevel = sl * tlScale, .endLevel = 0.0f, .color = color,
                .curveFunc = getCurveFunc(posIdx, targetIdx, (int)CurveParams::TargetAmpEnv::Sr),
                .phaseLineColor = GuiColor::FmEnvGraph::SustainLine, .liveStep = LivePosition::sustain
                });

            currentTotalWidth += sustainTotalWidth * 0.5f;
        }
        else {
            phases.push_back({
                .widthPx = keyOnWidth,
                .startLevel = sl * tlScale,
                .endLevel = sl * tlScale,
                .color = color,
                .phaseLineColor = GuiColor::FmEnvGraph::SustainLine, .liveStep = LivePosition::sustain
                });

            currentTotalWidth += keyOnWidth;
        }

        float noteOffPositionX = currentTotalWidth;

        // 4. Release (通常時のみカーブを適用)
        if (isXof) {
            phases.push_back({
                .widthPx = 100.0f,
                .startLevel = releaseStartLevel * tlScale,
                .endLevel = releaseStartLevel * tlScale,
                .isDashed = true,
                .color = GuiColor::FmEnvGraph::Release,
                .moveToStart = true,
                .startXOffsetPx = noteOffPositionX, .liveStep = LivePosition::release
                });
        }
        else if (isSus) {
            phases.push_back({
                .widthPx = rateToWidth(5.0f, rrMax, 200.0f),
                .startLevel = releaseStartLevel * tlScale,
                .endLevel = 0.0f,
                .isDashed = true,
                .color = GuiColor::FmEnvGraph::Release,
                .moveToStart = true,
                .startXOffsetPx = noteOffPositionX, .liveStep = LivePosition::release
                });
        }
        else if (isKor) {
            phases.push_back({
                .widthPx = rateToWidth(rrVal, rrMax),
                .startLevel = releaseStartLevel * tlScale,
                .endLevel = releaseStartLevel * tlScale,
                .color = GuiColor::FmEnvGraph::Release,
                .moveToStart = true,
                .startXOffsetPx = noteOffPositionX, .liveStep = LivePosition::release
                });
        }
        else {
            phases.push_back({
                .widthPx = rateToWidth(rrVal, rrMax),
                .startLevel = releaseStartLevel * tlScale,
                .endLevel = 0.0f,
                .color = d2rVal > 0.0f ? GuiColor::Ref(GuiColor::FmEnvGraph::Release) : color,
                .curveFunc = getCurveFunc(posIdx, targetIdx, (int)CurveParams::TargetAmpEnv::Rr),
                .moveToStart = true,
                .startXOffsetPx = noteOffPositionX,
                .isMax = (rrVal == rrMax), .liveStep = LivePosition::release
                });
        }

        graph.setEnvelope(GuiEnvelopeGraph::EnvType::Amp, "Amp Env", phases);

        // 鳴っている位置 (グラフの縦線)
        graph.setLiveSource(GuiGraphValues::liveOf(ctx.audioProcessor.stepTables, code + LiveKey::eg), ctx.audioProcessor.envLiveRate());
    }

    graph.repaint();
}

void GuiOpzx7::layoutOpOptionalCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &catOptional });

    bool visible = catOptional.isDetailVisible();

    opDelay.setVisibles(visible);
    opDelayNudge.setVisibles(visible && opDelay.isVisibleNudge());
    opDelaySeparator.setVisible(visible);
    bypass.setVisible(visible);

    if (visible)
    {
        opDelay.layoutComponentRow(rect);

        if (opDelay.isVisibleNudge()) opDelayNudge.layoutComponentRow(rect);

        opDelaySeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .component = &bypass });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpzx7::layoutOpPannerCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &catPanner });

    const bool visible = catPanner.isDetailVisible();

    stereoPan.setVisibleWithLabel(visible);
    stereoDepth.setVisibleWithLabel(visible);
    stereoUseWidth.setVisible(visible);
    stereoWidth.setVisibleWithLabel(visible);

    if (visible)
    {
        layoutRow({ .rowRect = rect, .label = &stereoPan.label, .component = &stereoPan });
        layoutRow({ .rowRect = rect, .label = &stereoDepth.label, .component = &stereoDepth });
        layoutRow({ .rowRect = rect, .component = &stereoUseWidth });
        layoutRow({ .rowRect = rect, .label = &stereoWidth.label, .component = &stereoWidth });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpzx7::setLevel(float level) {
    levelComponent.setLevel(level);
}

void GuiOpzx7::copyParams(CopyOpzx7& copyObj) {
    copyObj.quality.depth = qualityComponent.getBit();
    copyObj.quality.rate = qualityComponent.getRate();
    copyObj.fmBase.level = levelComponent.getLevel();
    copyObj.fmBase.algorithm = algSelector.getSelectedId();
    copyObj.fmBase.feedback1 = getFeedbackValue(0);
    copyObj.fmBase.feedback2 = getFeedbackValue(1);
    copyObj.fmBase.feedback3 = getFeedbackValue(2);
    copyObj.fmBase.feedback4 = getFeedbackValue(3);
    copyObj.fmBase.feedback5 = getFeedbackValue(4);
    copyObj.fmBase.feedback6 = getFeedbackValue(5);
    copyObj.fmBase.feedback7 = getFeedbackValue(6);
    copyObj.fmBase.feedback8 = getFeedbackValue(7);
    copyObj.panpot.enable = panpotEnableToggle.getToggleState();
    copyObj.panpot.panpot = panpotSlider.getValue();
    copyObj.opStereo = opStereoToggle.getToggleState();

    glLfo.copyParams(copyObj.lfo);
    unisonComponent.copyParams(copyObj.unison);
}

void GuiOpzx7::copyOpParams(int p, CopyOpzx7Op& copyObj) {
    copyObj.detune.mul = mulDetune.getMul();
    copyObj.detune.mulRatio = mulDetune.getMulRatio();
    copyObj.detune.dt = mulDetune.getDt1();
    copyObj.detune.dt2 = mulDetune.getDt2();
    copyObj.detune.dt3 = mulDetune.getDt3();
    copyObj.aAdsr.rgEnable = rgEn.getToggleState();
    copyObj.aAdsr.rgAr = rgAr.getValue();
    copyObj.aAdsr.rgD1r = rgD1r.getValue();
    copyObj.aAdsr.rgD1l = rgD1l.getValue();
    copyObj.aAdsr.rgG2r = rgD2r.getValue();
    copyObj.aAdsr.rgRr = rgRr.getValue();
    copyObj.aAdsr.rgTl = rgTl.getValue();
    copyObj.aAdsr.ar = ar.getValue();
    copyObj.aAdsr.d1r = d1r.getValue();
    copyObj.aAdsr.d1l = d1l.getValue();
    copyObj.aAdsr.d2r = d2r.getValue();
    copyObj.aAdsr.rr = rr.getValue();
    copyObj.aAdsr.tl = tl.getValue();
    copyObj.aAdsr.bypass = bypass.getToggleState();
    copyObj.aAdsr.kor = kor.getToggleState();
    copyObj.aAdsr.sus = sus.getToggleState();
    copyObj.aAdsr.xof = xof.getToggleState();
    copyObj.aAdsr.alEnable = alEnable.getToggleState();
    copyObj.aAdsr.al = (float)attackLevel.getValue();
    copyObj.aAdsr.mode = (Opzx7AdddrKeyScaleMode)ksMode.getSelectedId();
    copyObj.aAdsr.ksrMA7 = ksrMA7.getToggleState();
    copyObj.aAdsr.kslMA7 = kslMA7.getSelectedId();
    copyObj.aAdsr.ksrOPZ = ksrOPZ.getValue();
    copyObj.aAdsr.kslOPZ = kslOPZ.getValue();
    copyObj.aAdsr.ksBp = ksBp.getValue();
    copyObj.aAdsr.ksLc = ksLc.getSelectedId();
    copyObj.aAdsr.ksRc = ksRc.getSelectedId();
    copyObj.aAdsr.ksLd = ksLd.getValue();
    copyObj.aAdsr.ksRd = ksRd.getValue();
    copyObj.aAdsr.ksRs = ksRs.getValue();
    copyObj.waveSelect = ws.getSelectedId();
    copyObj.pcm.pcmOffset = pcmOffset.getValue();
    copyObj.pcm.speed = speed.getValue();
    copyObj.pcm.pcmRatio = pcmRatio.getValue();
    copyObj.pcm.fixedSpeed = pcmFixedSpeed.getToggleState();
    copyObj.pcm.tone = pcmTone.getToggleState();
    copyObj.pcm.toneFit = pcmToneFit.getSelectedId();
    copyObj.pcm.oneSec = pcmOneSec.getToggleState();
    copyObj.pcm.oneSecLong = pcmOneSecLong.getSelectedId();
    copyObj.pcm.oneSecShort = pcmOneSecShort.getSelectedId();
    copyObj.ssgEg.ssgEg = se.getSelectedId();
    copyObj.ssgEg.fmSsgEgFreq = seFreq.getValue();
    copyObj.mask.mask = mask.getToggleState();
    copyObj.stereo.pan = (float)stereoPan.getValue();
    copyObj.stereo.depth = (float)stereoDepth.getValue();
    copyObj.stereo.useWidth = stereoUseWidth.getToggleState();
    copyObj.stereo.width = (float)stereoWidth.getValue();

    fix.copyParams(copyObj.fix);
    lfo.copyParams(copyObj.lfo);
    pitchEnv.copyParams(copyObj.pAdsr);
}

void GuiOpzx7::pasteParams(CopyOpzx7& copyObj) {
    qualityComponent.setBit(copyObj.quality.depth);
    qualityComponent.setRate(copyObj.quality.rate);
    levelComponent.setLevel(copyObj.fmBase.level);
    algSelector.setSelectedId(copyObj.fmBase.algorithm, juce::sendNotification);
    setFeedbackValue(0, copyObj.fmBase.feedback1);
    setFeedbackValue(1, copyObj.fmBase.feedback2);
    setFeedbackValue(2, copyObj.fmBase.feedback3);
    setFeedbackValue(3, copyObj.fmBase.feedback4);
    setFeedbackValue(4, copyObj.fmBase.feedback5);
    setFeedbackValue(5, copyObj.fmBase.feedback6);
    setFeedbackValue(6, copyObj.fmBase.feedback7);
    setFeedbackValue(7, copyObj.fmBase.feedback8);

    refreshFeedbackValues();
    panpotEnableToggle.setToggleState(copyObj.panpot.enable, juce::sendNotification);
    panpotSlider.setValue(copyObj.panpot.panpot, juce::sendNotification);
    opStereoToggle.setToggleState(copyObj.opStereo, juce::sendNotification);
    glLfo.pasteParams(copyObj.lfo);
    unisonComponent.pasteParams(copyObj.unison);
}

void GuiOpzx7::pasteOpParams(int p, CopyOpzx7Op& copyObj) {
    mulDetune.setMul(copyObj.detune.mul);
    mulDetune.setMulRatio(copyObj.detune.mulRatio);
    mulDetune.setDt1(copyObj.detune.dt);
    mulDetune.setDt2(copyObj.detune.dt2);
    mulDetune.setDt3(copyObj.detune.dt3);
    rgEn.setToggleState(copyObj.aAdsr.rgEnable, juce::sendNotification);
    rgAr.setValue(copyObj.aAdsr.rgAr, juce::sendNotification);
    rgD1r.setValue(copyObj.aAdsr.rgD1r, juce::sendNotification);
    rgD1l.setValue(copyObj.aAdsr.rgD1l, juce::sendNotification);
    rgD2r.setValue(copyObj.aAdsr.rgG2r, juce::sendNotification);
    rgRr.setValue(copyObj.aAdsr.rgRr, juce::sendNotification);
    rgTl.setValue(copyObj.aAdsr.rgTl, juce::sendNotification);
    ar.setValue(copyObj.aAdsr.ar, juce::sendNotification);
    d1r.setValue(copyObj.aAdsr.d1r, juce::sendNotification);
    d1l.setValue(copyObj.aAdsr.d1l, juce::sendNotification);
    d2r.setValue(copyObj.aAdsr.d2r, juce::sendNotification);
    rr.setValue(copyObj.aAdsr.rr, juce::sendNotification);
    tl.setValue(copyObj.aAdsr.tl, juce::sendNotification);
    bypass.setToggleState(copyObj.aAdsr.bypass, juce::sendNotification);
    kor.setToggleState(copyObj.aAdsr.kor, juce::sendNotification);
    sus.setToggleState(copyObj.aAdsr.sus, juce::sendNotification);
    xof.setToggleState(copyObj.aAdsr.xof, juce::sendNotification);
    alEnable.setToggleState(copyObj.aAdsr.alEnable, juce::sendNotification);
    attackLevel.setValue(copyObj.aAdsr.al, juce::sendNotification);
    ksMode.setSelectedId((int)copyObj.aAdsr.mode, juce::sendNotification);
    ksrMA7.setToggleState(copyObj.aAdsr.ksrMA7, juce::sendNotification);
    kslMA7.setSelectedId(copyObj.aAdsr.kslMA7, juce::sendNotification);
    ksrOPZ.setValue(copyObj.aAdsr.ksrOPZ, juce::sendNotification);
    kslOPZ.setValue(copyObj.aAdsr.kslOPZ, juce::sendNotification);
    ksBp.setValue(copyObj.aAdsr.ksBp, juce::sendNotification);
    ksLc.setSelectedId(copyObj.aAdsr.ksLc, juce::sendNotification);
    ksRc.setSelectedId(copyObj.aAdsr.ksRc, juce::sendNotification);
    ksLd.setValue(copyObj.aAdsr.ksLd, juce::sendNotification);
    ksRd.setValue(copyObj.aAdsr.ksRd, juce::sendNotification);
    ksRs.setValue(copyObj.aAdsr.ksRs, juce::sendNotification);
    ws.setSelectedId(copyObj.waveSelect, juce::sendNotification);
    pcmOffset.setValue(copyObj.pcm.pcmOffset, juce::sendNotification);
    speed.setValue(copyObj.pcm.speed, juce::sendNotification);
    pcmRatio.setValue(copyObj.pcm.pcmRatio, juce::sendNotification);
    pcmFixedSpeed.setToggleState(copyObj.pcm.fixedSpeed, juce::sendNotification);
    pcmTone.setToggleState(copyObj.pcm.tone, juce::sendNotification);
    pcmToneFit.setSelectedId(copyObj.pcm.toneFit, juce::sendNotification);
    pcmOneSec.setToggleState(copyObj.pcm.oneSec, juce::sendNotification);
    pcmOneSecLong.setSelectedId(copyObj.pcm.oneSecLong, juce::sendNotification);
    pcmOneSecShort.setSelectedId(copyObj.pcm.oneSecShort, juce::sendNotification);
    se.setSelectedId(copyObj.ssgEg.ssgEg, juce::sendNotification);
    seFreq.setValue(copyObj.ssgEg.fmSsgEgFreq, juce::sendNotification);
    mask.setToggleState(copyObj.mask.mask, juce::sendNotification);
    stereoPan.setValue(copyObj.stereo.pan, juce::sendNotification);
    stereoDepth.setValue(copyObj.stereo.depth, juce::sendNotification);
    stereoUseWidth.setToggleState(copyObj.stereo.useWidth, juce::sendNotification);
    stereoWidth.setValue(copyObj.stereo.width, juce::sendNotification);

    fix.pasteParams(copyObj.fix);
    lfo.pasteParams(copyObj.lfo);
    pitchEnv.pasteParams(copyObj.pAdsr);
}

void GuiOpzx7::importOpLfoParam(int opIndex) {
    lfo.importParams();
}

void GuiOpzx7::exportOpLfoParam(int opIndex) {
    lfo.exportParams();
}

void GuiOpzx7::importDetuneParam(int opIndex) {
    mulDetune.importParams();
}

void GuiOpzx7::exportDetuneParam(int opIndex) {
    mulDetune.exportParams();
}

void GuiOpzx7::importPitchEnvParam(int opIndex) {
    pitchEnv.importParams();
}

void GuiOpzx7::exportPitchEnvParam(int opIndex) {
    pitchEnv.exportParams();
}

void GuiOpzx7::importQualityParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality },
        [this](const juce::File& file) { applyQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpzx7::applyQualityParamFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;

    CategoryLabel::LoadScope label(qualityComponent.category(), file, qualityFormat.name);


    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultQualityParamDir = file.getParentDirectory().getFullPathName();

    // 3.0.0 より前のファイルは、当時の処理で読み込んでから
    // 新しい形式へ書き出す。並び順を写し直すと取り違えるので、
    // 読み込みは当時のものをそのまま使う。
    if (Io::isLegacyFile(file)) {
        juce::StringArray lines;

        file.readLines(lines);

        int index = 0;

        {
            // 読み終えてからまとめて描き直す
            GuiRefresh::Batch batch;

            setImportingQualityParams(lines, index);
        }

        Io::ParamWriter writer(qualityFormat);

        writeQualityParams(writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, qualityFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    qualityComponent.setBit(reader->getInt("bit", qualityComponent.getBit()));
    qualityComponent.setRate(reader->getInt("rate", qualityComponent.getRate()));
}

void GuiOpzx7::exportQualityParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality }, Io::Extension::QualityParam,
        [this](const juce::File& file) { writeQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpzx7::writeQualityParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultQualityParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(qualityFormat);
    writeQualityParams(writer);

    CategoryLabel::write(qualityComponent.category(), writer, file);
    writer.writeTo(file);
}

void GuiOpzx7::importOpPcmPlayParam(int opIndex)
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultPcmPlayParamDir,
        { EditorGuiText::ParamBrowser::kindPcmPlay },
        [this, opIndex](const juce::File& file) { applyOpPcmPlayParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpzx7::applyOpPcmPlayParamFile(int opIndex, const juce::File& file)
{
    if (!file.existsAsFile()) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);


    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultPcmPlayParamDir = file.getParentDirectory().getFullPathName();

    // 3.0.0 より前のファイルは、当時の処理で読み込んでから
    // 新しい形式へ書き出す。並び順を写し直すと取り違えるので、
    // 読み込みは当時のものをそのまま使う。
    if (Io::isLegacyFile(file)) {
        juce::StringArray lines;

        file.readLines(lines);

        int index = 0;

        {
            // 読み終えてからまとめて描き直す
            GuiRefresh::Batch batch;

            setImportingOpPcmPlayParams(opIndex, lines, index);
        }

        Io::ParamWriter writer(pcmPlayFormat);

        writeOpPcmPlayParams(opIndex, writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, pcmPlayFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    pcmOffset.setValue(reader->getFloat("pcmOffset", (float)pcmOffset.getValue()), juce::sendNotification);
    speed.setValue(reader->getFloat("speed", (float)speed.getValue()), juce::sendNotification);
    pcmRatio.setValue(reader->getFloat("pcmRatio", (float)pcmRatio.getValue()), juce::sendNotification);
    pcmFixedSpeed.setToggleState(reader->getBool("pcmFixedSpeed", pcmFixedSpeed.getToggleState()), juce::sendNotification);
    pcmTone.setToggleState(reader->getBool("pcmTone", pcmTone.getToggleState()), juce::sendNotification);
    pcmToneFit.setSelectedId(reader->getInt("pcmToneFit", pcmToneFit.getSelectedId() - 1) + 1, juce::sendNotification);
    pcmOneSec.setToggleState(reader->getBool("pcmOneSec", pcmOneSec.getToggleState()), juce::sendNotification);
    pcmOneSecLong.setSelectedId(reader->getInt("pcmOneSecLong", pcmOneSecLong.getSelectedId() - 1) + 1, juce::sendNotification);
    pcmOneSecShort.setSelectedId(reader->getInt("pcmOneSecShort", pcmOneSecShort.getSelectedId() - 1) + 1, juce::sendNotification);
    loopPointEnable.setToggleState(reader->getBool("loopPointEnable", loopPointEnable.getToggleState()), juce::sendNotification);
    loopPointStart.setValue(reader->getFloat("loopPointStart", (float)loopPointStart.getValue()), juce::sendNotification);
    loopPointEnd.setValue(reader->getFloat("loopPointEnd", (float)loopPointEnd.getValue()), juce::sendNotification);
    loopCount.setValue(reader->getFloat("loopCount", (float)loopCount.getValue()), juce::sendNotification);
}

void GuiOpzx7::exportOpPcmPlayParam(int opIndex)
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultPcmPlayParamDir,
        { EditorGuiText::ParamBrowser::kindPcmPlay }, Io::Extension::PcmPlayParam,
        [this, opIndex](const juce::File& file) { writeOpPcmPlayParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpzx7::writeOpPcmPlayParamFile(int opIndex, const juce::File& file)
{
    if (file == juce::File{}) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultPcmPlayParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(pcmPlayFormat);
    writeOpPcmPlayParams(opIndex, writer);

    writer.writeTo(file);
}

void GuiOpzx7::importSsgSwEnv256Param(int opIndex) {
    ssgSwEnv256.importParams();
}

void GuiOpzx7::exportSsgSwEnv256Param(int opIndex) {
    ssgSwEnv256.exportParams();
}

void GuiOpzx7::importSsgSwPEnv256Param(int opIndex) {
    ssgSwPEnv256.importParams();
}

void GuiOpzx7::exportSsgSwPEnv256Param(int opIndex) {
    ssgSwPEnv256.exportParams();
}

void GuiOpzx7::importOpSsgHwPEnvParam(int opIndex) {
    ssgHwPEnvOp.importParams();
}

void GuiOpzx7::exportOpSsgHwPEnvParam(int opIndex) {
    ssgHwPEnvOp.exportParams();
}

void GuiOpzx7::importOpWtAmpModParam(int opIndex) {
    wtAmpModOp.importParams();
}

void GuiOpzx7::exportOpWtAmpModParam(int opIndex) {
    wtAmpModOp.exportParams();
}

void GuiOpzx7::importOpSsgHwEnvParam(int opIndex) {
    ssgHwEnvOp.importParams();
}

void GuiOpzx7::exportOpSsgHwEnvParam(int opIndex) {
    ssgHwEnvOp.exportParams();
}

void GuiOpzx7::importOpWtModParam(int opIndex) {
    wtModOp.importParams();
}

void GuiOpzx7::exportOpWtModParam(int opIndex) {
    wtModOp.exportParams();
}

void GuiOpzx7::importChParam() {
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser({ "OPZX7" },
        [this](const juce::File& file) { applyChParamFile(file); });
}

// パラメータファイルのブラウザからも同じ読み込みを使うので、
// ダイアログを出すところと、読んで反映するところを分けてある。
void GuiOpzx7::applyChParamFile(const juce::File& file) {
    if (!file.existsAsFile()) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    // 3.0.0 より前のファイルは、当時の処理で読み込んでから
    // 新しい形式へ書き出す。並び順を写し直すと取り違えるので、
    // 読み込みは当時のものをそのまま使う。
    if (Io::isLegacyFile(file)) {
        juce::StringArray lines;

        file.readLines(lines);

        int index = 0;

        {
            // 読み終えてからまとめて描き直す
            GuiRefresh::Batch batch;

            setImportingChParams(lines, index);
        }

        updateOpGraphs();

        Io::ParamWriter writer(opzx7Format);

        presetName.clearCategoryLabels();
        writeChParams(writer);

        // 今のラベルは読んだファイルのものではないので残さない (読むとファイル名になる)
        writer.remove(NameLabel::channelFileKey);

        Io::writeConverted(file, writer);

        presetName.loadChannelLabel(file);

        return;
    }

    auto reader = Io::ParamReader::open(file, opzx7Format);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    readChParams(*reader);

    updateOpGraphs();

    presetName.loadChannelLabel(file, &*reader);
}

void GuiOpzx7::exportChParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { "OPZX7" }, Io::Extension::opzx7sParam,
        [this](const juce::File& file) { writeChParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpzx7::writeChParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(opzx7Format);
    writeChParams(writer);

    if (writer.writeTo(file)) ctx.audioProcessor.editMark.markSaved(ctx.apvts);
}

void GuiOpzx7::importOpChParam(int opIndex)
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultChannelParamDir,
        { EditorGuiText::ParamBrowser::kindOpzx7Op },
        [this, opIndex](const juce::File& file) { applyOpChParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpzx7::applyOpChParamFile(int opIndex, const juce::File& file)
{
    if (!file.existsAsFile()) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);


    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    // 3.0.0 より前のファイルは、当時の処理で読み込んでから
    // 新しい形式へ書き出す。並び順を写し直すと取り違えるので、
    // 読み込みは当時のものをそのまま使う。
    if (Io::isLegacyFile(file)) {
        juce::StringArray lines;

        file.readLines(lines);

        int index = 0;

        {
            // 読み終えてからまとめて描き直す
            GuiRefresh::Batch batch;

            setImportingOpChFileParams(opIndex, lines, index);
        }

        updateOpGraph(opIndex);

        Io::ParamWriter writer(opzx7OpFormat);

        CategoryLabel::clearAll(ctx, opLabels().key(opIndex) + "_");
        writeOpChFileParams(opIndex, writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, opzx7OpFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    const auto oldLabel = NameLabel::get(ctx, opLabels(), opIndex);

    readOpParams(opIndex, *reader);

    NameLabel::afterLoad(ctx, *this, opLabels(), opIndex, oldLabel);

    updateOpGraph(opIndex);
}

void GuiOpzx7::exportOpChParam(int opIndex)
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { EditorGuiText::ParamBrowser::kindOpzx7Op }, Io::Extension::opzx7sOpParam,
        [this, opIndex](const juce::File& file) { writeOpChParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpzx7::writeOpChParamFile(int opIndex, const juce::File& file)
{
    if (file == juce::File{}) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(opzx7OpFormat);
    writeOpChFileParams(opIndex, writer);

    writer.writeTo(file);
}


// チャンネル 1 つぶん。
void GuiOpzx7::readChParams(const Io::ParamReader& reader) {
    // Level
    levelComponent.readParams(reader, "level");
    tapAmpSeq.readParams(reader, "tapAmp");
    tapPitchSeq.readParams(reader, "tapPitch");
    tapParamSeq.readParams(reader, "tapParam");
    paramEnv.readParams(reader, "paramEnv");

    // Algorithm & Feedback
    algModeSelector.setSelectedItemIndex(reader.getInt("algMode", algModeSelector.getSelectedItemIndex()), juce::sendNotification);
    algSelector.setSelectedId(reader.getInt("alg", algSelector.getSelectedId()), juce::sendNotification);

    algMatrixComp.readParams(reader, "algMatrixComp");
    for (int i = 0; i < Opzx7PrValue::ops; ++i) {
        const juce::String key = "feedback" + juce::String(i + 1);

        setFeedbackValue(i, reader.getFloat(key, getFeedbackValue(i)));
    }

    refreshFeedbackValues();

    int mode = algModeSelector.getSelectedItemIndex();
    if (mode == 0) {
        updateAlgorithmDisplay();
    }
    else {
        updateAlgorithmMatrixDisplay();
    }

    // Panpot
    panpotEnableToggle.setToggleState(reader.getBool("panpotEnable", panpotEnableToggle.getToggleState()), juce::sendNotification);
    panpotSlider.setValue(reader.getFloat("panpot", (float)panpotSlider.getValue()), juce::sendNotification);

    // オペレーター単位のステレオ化 (4.5.0)。前のファイルには無いので、今の値のまま
    opStereoToggle.setToggleState(reader.getBool("opStereo", opStereoToggle.getToggleState()), juce::sendNotification);

    // Components (Global)
    ssgHwEnv.readParams(reader, "ssgHwEnv");
    ssgHwPEnv.readParams(reader, "ssgHwPEnv");
    ssgSwEnv256g.readParams(reader, "ssgSwEnv256");
    algEnv.readParams(reader, "algEnv");
    glLfo.readParams(reader, "glLfo");
    qualityComponent.readParams(reader, "quality");
    unisonComponent.readParams(reader, "unison");

    for (int i = 0; i < Opzx7PrValue::ops; i++) {
        withOp(i, [this, &reader, i] { readOpParams(i, reader.arrayItem(Io::ParamKey::ops, i)); });
    }

    ampEnvComponent.readParams(reader, "ampEnv");

    ssgSwPEnv256g.readParams(reader, "ssgSwPEnv256");

    modComponent.readParams(reader, "wtMod");
    ampModComponent.readParams(reader, "wtAmpMod");
}

// オペレータ 1 つぶん。並びの中のひとつを渡してもらう。
//
// 名前で引くので、他の音源のファイルを読ませても、こちらに無い
// 項目は勝手に読み飛ばされる。行数を数えて飛ばす細工が要らない。
// オペレーターに付ける名前のまとまり (4.5.0)
NameLabel::Group GuiOpzx7::opLabels()
{
    return NameLabel::ops(Opzx7PrKey::prefix, Opzx7PrValue::ops);
}

void GuiOpzx7::readOpParams(int opIndex, const Io::ParamReader& r) {
    NameLabel::read(ctx, r, opLabels(), opIndex);
    CategoryLabel::readAll(ctx, r, opLabels().key(opIndex) + "_");

    // Detune / Multiplier
    mulDetune.readParams(r, "mulDetune");

    // RG Env
    rgEn.setToggleState(r.getBool("rgEn", rgEn.getToggleState()), juce::sendNotification);
    rgAr.setValue(r.getFloat("rgAr", (float)rgAr.getValue()), juce::sendNotification);
    rgD1r.setValue(r.getFloat("rgD1r", (float)rgD1r.getValue()), juce::sendNotification);
    rgD1l.setValue(r.getFloat("rgD1l", (float)rgD1l.getValue()), juce::sendNotification);
    rgD2r.setValue(r.getFloat("rgD2r", (float)rgD2r.getValue()), juce::sendNotification);
    rgRr.setValue(r.getFloat("rgRr", (float)rgRr.getValue()), juce::sendNotification);
    rgTl.setValue(r.getFloat("rgTl", (float)rgTl.getValue()), juce::sendNotification);

    // Normal Env
    ar.setValue(r.getFloat("ar", (float)ar.getValue()), juce::sendNotification);
    d1r.setValue(r.getFloat("d1r", (float)d1r.getValue()), juce::sendNotification);
    d1l.setValue(r.getFloat("d1l", (float)d1l.getValue()), juce::sendNotification);
    d2r.setValue(r.getFloat("d2r", (float)d2r.getValue()), juce::sendNotification);
    rr.setValue(r.getFloat("rr", (float)rr.getValue()), juce::sendNotification);
    tl.setValue(r.getFloat("tl", (float)tl.getValue()), juce::sendNotification);

    // Key Scale
    ksEn.setToggleState(r.getBool("ksEn", ksEn.getToggleState()), juce::sendNotification);
    ksMode.setSelectedId(r.getInt("ksMode", ksMode.getSelectedId()), juce::sendNotification);
    ksrMA7.setToggleState(r.getBool("ksrMA7", ksrMA7.getToggleState()), juce::sendNotification);
    kslMA7.setSelectedId(r.getInt("kslMA7", kslMA7.getSelectedId()), juce::sendNotification);
    ksrOPZ.setValue(r.getFloat("ksrOPZ", (float)ksrOPZ.getValue()), juce::sendNotification);
    kslOPZ.setValue(r.getFloat("kslOPZ", (float)kslOPZ.getValue()), juce::sendNotification);
    ksBp.setValue(r.getFloat("ksBp", (float)ksBp.getValue()), juce::sendNotification);
    ksLc.setSelectedId(r.getInt("ksLc", ksLc.getSelectedId()), juce::sendNotification);
    ksRc.setSelectedId(r.getInt("ksRc", ksRc.getSelectedId()), juce::sendNotification);
    ksLd.setValue(r.getFloat("ksLd", (float)ksLd.getValue()), juce::sendNotification);
    ksRd.setValue(r.getFloat("ksRd", (float)ksRd.getValue()), juce::sendNotification);
    ksRs.setValue(r.getFloat("ksRs", (float)ksRs.getValue()), juce::sendNotification);

    // Optional
    bypass.setToggleState(r.getBool("bypass", bypass.getToggleState()), juce::sendNotification);
    sus.setToggleState(r.getBool("sus", sus.getToggleState()), juce::sendNotification);
    xof.setToggleState(r.getBool("xof", xof.getToggleState()), juce::sendNotification);
    kor.setToggleState(r.getBool("kor", kor.getToggleState()), juce::sendNotification);
    // AL (4.5.0)。前のファイルには無いので、今の値のまま
    alEnable.setToggleState(r.getBool("attackLevelEnable", alEnable.getToggleState()), juce::sendNotification);
    attackLevel.setValue(r.getFloat("attackLevel", (float)attackLevel.getValue()), juce::sendNotification);
    mask.setToggleState(r.getBool("mask", mask.getToggleState()), juce::sendNotification);
    stereoPan.setValue(r.getFloat("stereoPan", (float)stereoPan.getValue()), juce::sendNotification);
    stereoDepth.setValue(r.getFloat("stereoDepth", (float)stereoDepth.getValue()), juce::sendNotification);
    stereoUseWidth.setToggleState(r.getBool("stereoUseWidth", stereoUseWidth.getToggleState()), juce::sendNotification);
    stereoWidth.setValue(r.getFloat("stereoWidth", (float)stereoWidth.getValue()), juce::sendNotification);

    // Wave Shape
    ws.setSelectedId(r.getInt("ws", ws.getSelectedId()), juce::sendNotification);

    pluginOf(ctx).unloadOpzx7PcmFile(opIndex);
    pluginOf(ctx).unloadOpzx7WtFile(opIndex);
    pluginOf(ctx).unloadOpzx7Wt2File(opIndex);

    // 波形の場所は種類ごとに別の名前で持つ。以前は選んでいる種類のものしか
    // 書いていなかったので、切り替えて保存し直すと他の場所が失われていた。
    //
    // 場所はプロセッサが持っているものを使う。ラベルはファイル名だけを
    // 出しているので、そこから File を作ることはできない。
    auto pcmPath = pluginOf(ctx).resolveStoredPath(r.getString("pcmFile", pluginOf(ctx).opzx7PcmFilePaths[opIndex]), pluginOf(ctx).defaultSampleDir);
    auto wtPath = pluginOf(ctx).resolveStoredPath(r.getString("wtFile", pluginOf(ctx).opzx7WtFilePaths[opIndex]), pluginOf(ctx).defaultSampleDir);
    auto wt2Path = pluginOf(ctx).resolveStoredPath(r.getString("wt2File", pluginOf(ctx).opzx7Wt2FilePaths[opIndex]), pluginOf(ctx).defaultSampleDir);

    auto showName = [](const juce::String& path) {
        return Io::isFilePath(path) ? juce::File(path).getFileName() : Io::empty;
        };

    // 名前は update...FileName を通す。ラベルだけを書き換えると、
    // WS のプレビューが前の波形を指したまま残るため。
    updatePcmFileName(opIndex, showName(pcmPath));
    updateWtFileName(opIndex, showName(wtPath));
    updateWt2FileName(opIndex, showName(wt2Path));

    // 実際に読み込むのは選んでいる種類のものだけ。他は場所を覚えておくに
    // とどめる。使わない波形まで読み込むと、そのぶん待たされるため。
    int wsIdx = ws.getSelectedItemIndex();

    if (wsIdx == Opzx7PrValue::pcmIndex && Io::isFilePath(pcmPath)) {
        pluginOf(ctx).loadOpzx7PcmFile(opIndex, juce::File(pcmPath));
    }
    else if (wsIdx == Opzx7PrValue::wtIndex && Io::isFilePath(wtPath)) {
        pluginOf(ctx).loadOpzx7WtFile(opIndex, juce::File(wtPath));
    }
    else if (wsIdx == Opzx7PrValue::wt2Index && Io::isFilePath(wt2Path)) {
        pluginOf(ctx).loadOpzx7Wt2File(opIndex, juce::File(wt2Path));
    }

    // PCM Play / Loop Point
    pcmOffset.setValue(r.getFloat("pcmOffset", (float)pcmOffset.getValue()), juce::sendNotification);
    speed.setValue(r.getFloat("speed", (float)speed.getValue()), juce::sendNotification);
    pcmRatio.setValue(r.getFloat("pcmRatio", (float)pcmRatio.getValue()), juce::sendNotification);
    pcmFixedSpeed.setToggleState(r.getBool("pcmFixedSpeed", pcmFixedSpeed.getToggleState()), juce::sendNotification);
    pcmTone.setToggleState(r.getBool("pcmTone", pcmTone.getToggleState()), juce::sendNotification);
    pcmToneFit.setSelectedId(r.getInt("pcmToneFit", pcmToneFit.getSelectedId() - 1) + 1, juce::sendNotification);
    pcmOneSec.setToggleState(r.getBool("pcmOneSec", pcmOneSec.getToggleState()), juce::sendNotification);
    pcmOneSecLong.setSelectedId(r.getInt("pcmOneSecLong", pcmOneSecLong.getSelectedId() - 1) + 1, juce::sendNotification);
    pcmOneSecShort.setSelectedId(r.getInt("pcmOneSecShort", pcmOneSecShort.getSelectedId() - 1) + 1, juce::sendNotification);
    loopPointEnable.setToggleState(r.getBool("loopPointEnable", loopPointEnable.getToggleState()), juce::sendNotification);
    loopPointStart.setValue(r.getFloat("loopPointStart", (float)loopPointStart.getValue()), juce::sendNotification);
    loopPointEnd.setValue(r.getFloat("loopPointEnd", (float)loopPointEnd.getValue()), juce::sendNotification);
    loopCount.setValue(r.getFloat("loopCount", (float)loopCount.getValue()), juce::sendNotification);

    // SSG Env
    se.setSelectedId(r.getInt("se", se.getSelectedId()), juce::sendNotification);
    seFreq.setValue(r.getFloat("seFreq", (float)seFreq.getValue()), juce::sendNotification);

    // Components
    fix.readParams(r, "fix");
    lfo.readParams(r, "lfo");
    pitchEnv.readParams(r, "pitchEnv");
    ssgSwEnv256.readParams(r, "ssgSwEnv256");
    ssgSwPEnv256.readParams(r, "ssgSwPEnv256");
    ssgHwPEnvOp.readParams(r, "ssgHwPEnv");
    wtAmpModOp.readParams(r, "wtAmpMod");
    opParamEnv.readParams(r, "paramEnv");
    opTapParam.readParams(r, "tapParam");
    ssgHwEnvOp.readParams(r, "ssgHwEnv");
    wtModOp.readParams(r, "wtMod");
    opSsgWave.readParams(r);
}

void GuiOpzx7::writeOpParams(int opIndex, Io::ParamWriter& w) {
    NameLabel::write(ctx, w, opLabels(), opIndex);
    CategoryLabel::writeAll(ctx, w, opLabels().key(opIndex) + "_");

    // Detune / Multiplier
    mulDetune.writeParams(w, "mulDetune");

    // RG Env
    w.set("rgEn", rgEn.getToggleState());
    w.set("rgAr", (float)rgAr.getValue());
    w.set("rgD1r", (float)rgD1r.getValue());
    w.set("rgD1l", (float)rgD1l.getValue());
    w.set("rgD2r", (float)rgD2r.getValue());
    w.set("rgRr", (float)rgRr.getValue());
    w.set("rgTl", (float)rgTl.getValue());

    // Normal Env
    w.set("ar", (float)ar.getValue());
    w.set("d1r", (float)d1r.getValue());
    w.set("d1l", (float)d1l.getValue());
    w.set("d2r", (float)d2r.getValue());
    w.set("rr", (float)rr.getValue());
    w.set("tl", (float)tl.getValue());

    // Key Scale
    w.set("ksEn", ksEn.getToggleState());
    w.set("ksMode", ksMode.getSelectedId());
    w.set("ksrMA7", ksrMA7.getToggleState());
    w.set("kslMA7", kslMA7.getSelectedId());
    w.set("ksrOPZ", (float)ksrOPZ.getValue());
    w.set("kslOPZ", (float)kslOPZ.getValue());
    w.set("ksBp", (float)ksBp.getValue());
    w.set("ksLc", ksLc.getSelectedId());
    w.set("ksRc", ksRc.getSelectedId());
    w.set("ksLd", (float)ksLd.getValue());
    w.set("ksRd", (float)ksRd.getValue());
    w.set("ksRs", (float)ksRs.getValue());

    // Optional
    w.set("bypass", bypass.getToggleState());
    w.set("sus", sus.getToggleState());
    w.set("xof", xof.getToggleState());
    w.set("kor", kor.getToggleState());
    w.set("attackLevelEnable", alEnable.getToggleState());
    w.set("attackLevel", (float)attackLevel.getValue());
    w.set("mask", mask.getToggleState());
    w.set("stereoPan", (float)stereoPan.getValue());
    w.set("stereoDepth", (float)stereoDepth.getValue());
    w.set("stereoUseWidth", stereoUseWidth.getToggleState());
    w.set("stereoWidth", (float)stereoWidth.getValue());

    // Wave Shape
    w.set("ws", ws.getSelectedId());

    // 種類ごとに別の名前で持つので、切り替えて保存し直しても互いを壊さない
    w.set("pcmFile", pluginOf(ctx).toStoredPath(pluginOf(ctx).opzx7PcmFilePaths[opIndex], pluginOf(ctx).defaultSampleDir, false));
    w.set("wtFile", pluginOf(ctx).toStoredPath(pluginOf(ctx).opzx7WtFilePaths[opIndex], pluginOf(ctx).defaultSampleDir, false));
    w.set("wt2File", pluginOf(ctx).toStoredPath(pluginOf(ctx).opzx7Wt2FilePaths[opIndex], pluginOf(ctx).defaultSampleDir, false));

    // PCM Play / Loop Point
    w.set("pcmOffset", (float)pcmOffset.getValue());
    w.set("speed", (float)speed.getValue());
    w.set("pcmRatio", (float)pcmRatio.getValue());
    w.set("pcmFixedSpeed", pcmFixedSpeed.getToggleState());
    w.set("pcmTone", pcmTone.getToggleState());
    w.set("pcmToneFit", pcmToneFit.getSelectedId() - 1);
    w.set("pcmOneSec", pcmOneSec.getToggleState());
    w.set("pcmOneSecLong", pcmOneSecLong.getSelectedId() - 1);
    w.set("pcmOneSecShort", pcmOneSecShort.getSelectedId() - 1);
    w.set("loopPointEnable", loopPointEnable.getToggleState());
    w.set("loopPointStart", (float)loopPointStart.getValue());
    w.set("loopPointEnd", (float)loopPointEnd.getValue());
    w.set("loopCount", (float)loopCount.getValue());

    // SSG Env
    w.set("se", se.getSelectedId());
    w.set("seFreq", (float)seFreq.getValue());

    // Components
    fix.writeParams(w, "fix");
    lfo.writeParams(w, "lfo");
    pitchEnv.writeParams(w, "pitchEnv");
    ssgSwEnv256.writeParams(w, "ssgSwEnv256");
    ssgSwPEnv256.writeParams(w, "ssgSwPEnv256");
    ssgHwPEnvOp.writeParams(w, "ssgHwPEnv");
    wtAmpModOp.writeParams(w, "wtAmpMod");
    opParamEnv.writeParams(w, "paramEnv");
    opTapParam.writeParams(w, "tapParam");
    ssgHwEnvOp.writeParams(w, "ssgHwEnv");
    wtModOp.writeParams(w, "wtMod");
    opSsgWave.writeParams(w);
}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。並び順を写し直すより確実で、
// 当時の互換の工夫もそのまま残る。
void GuiOpzx7::setImportingChParams(juce::StringArray& lines, int& index) {
	// Level
	levelComponent.setImportingParams(lines, index);

	// Algorithm & Feedback
	algModeSelector.setSelectedItemIndex(lines[index++].getIntValue(), juce::sendNotification);
	algSelector.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);

	algMatrixComp.setImportingParams(lines, index);
	for (int i = 0; i < Opzx7PrValue::ops; ++i) {
		setFeedbackValue(i, lines[index++].getFloatValue());
	}

	refreshFeedbackValues();

	int mode = algModeSelector.getSelectedItemIndex();
	if (mode == 0) {
	    updateAlgorithmDisplay();
	}
	else {
	    updateAlgorithmMatrixDisplay();
	}

	// Panpot
	panpotEnableToggle.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
	panpotSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);

	// Components (Global)
	ssgHwEnv.setImportingParams(lines, index);
	ssgSwEnv256g.setImportingParams(lines, index);
	glLfo.setImportingParams(lines, index);
	qualityComponent.setImportingParams(lines, index);
	unisonComponent.setImportingParams(lines, index);

	for (int i = 0; i < Opzx7PrValue::ops; i++) {
	    withOp(i, [this, &lines, &index, i] { getImportingOpParams(i, lines, index); });
	}

	// AMP ENV は後から足したので、旧フォーマットとの互換のため
	// ファイル末尾から読む。行が無ければ既定のままにする。
	if (index < lines.size()) {
	    ampEnvComponent.setImportingParams(lines, index);
	}

	if (index < lines.size()) {
	    ssgSwPEnv256g.setImportingParams(lines, index);
	}

	if (index < lines.size()) {
	    modComponent.setImportingBaseParams(lines, index);
	    modComponent.setImportingShapeParam(lines, index);
	}

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpzx7::writeChParams(Io::ParamWriter& writer) {
	presetName.writeChannelLabel(writer);

	// Level
	levelComponent.writeParams(writer, "level");
	tapAmpSeq.writeParams(writer, "tapAmp");
	tapPitchSeq.writeParams(writer, "tapPitch");
	tapParamSeq.writeParams(writer, "tapParam");
	paramEnv.writeParams(writer, "paramEnv");

	// Algorithm & Feedback
	writer.set("algMode", algModeSelector.getSelectedItemIndex());
	writer.set("alg", algSelector.getSelectedId());
	algMatrixComp.writeParams(writer, "algMatrixComp");
    for (int i = 0; i < Opzx7PrValue::ops; ++i) {
        writer.set("feedback" + juce::String(i + 1), getFeedbackValue(i));
    }

	// Panpot
	writer.set("panpotEnable", panpotEnableToggle.getToggleState());
	writer.set("panpot", (float)panpotSlider.getValue());
	writer.set("opStereo", opStereoToggle.getToggleState());

	// Components (Global)
	ssgHwEnv.writeParams(writer, "ssgHwEnv");
	ssgHwPEnv.writeParams(writer, "ssgHwPEnv");
	ssgSwEnv256g.writeParams(writer, "ssgSwEnv256");
	algEnv.writeParams(writer, "algEnv");
	glLfo.writeParams(writer, "glLfo");
	qualityComponent.writeParams(writer, "quality");
	unisonComponent.writeParams(writer, "unison");

	for (int i = 0; i < Opzx7PrValue::ops; i++) {
	    auto op = writer.arrayItem(Io::ParamKey::ops, i);

	    withOp(i, [this, &op, i] { writeOpParams(i, op); });
	}

	// 名前で持つので、置き場所に意味は無い
	ampEnvComponent.writeParams(writer, "ampEnv");
	ssgSwPEnv256g.writeParams(writer, "ssgSwPEnv256");
	modComponent.writeParams(writer, "wtMod");
	ampModComponent.writeParams(writer, "wtAmpMod");


}

// 3.0.0 より前の形式を読むための補助。履歴から戻したもの。
void GuiOpzx7::getImportingOpParams(int opIndex, juce::StringArray& lines, int& index) {
    // Detune / Multiplier
    mulDetune.setImportingParams(lines, index);

    // RG Env
    rgEn.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    rgAr.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgD1r.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgD1l.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgD2r.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgRr.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgTl.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // Normal Env
    ar.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    d1r.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    d1l.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    d2r.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rr.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    tl.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // Key Scale
    ksEn.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    ksMode.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
    ksrMA7.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    kslMA7.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
    ksrOPZ.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    kslOPZ.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    ksBp.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    ksLc.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
    ksRc.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
    ksLd.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    ksRd.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    ksRs.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // Optional
    bypass.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    sus.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    xof.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    kor.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    mask.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);

    // Wave Shape
    ws.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);

    pluginOf(ctx).unloadOpzx7PcmFile(opIndex);
    pluginOf(ctx).unloadOpzx7WtFile(opIndex);
    pluginOf(ctx).unloadOpzx7Wt2File(opIndex);

    int wsIdx = ws.getSelectedItemIndex();

    if (wsIdx == Opzx7PrValue::pcmIndex) {
        pcmFileNameLabel.setText(lines[index++], juce::dontSendNotification);

        if (pcmFileNameLabel.getText().isNotEmpty()) {
            pluginOf(ctx).loadOpzx7PcmFile(opIndex, pcmFileNameLabel.getText());
        }
    }
    else if (wsIdx == Opzx7PrValue::wtIndex) {
        wtFileNameLabel.setText(lines[index++], juce::dontSendNotification);

        if (wtFileNameLabel.getText().isNotEmpty()) {
            pluginOf(ctx).loadOpzx7WtFile(opIndex, wtFileNameLabel.getText());
        }

    }
    else if (wsIdx == Opzx7PrValue::wt2Index) {
        wt2FileNameLabel.setText(lines[index++], juce::dontSendNotification);

        if (wt2FileNameLabel.getText().isNotEmpty()) {
            pluginOf(ctx).loadOpzx7Wt2File(opIndex, wt2FileNameLabel.getText());
        }
    }

    // PCM Play / Loop Point
    pcmOffset.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    pcmRatio.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    loopPointEnable.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    loopPointStart.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    loopPointEnd.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // SSG Env
    se.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
    seFreq.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // Components
    fix.setImportingParams(lines, index);
    lfo.setImportingParams(lines, index);
    pitchEnv.setImportingParams(lines, index);
    ssgSwEnv256.setImportingParamsWithSixStep(lines, index);
    ssgSwPEnv256.setImportingParams(lines, index);
}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiOpzx7::setImportingQualityParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 2) return;

	qualityComponent.setBit(lines[0].getIntValue());
	qualityComponent.setRate(lines[1].getIntValue());

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpzx7::writeQualityParams(Io::ParamWriter& writer) {
	writer.set("bit", qualityComponent.getBit());
	writer.set("rate", qualityComponent.getRate());


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiOpzx7::setImportingOpPcmPlayParams(int opIndex, juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 5) return;

	pcmOffset.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	pcmRatio.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	loopPointEnable.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
	loopPointStart.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	loopPointEnd.setValue(lines[index++].getFloatValue(), juce::sendNotification);

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpzx7::writeOpPcmPlayParams(int opIndex, Io::ParamWriter& writer) {
	writer.set("pcmOffset", (float)pcmOffset.getValue());
writer.set("speed", (float)speed.getValue());
	writer.set("pcmRatio", (float)pcmRatio.getValue());
	writer.set("pcmFixedSpeed", pcmFixedSpeed.getToggleState());
	writer.set("pcmTone", pcmTone.getToggleState());
	writer.set("pcmToneFit", pcmToneFit.getSelectedId() - 1);
	writer.set("pcmOneSec", pcmOneSec.getToggleState());
	writer.set("pcmOneSecLong", pcmOneSecLong.getSelectedId() - 1);
	writer.set("pcmOneSecShort", pcmOneSecShort.getSelectedId() - 1);
	writer.set("loopPointEnable", loopPointEnable.getToggleState());
	writer.set("loopPointStart", (float)loopPointStart.getValue());
	writer.set("loopPointEnd", (float)loopPointEnd.getValue());
	writer.set("loopCount", (float)loopCount.getValue());


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiOpzx7::setImportingOpChFileParams(int opIndex, juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	getImportingOpParams(opIndex, lines, index);

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpzx7::writeOpChFileParams(int opIndex, Io::ParamWriter& writer) {
	writeOpParams(opIndex, writer);


}

void GuiOpzx7::bypassHiddenCategories()
{
    // いま隠れている区分だけを切る。出したままの区分は触らない。
    if (!pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv)) ampEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv)) ssgHwEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256)) ssgSwEnv256g.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod)) ampModComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv)) ssgHwPEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256)) ssgSwPEnv256g.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtPitchMod)) modComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Unison)) unisonComponent.setCategoryBypassed(true);

    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv)) ssgHwEnvOp.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256)) ssgSwEnv256.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod)) wtAmpModOp.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::PitchEnv)) pitchEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv)) ssgHwPEnvOp.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256)) ssgSwPEnv256.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtPitchMod)) wtModOp.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapSeq)) {
        tapAmpSeq.setCategoryBypassed(true);
        tapPitchSeq.setCategoryBypassed(true);
    }
    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapParam)) tapParamSeq.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv)) paramEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv)) opParamEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapParam)) opTapParam.setCategoryBypassed(true);
}

void GuiOpzx7::openEnabledCategories()
{
    // 効いている区分を開く。札を持たない区分は触らない。
    if (ampEnvComponent.hasBypassSwitch() && !ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(true);
    if (ssgHwEnv.hasBypassSwitch() && !ssgHwEnv.isCategoryBypassed()) ssgHwEnv.setCategoryOpen(true);
    if (ssgSwEnv256g.hasBypassSwitch() && !ssgSwEnv256g.isCategoryBypassed()) ssgSwEnv256g.setCategoryOpen(true);
    if (ampModComponent.hasBypassSwitch() && !ampModComponent.isCategoryBypassed()) ampModComponent.setCategoryOpen(true);
    if (ssgHwPEnv.hasBypassSwitch() && !ssgHwPEnv.isCategoryBypassed()) ssgHwPEnv.setCategoryOpen(true);
    if (ssgSwPEnv256g.hasBypassSwitch() && !ssgSwPEnv256g.isCategoryBypassed()) ssgSwPEnv256g.setCategoryOpen(true);
    if (modComponent.hasBypassSwitch() && !modComponent.isCategoryBypassed()) modComponent.setCategoryOpen(true);
    if (unisonComponent.hasBypassSwitch() && !unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(true);

    if (ssgHwEnvOp.hasBypassSwitch() && !ssgHwEnvOp.isCategoryBypassed()) ssgHwEnvOp.setCategoryOpen(true);
    if (ssgSwEnv256.hasBypassSwitch() && !ssgSwEnv256.isCategoryBypassed()) ssgSwEnv256.setCategoryOpen(true);
    if (wtAmpModOp.hasBypassSwitch() && !wtAmpModOp.isCategoryBypassed()) wtAmpModOp.setCategoryOpen(true);
    if (pitchEnv.hasBypassSwitch() && !pitchEnv.isCategoryBypassed()) pitchEnv.setCategoryOpen(true);
    if (ssgHwPEnvOp.hasBypassSwitch() && !ssgHwPEnvOp.isCategoryBypassed()) ssgHwPEnvOp.setCategoryOpen(true);
    if (ssgSwPEnv256.hasBypassSwitch() && !ssgSwPEnv256.isCategoryBypassed()) ssgSwPEnv256.setCategoryOpen(true);
    if (wtModOp.hasBypassSwitch() && !wtModOp.isCategoryBypassed()) wtModOp.setCategoryOpen(true);

    // 大区分は中の区分に合わせる。効いている区分があれば開く。
    if (anyCategoryEnabled(ampEnvComponent, ssgHwEnv, ssgSwEnv256g, ampModComponent)) ampMajorCat.setDetailVisible(true);
    if (anyCategoryEnabled(ssgHwPEnv, ssgSwPEnv256g, modComponent)) pitchMajorCat.setDetailVisible(true);
}

void GuiOpzx7::closeBypassedCategories()
{
    // 切ってある区分を閉じる。札を持たない区分は触らない。
    if (ampEnvComponent.hasBypassSwitch() && ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(false);
    if (ssgHwEnv.hasBypassSwitch() && ssgHwEnv.isCategoryBypassed()) ssgHwEnv.setCategoryOpen(false);
    if (ssgSwEnv256g.hasBypassSwitch() && ssgSwEnv256g.isCategoryBypassed()) ssgSwEnv256g.setCategoryOpen(false);
    if (ampModComponent.hasBypassSwitch() && ampModComponent.isCategoryBypassed()) ampModComponent.setCategoryOpen(false);
    if (ssgHwPEnv.hasBypassSwitch() && ssgHwPEnv.isCategoryBypassed()) ssgHwPEnv.setCategoryOpen(false);
    if (ssgSwPEnv256g.hasBypassSwitch() && ssgSwPEnv256g.isCategoryBypassed()) ssgSwPEnv256g.setCategoryOpen(false);
    if (modComponent.hasBypassSwitch() && modComponent.isCategoryBypassed()) modComponent.setCategoryOpen(false);
    if (unisonComponent.hasBypassSwitch() && unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(false);

    if (ssgHwEnvOp.hasBypassSwitch() && ssgHwEnvOp.isCategoryBypassed()) ssgHwEnvOp.setCategoryOpen(false);
    if (ssgSwEnv256.hasBypassSwitch() && ssgSwEnv256.isCategoryBypassed()) ssgSwEnv256.setCategoryOpen(false);
    if (wtAmpModOp.hasBypassSwitch() && wtAmpModOp.isCategoryBypassed()) wtAmpModOp.setCategoryOpen(false);
    if (pitchEnv.hasBypassSwitch() && pitchEnv.isCategoryBypassed()) pitchEnv.setCategoryOpen(false);
    if (ssgHwPEnvOp.hasBypassSwitch() && ssgHwPEnvOp.isCategoryBypassed()) ssgHwPEnvOp.setCategoryOpen(false);
    if (ssgSwPEnv256.hasBypassSwitch() && ssgSwPEnv256.isCategoryBypassed()) ssgSwPEnv256.setCategoryOpen(false);
    if (wtModOp.hasBypassSwitch() && wtModOp.isCategoryBypassed()) wtModOp.setCategoryOpen(false);

    // 大区分は中の区分に合わせる。どれも切ってあれば閉じる。
    if (allCategoriesBypassed(ampEnvComponent, ssgHwEnv, ssgSwEnv256g, ampModComponent)) ampMajorCat.setDetailVisible(false);
    if (allCategoriesBypassed(ssgHwPEnv, ssgSwPEnv256g, modComponent)) pitchMajorCat.setDetailVisible(false);
}

// ----------------------------------------------------------------------------
// FM 音源のパラメータファイルを読み込む
// ----------------------------------------------------------------------------
// 直し方は FM 音源のタブの [EX]OPZX7S Params と同じ。直した中身は画面の
// 部品へ入れるので、読み込んだあとの保存は CH Params と同じ中身になる。
void GuiOpzx7::importFmParams()
{
    FmToOpzx7::importFile(ctx,
        [this](const Io::ParamReader& reader) {
            // 読み終えてからまとめて描き直す
            GuiRefresh::Batch batch;

            readChParams(reader);

            presetName.loadChannelLabel({}, &reader);
        },
        [this](Io::ParamWriter& writer) { writeChParams(writer); });
}

// ==============================================================================
// Duplicate Ops Params
// ==============================================================================
// 並んだオペレーターのまとまりを、別のまとまりへ写す。オペレーターの
// パラメータに加えて、フィードバックと (使っていれば) アルゴリズム
// マトリックスのつながりも写す。
//
// マトリックスは、写し元・写し先のまとまりの外のオペレーターとつながって
// いると、写した先でどうつなげばよいかが決まらない。そのときは警告を出して
// 何も写さない。
void GuiOpzx7::duplicateOpsParams(const GuiComponentEdit::OpGroup& from, const GuiComponentEdit::OpGroup& to)
{
    if (!GuiComponentEdit::canDuplicate(from, to)) return;

    const bool matrix = algModeSelector.getSelectedItemIndex() != 0;

    AlgMatrixState state = algMatrixComp.getState();

    auto inFrom = [&](int op) { return op >= from.first && op < from.first + from.size; };
    auto inTo = [&](int op) { return op >= to.first && op < to.first + to.size; };
    auto inBoth = [&](int op) { return inFrom(op) || inTo(op); };

    if (matrix)
    {
        bool outside = false;

        for (int a = 0; a < Opzx7PrValue::ops; ++a)
        {
            for (int b = 0; b < Opzx7PrValue::ops; ++b)
            {
                const bool linked = state.mod[(size_t)a][(size_t)b] || state.fbMod[(size_t)a][(size_t)b];

                if (linked && (inBoth(a) != inBoth(b))) outside = true;
            }
        }

        if (outside)
        {
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                "Duplicate Ops Params",
                I18n::pick(u8"写し元・写し先のオペレーターが、ほかのオペレーターとアルゴリズムマトリックスでつながっています。\nつながりを外してから、もう一度お試しください。",
                    u8"The source or destination operators are connected to other operators in the algorithm matrix.\nDisconnect them and try again."));

            return;
        }
    }

    // オペレーターのパラメータ (素材も含む)
    ParamEdit::duplicateUnits(ctx, Opzx7PrKey::prefix, "OP", from.first, to.first, from.size);

    // フィードバック
    for (int i = 0; i < from.size; ++i) setFeedbackValue(to.first + i, getFeedbackValue(from.first + i));

    refreshFeedbackValues();

    if (!matrix) return;

    // マトリックス。写し先どうしのつながりを外し、写し元どうしのつながりを
    // 写し先へずらして入れる。写し元と写し先の間のつながりはそのまま残す。
    const int shift = to.first - from.first;

    AlgMatrixState next = state;

    for (int a = 0; a < Opzx7PrValue::ops; ++a)
    {
        for (int b = 0; b < Opzx7PrValue::ops; ++b)
        {
            if (inTo(a) && inTo(b))
            {
                next.mod[(size_t)a][(size_t)b] = false;
                next.fbMod[(size_t)a][(size_t)b] = false;
            }
        }
    }

    for (int a = 0; a < Opzx7PrValue::ops; ++a)
    {
        if (!inFrom(a)) continue;

        next.isCarrier[(size_t)(a + shift)] = state.isCarrier[(size_t)a];

        for (int b = 0; b < Opzx7PrValue::ops; ++b)
        {
            if (!inFrom(b)) continue;

            next.mod[(size_t)(a + shift)][(size_t)(b + shift)] = state.mod[(size_t)a][(size_t)b];
            next.fbMod[(size_t)(a + shift)][(size_t)(b + shift)] = state.fbMod[(size_t)a][(size_t)b];
        }
    }

    algMatrixComp.setState(next);
    pluginOf(ctx).setOpzx7AlgMatrix(next);

    updateAlgorithmMatrixDisplay();
}

// ==============================================================================
// 素材 (ParamEdit)
// ==============================================================================
// OPZX7 の素材はオペレーターごとの PCM・WT・WT2 のファイル
std::vector<ParamEdit::AssetSlot> GuiOpzx7::clipAssetSlots(const juce::String& prefix, bool wholeChannel)
{
    juce::ignoreUnused(wholeChannel);

    const int op = ParamEdit::unitIndexOf(prefix, Opzx7PrKey::prefix, "OP");

    if (op < 0 || op >= Opzx7PrValue::ops) return {};

    auto& p = pluginOf(ctx);

    return {
        { "pcm",
            [&p, op] { return p.opzx7PcmFilePaths[(size_t)op]; },
            [this, &p, op](const juce::File& file) {
                p.unloadOpzx7PcmFile(op);

                if (file.existsAsFile()) p.loadOpzx7PcmFile(op, file);

                updatePcmFileName(op, file.existsAsFile() ? file.getFileName() : Io::empty);
            } },
        { "wt",
            [&p, op] { return p.opzx7WtFilePaths[(size_t)op]; },
            [this, &p, op](const juce::File& file) {
                p.unloadOpzx7WtFile(op);

                if (file.existsAsFile()) p.loadOpzx7WtFile(op, file);

                updateWtFileName(op, file.existsAsFile() ? file.getFileName() : Io::empty);
            } },
        { "wt2",
            [&p, op] { return p.opzx7Wt2FilePaths[(size_t)op]; },
            [this, &p, op](const juce::File& file) {
                p.unloadOpzx7Wt2File(op);

                if (file.existsAsFile()) p.loadOpzx7Wt2File(op, file);

                updateWt2FileName(op, file.existsAsFile() ? file.getFileName() : Io::empty);
            } },
    };
}

void GuiOpzx7::collectClipAssets(const juce::String& prefix, bool wholeChannel,
    std::map<juce::String, juce::String>& out)
{
    ParamEdit::collectAssets(clipAssetSlots(prefix, wholeChannel), out);
}

void GuiOpzx7::applyClipAssets(const juce::String& prefix, bool wholeChannel,
    const std::map<juce::String, juce::String>& assets, bool clearOthers)
{
    ParamEdit::applyAssets(clipAssetSlots(prefix, wholeChannel), assets, clearOthers);
}
