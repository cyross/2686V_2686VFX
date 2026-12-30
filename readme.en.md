# Retro Sound VST "2686V" v4.5.0 README

(C)2026 CYROSS

## 1. Introduction

"2686V" (hereafter referred to collectively as "this software") provides the "2686V" family, a set of plugins that produce retro sound chip (FM/SSG/ADPCM, etc.) style audio.

The "2686V" family is made up of the following plugins.

- **2686V**: my dream ultimate retro sound VST plugin. Everything is in here.
- **2686VLight**: a lightweight version of 2686V
- **26V**: 2686VLight brought closer to the "26" configuration
- **86V**: 2686VLight brought closer to the "86" configuration
- **OPNV**: the OPN-family channels lifted out of 2686V
- **OPLV**: the OPL-family channels lifted out of 2686V
- **OPMV**: the OPM-family channels lifted out of 2686V
- **OPZX7SV**: a plugin positioned as a modern FM synthesis operator
- **OP24V**: a plugin for "OP24", our own FM synth with 24 operators (v4.5.0 onwards)
- **PULSEV**: the pulse channels (SSG, BEEP) lifted out of 2686V
- **WTV**: the wave memory channels (WT/WT2/WT+) lifted out of 2686V
- **PCMV**: the PCM channels (RHYTHM/ADPCM/ADPCM+) lifted out of 2686V
- **2686VFX**: an effect plugin derived from 2686V

## 2. Purpose

I wanted to write tracks in my DAW that sounded like they came off a "26" or a "86", and nothing out there met my standards. So I set out to build a plugin... or at least, that was the plan...

*The original goal was met in v3.0.0.*

## 3. Overview

### 3-0. Release history

- Please see the [release.en.md](release.en.md) for details.

### 3-1. Overall

*Bold entries are new or extended in v3.0.0.*

- 2686V:
  - My dream ultimate retro sound VST plugin.
  - A 100% accurate reproduction was impossible with my tech stack, so instead I built a plugin that gets as close as it can to the character of a range of sound chips.
  - Since the goal was "to make music", early development was written almost entirely by `Gemini3`.
    - **To work faster still, development now uses `Claude Code`.**
- **2686VLight**:
  - A lightweight version of 2686V.
  - Curve Edit Mode is removed from 2686V to lower the CPU load.
- **26V**:
  - 2686VLight brought closer to the "26" configuration.
    - Channels are OPN and SSG only.
- **86V**:
  - 2686VLight brought closer to the "86" configuration.
    - Channels are OPNA, SSG, RHYTHM and PCM only.
    - The "ADPCM" channel is renamed "PCM", and its initial audio quality is changed to "4-bit PCM".
    - The RHYTHM channel has 6 pads.
      - Parameter file compatibility is preserved.
- **OPNV**:
  - The OPN-family channels lifted out of 2686V.
  - Carries OPNA and OPN.
  - Curve Edit Mode can be switched on and off.
- **OPLV**:
  - The OPL-family channels lifted out of 2686V.
  - Carries OPL and OPL3.
  - Curve Edit Mode can be switched on and off.
- **OPMV**:
  - The OPM-family channels lifted out of 2686V.
  - Carries OPM.
  - Curve Edit Mode can be switched on and off.
- **OPZX7SV**:
  - A plugin positioned as a modern FM synthesis operator.
  - The OPZX7S channel and Curve Edit Mode extracted from 2686V, with a lower load.
  - Curve Edit Mode applies by default (the traditional linear mode is omitted).
- **OP24V**:
  - A plugin for "OP24", our own FM synth with 24 operators, based on OPZX7S (v4.5.0 onwards).
  - Carries OP24.
  - The algorithm is built in a 24 x 24 matrix.
  - *It is extremely demanding to run, so we recommend using it together with an NVIDIA GPU if possible.*
- **PULSEV**:
  - The pulse channels (SSG, BEEP) lifted out of 2686V.
  - Carries SSG and BEEP.
  - Curve Edit Mode can be switched on and off.
- **WTV**:
  - The wave memory channels (WT/WT2/WT+) lifted out of 2686V.
  - Carries WT, WT2 and WT+.
  - Curve Edit Mode can be switched on and off.
- **PCMV**:
  - The PCM channels (RHYTHM/ADPCM/ADPCM+) lifted out of 2686V.
  - Carries RHYTHM, ADPCM and ADPCM+.
  - Curve Edit Mode can be switched on and off.
- **2686VFX**:
  - An effect plugin derived from 2686V.
  - The effects and modulation used in 2686V, now usable on your DAW's instrument and audio tracks.
  - Omitted in v2.x.x; brought back for v3.0.0.
  - Carries the FX pane from 2686V as its main effect section.
    - The UI is adjusted to match.
  - Carries an FX unique to 2686VFX: the "PCM Bit Crusher".
    - The "QUALITY" section from the PCM-family channels, repurposed as an effect.
    - Only part of the BIT list is available.
  - Reordering applies to the FX only (including the PCM Bit Crusher).
  - On top of that, the following modulation from 2686V's sound engine has been added:
    - AMP ENV
      - Based on the one used in SSG and elsewhere.
    - SSG HW AMP ENV
      - Based on the one used in SSG and elsewhere.
    - SSG HW PITCH ENV
      - Based on the one used in SSG and elsewhere.
    - SSG SW AMP ENV11
      - Based on the one used in SSG and elsewhere.
    - PITCH ENV
      - Based on the one used in SSG and elsewhere.
    - SSG SW PITCH ENV11
      - Based on the one used in SSG and elsewhere.
    - WT PITCH MOD
      - Based on the one used in WT/WT2/WT+ and elsewhere.
    - WT AMP MOD
      - Based on the one used in WT/WT2/WT+ and elsewhere.
    - LFO
      - Based on the one used in OPZX7S.
    - MUL/DET
      - Based on the one used in OPZX7S.
      - Simplified version.
    - UNISON/HARMONY
      - Based on the one used in the sound channels.
      - Simplified version.
    - *Switched on and off by MIDI input.*
    - *The key that drives each modulation can be assigned (v3.6.0 onwards).*
    - *The UI follows the FX groups.*
    - *Bypass can be set per modulation, and all together from the main group.*
  - The FX and modulation groups sit in a single horizontal row; use the scroll bar to bring each into view.

## 4. Features

Please refer to [features.en.md](features.en.md) in the same directory.

### 4-1. Notes on processing load (v4.5.0 onwards)

- Render voices on several CPU threads ("CPU threads" on OP24V)
  - It helps when the PC's CPU has room to spare.
  - When other software is already using nearly all of the CPU, splitting the voices can make the sound break up more, not less. The smaller the audio buffer (128 samples, for example), the more likely this is.
  - If the sound breaks up, use a larger buffer, lower the number of threads, or turn the setting off.
- Tone mode for PCM
  - With the five "Fit" choices from "Compress (mean)" down, the waveform to play is built ahead of time.
  - In the cases below it is built when the key is pressed, so the sound may break up. Longer samples and more operators in tone mode make this more likely.
    - Right after changing the sample or the settings
    - While PARAM ENV, automation or the like is moving P.OFFSET or P.RATIO

## 5. Supported OS

- Windows 11 (x64/ARM64) or later
  - The ARM64 build is untested.

### 5-1. About the Linux build

- On hold for the time being.
  - Build settings are provided, however.

### 5-2. About the Mac build

- ...sorry!
  - I have received a report that it builds with `clang++` on macOS with only small changes.
  - The patch I was given was folded into 1.2.0.
  - **Build settings are provided (untested).**

## 6. Plugin format and version

- VST3 (3.8)

## 7. DAWs verified

- Steinberg Cubase Pro 15 (Windows)
- Image-Line FL Studio 2025 V25.2.4 (Windows)
- Ableton Live 12 Lite (Windows)
- Bandlab Cakewalk Sonar (Windows)

## 8. Contents

- This plugin consists of the following files.

*There are far too many preset and parameter files to list individually, so the file names inside those folders are omitted.*

```plaintext
- Windows
  - x86-64
    - VST3
      - 2686V.vst3 : the "2686V" synth plugin
      - 2686VLight.vst3 : the "2686VLight" synth plugin
      - 26V.vst3 : the "26V" synth plugin
      - 86V.vst3 : the "86V" synth plugin
      - OPNV.vst3 : the "OPNV" synth plugin
      - OPLV.vst3 : the "OPLV" synth plugin
      - OPMV.vst3 : the "OPMV" synth plugin
      - OPZX7SV.vst3 : the "OPZX7SV" synth plugin
      - PULSEV.vst3 : the "PULSEV" synth plugin
      - WTV.vst3 : the "WTV" synth plugin
      - PCMV.vst3 : the "PCMV" synth plugin
      - 2686VFX.vst3 : the "2686VFX" effect plugin
    - Standalone
      - 2686V.exe : the standalone program for 2686V
      - 2686VLight.exe : the standalone program for 2686VLight
      - 26V.exe : the standalone program for 26V
      - 86V.exe : the standalone program for 86V
      - OPNV.exe : the standalone program for OPNV
      - OPLV.exe : the standalone program for OPLV
      - OPMV.exe : the standalone program for OPMV
      - OPZX7SV.exe : the standalone program for OPZX7SV
      - PULSEV.exe : the standalone program for PULSEV
      - WTV.exe : the standalone program for WTV
      - PCMV.exe : the standalone program for PCMV
      - 2686VFX.exe : the standalone program for 2686VFX
  - ARM64
    - VST3
      - 2686V.vst3 : the "2686V" synth plugin
      - 2686VLight.vst3 : the "2686VLight" synth plugin
      - 26V.vst3 : the "26V" synth plugin
      - 86V.vst3 : the "86V" synth plugin
      - OPNV.vst3 : the "OPNV" synth plugin
      - OPLV.vst3 : the "OPLV" synth plugin
      - OPMV.vst3 : the "OPMV" synth plugin
      - OPZX7SV.vst3 : the "OPZX7SV" synth plugin
      - PULSEV.vst3 : the "PULSEV" synth plugin
      - WTV.vst3 : the "WTV" synth plugin
      - PCMV.vst3 : the "PCMV" synth plugin
      - 2686VFX.vst3 : the "2686VFX" effect plugin
    - Standalone
      - 2686V.exe : the standalone program for 2686V
      - 2686VLight.exe : the standalone program for 2686VLight
      - 26V.exe : the standalone program for 26V
      - 86V.exe : the standalone program for 86V
      - OPNV.exe : the standalone program for OPNV
      - OPLV.exe : the standalone program for OPLV
      - OPMV.exe : the standalone program for OPMV
      - OPZX7SV.exe : the standalone program for OPZX7SV
      - PULSEV.exe : the standalone program for PULSEV
      - WTV.exe : the standalone program for WTV
      - PCMV.exe : the standalone program for PCMV
      - 2686VFX.exe : the standalone program for 2686VFX
- Readme.md : brief documentation
- Readme.en.md : brief documentation (English)
- COPYING.txt : the GPLv3 licence terms
- [Dir]Assets : the asset file folder
  - [Dir]2686V
    - [Dir]Presets                 : the preset file folder for 2686V
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]OPLL Roms             : OPLL ROM preset voices (before using these, please be sure to read "About the presets in the OPLL Roms folder"!)
      - [Dir]SSG Drums             : the preset files the drum samples used by "SSG RHYTHM Sample.xml" were made from
      - [Dir]WT Samples            : reference preset files for wave memory
      - SSG RHYTHM Sample.xml      : a preset for the rhythm sound source sample
      - Tekitou PSG.xml            : a rough-and-ready PSG preset, for reference
      - M-M-Pro                    : presets for the rhythm and ADPCM (DPCM quality) channels doing the voice synthesis from a certain baseball game
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
    - [Dir]2686VLPresets           : the preset file folder for 2686VLight
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
    - [Dir]26VPresets              : the preset file folder for 26V
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
    - [Dir]2686VOPresets           : the preset file folder for 86V
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
    - [Dir]OPZX7Presets            : the preset file folder for OPZX7S
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
    - [Dir]OPNVPresets             : the preset file folder for OPNV
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
    - [Dir]OPLVPresets             : the preset file folder for OPLV
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
    - [Dir]OPMVPresets             : the preset file folder for OPMV
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
    - [Dir]WTVPresets              : the preset file folder for WTV
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
    - [Dir]PCMVPresets             : the preset file folder for PCMV
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
    - [Dir]PULSEVPresets           : the preset file folder for PULSEV
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
    - [Dir]Resources               : resource files (**never rename, edit or delete this folder or its contents!**)
    - [Dir]Samples                 : the folder for the initial sample (audio) files
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]M-Pro                 : voice synthesis from a certain baseball game (feat. a certain virtual singer)
      - Noise Close HiHat.wav      : a drum sample file used by "SSG RHYTHM Sample.xml"
      - Noise Open HiHat.wav       : a drum sample file used by "SSG RHYTHM Sample.xml"
      - Noise Snare.wav            : a drum sample file used by "SSG RHYTHM Sample.xml"
      - SSG Cymbal.wav             : a drum sample file used by "SSG RHYTHM Sample.xml"
      - SSG Kick.wav               : a drum sample file used by "SSG RHYTHM Sample.xml"
      - SSG Perc.wav               : a drum sample file used by "SSG RHYTHM Sample.xml"
    - [Dir]AmpEnvParams            : the parameter file folder for the global Amp Env
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
    - [Dir]ChannelParams           : the parameter file folder for each channel
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
    - [Dir]CustomizeColorSettings  : the folder for colour customisation files
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
    - [Dir]DetuneParams            : the parameter file folder for MUL/DET
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
    - [Dir]FxOrders                : the folder for files that store the effect order
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
    - [Dir]FxParams                : the folder for files that store the effect parameters
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
    - [Dir]LfoParams               : the folder for files that store the LFO parameters
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCC3               : the folder of files made for me by Claude Code (v3.3.0 onwards)
    - [Dir]PcmPlayParams           : the parameter file folder for the PCM playback position and so on
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
    - [Dir]PitchEnvParams          : the parameter file folder for pitch envelopes
      - [Dir]fromCC                : the folder of files made for me by Claude Code
        - [Dir]PitchEnv            : the parameter file folder for the traditional pitch envelope
        - [Dir]SsgSwPenv11         : for SSG SW Pitch ENV11; replaced with the [256] form (.ssgSwPEnv256) in v4.0.0
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
        - [Dir]SsgSwPEnv256        : for SSG SW PITCH ENV[256] (Arp / Vibrato / Trill / Se / Bend) (-ch is for a channel's head, -op for operators and pads, because the ON/OFF direction is reversed)
        - [Dir]TapPitch            : for TAP PITCH SEQUENCER
    - [Dir]QualityParams           : the parameter file folder for audio quality
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
    - [Dir]SsgHwEnvParams          : the parameter file folder for SSG HW AMP ENV and SSG HW PITCH ENV
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCC3               : the folder of files made for me by Claude Code (v3.3.0 onwards)
    - [Dir]SsgSwEnvParams          : the parameter file folder for step envelopes such as SSG SW AMP ENV[256] and for TAP AMP SEQUENCER
      - [Dir]fromCC                : the folder of files made for me by Claude Code
        - [Dir]SsgSwEnv            : for the traditional 6-step SSG SW AMP ENV; replaced with the [256] form (.ssgSwEnv256) in v4.0.0
        - [Dir]SsgSwEnv11          : for SSG SW AMP ENV(11); replaced with the [256] form (.ssgSwEnv256) in v4.0.0
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCCv4              : the folder of files made for me by Claude Code (v4.0.0 onwards, using v4.0.0 features)
        - [Dir]SsgSwEnv256         : for SSG SW AMP ENV[256] (Amp: echoes, NES-style decays, gates, tremolos and more) (-ch is for a channel's head, -op for operators and pads, because the ON/OFF direction is reversed)
        - [Dir]DutyEnv             : for DUTY RATIO ENVELOPE
        - [Dir]PeakEnv             : for PEAK RATIO ENVELOPE
        - [Dir]TlEnv               : for TL ENV (-tl127 for OPNA / OPN / OPM, -tl63 for OPL / OPL3 / OPZX7S). From v4.3.0 they load into the operator PARAM ENV[256] with TARGET set to TL
        - [Dir]AlgEnv              : for ALG ENV (-alg8 for chips with 8 ALGs, -alg2 for OPL)
        - [Dir]TapAmp              : for TAP AMP SEQUENCER
    - [Dir]CurveParams             : the parameter file folder for curve editing (only on plugins that have it)
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
    - [Dir]ToneNoiseParams         : the parameter file folder for the Tone/Noise mix and so on
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
    - [Dir]UnisonParams            : the parameter file folder for UNISON/HARMONY
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
    - [Dir]Wavetables              : the waveform file folder
      - [Dir]fromCC                : the folder of files made for me by Claude Code
        - [Dir]wt                  : the `.wt` files
        - [Dir]wt2                 : the `.wt2` files
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
    - [Dir]WtModParams             : the parameter file folder for WT PITCH MOD and WT AMP MOD
      - [Dir]fromCC                : the folder of files made for me by Claude Code
      - [Dir]fromCC2               : the folder of files made for me by Claude Code (v3.2.0 onwards)
      - [Dir]fromCC3               : the folder of files made for me by Claude Code (v3.3.0 onwards)
    - sample_bg.png                : a sample wallpaper
    - sample_bg01.png              : a sample wallpaper (the same as sample_bg.png)
    - sample_bg02.png              : a sample wallpaper (edited with Adobe Firefly)
    - sample_bg03.png              : a sample wallpaper (generated with Adobe Firefly)
    - sample_bg04.png              : a sample wallpaper (generated with Adobe Firefly)
    - sample_bg05.png              : a sample wallpaper (edited with Adobe Firefly)
    - sample_bg06.png              : a sample wallpaper (reusing the image that explained the wallpaper feature in the old manual)
```

### 8-1. About the bundled preset files

- Except for the presets in the `OPLL Roms` folder, **redistribution of the bundled preset files without permission is strictly prohibited** (you are free to use and modify them in your own work).

#### 8-1-1. About the presets in the `OPLL Roms` folder

- The presets in the `OPLL Roms` folder are based on the patch data in [Copyright free OPLL(x) ROM patches](https://github.com/plgDavid/misc/wiki/Copyright-free-OPLL(x)-ROM-patches), published on GitHub by David of Plogue.
- That patch data is published under `CC BY-SA`, so these presets may be redistributed and reused under `CC BY-SA 4.0`.
  - [CC-BY SA 4.0 (English)](https://creativecommons.org/licenses/by-sa/4.0/deed.en)
  - [CC-BY SA 4.0 (Japanese)](https://creativecommons.org/licenses/by-sa/4.0/deed.ja)

#### 8-1-2. About the presets generated with Claude Code

- Some of the bundled presets were generated with Claude Code. You may well find one that sounds like something you have heard before. The work was commissioned up front as material for distribution, Claude Code arrived at each patch by its own reasoning, and any such likeness is pure coincidence. The author accepts no responsibility in this regard.
- Depending on how a patch came out, its title and the sound it actually makes may not match either. That is coincidence in the same way, so please bear with it — take it in good humour.

### 8-2. About the bundled sample files

- **Redistribution of the bundled sample files without permission is strictly prohibited** (you are free to use and modify them in your own work).

### 8-3. About using the bundled presets and samples

- You do not need to apply to the author in advance or credit them to use the bundled presets and samples (except where explicitly stated otherwise), but **the author would be delighted to hear from you**, so please do get in touch.

## 9. Installation

- Extracting the archive creates the files listed under "Contents". Then do the following.

### 9-1. *.vst3

- Copy them into your VST3 folder.
  - On Windows (x64) the VST3 folder is usually here:
    - `C:\Program Files\Common Files\VST3`
  - **Copying into the VST3 folder requires administrator rights.**

### 9-2. The Assets folder

- Directly under the `Assets` folder there is a `2686V` folder. You **must** copy it **directly into your Documents folder**.
  - On Windows (x64) the Documents folder is usually here:
    - `C:\Users\(user name)\Documents`
  - What is inside the `2686V` folder already matches the layout each plugin reads. Presets are split per plugin (`Presets` for 2686V, `26VPresets` for 26V, and so on), so copying it as-is makes them show up in each plugin's list.

### 9-3. *.exe

- Copy them into any folder you like.

## 10. Uninstallation

- Deleting each `.vst3` from the VST3 folder completes the uninstall.
- For the `.exe` files, deleting them from the folder you copied them into completes the uninstall.

## 11. Launching

### 11-1. *.vst3

- Start your DAW and insert each plugin into a track or an effect slot.
- For the details of how to do that, follow your DAW's own instructions.

### 11-2. *.exe

- Double-click each executable in Windows Explorer.
- Creating a shortcut is handy.

## 12. Operation manual

- Provided on `GitHub Pages`.
  - [2686V Series Users manual](https://cyross.github.io/2686V-v4-Manual/en/)
  - [2686V Series Tutorials](https://cyross.github.io/2686V-v4-Tutrial/en/)

## 13. License

This software (the VST3 plugins) is covered by the GPLv3 (GNU General Public License v3). This is because it links against the "JUCE" framework and the "VST3 SDK", and inherits their licences (GPLv3/AGPLv3).

Source code in this repository is available under the MIT License. However, the compiled binary links against the JUCE framework and VST3 SDK, which are subject to the GPLv3. Therefore, any distributed binaries must comply with the GPLv3 terms.

Prohibited: redistributing this software, or the material files it contains, while misrepresenting its authorship, and selling it as a commercial product without the author's permission (altering or removing the copyright notice is not permitted under the terms of the GPLv3).

## 14. Terms of use and disclaimer

**On using it in your music.** Music, sound effects and other audio works produced with this software may be used freely and royalty-free, commercially or otherwise. The copyright in works created with this software belongs to the person who created them — that is, to you.

**Disclaimer.** This software is provided as is. The author accepts no responsibility whatsoever for any damage, disadvantage or trouble arising from its use.

**Trademarks.** VST is a trademark of Steinberg Media Technologies GmbH.

## 15. Contact

Please contact me at:

- `cyross4github_at_gmail.com`

## 16. Social and elsewhere

- [X](https://x.com/cyross4fortnite)
- [Youtube](https://www.youtube.com/@%E3%81%95%E3%81%84%E3%82%8D%E3%81%99)
- [Niconico](https://www.nicovideo.jp/user/3223933)
- [Piapro](https://piapro.jp/cyross\_p)
- [Booth](https://cyross.booth.pm/)
