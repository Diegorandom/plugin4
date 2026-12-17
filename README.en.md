[Español](README.md) · **English**

# Plugin4 — Practice 4

A JUCE plugin with two processes: `tanh` curve saturation and stereo width through a Mid/Side matrix.

This repository is the starting point for **Practice 4**. The plugin already works. What is graded is what you improve on top of it.

## Table of contents

1. The practice, described in full
2. What is in this repository
3. Requirements
4. How to build it and how to test it in the DAW
5. The signal flow
6. The two processes, with their code
7. The controls
8. The presets
9. Five tests to hear what it does
10. How to measure without opening a DAW
11. How to know whether your improvement is done
12. What you deliver
13. The rubric
14. The rule for the A/B video
15. Known limits
16. License

**Class documentation (in Spanish):** [docs/documentacion-de-clase.md](docs/documentacion-de-clase.md)

---

## 1. The practice, described in full

**Purpose.** This plugin saturates a signal and controls its stereo amplitude. Both processes are already written and verified. The practice consists of **measuring a defect, fixing it, and proving that the fix works**.

**Why this version.** Reproducing an algorithm was already done in Practice 3. What is missing is the next step: find a problem with a measurement, propose a change, and check that the number improves. That is engineering, not typing.

**What you deliver.** Three things.

| Deliverable | Format | Weight |
|---|---|---|
| The improved plugin, which builds from clean | code | 35 % |
| The improvement document | one page | 25 % |
| The A/B video, with levels matched | 20 to 40 s | 25 % |
| What worked in the previous version still works | builds and sounds | 15 % |

**The mandatory improvement.** Your own bypass with a crossfade, without a click. Today the host does the bypass and it cuts abruptly. An abrupt cut is a step, and a step has energy at every frequency. It sounds like a click.

What your plugin has to do:

- Your own bypass control.
- A ramp of between 10 and 30 ms when switching.
- No jump in the waveform during the transition.

**How it is checked.** Play a 440 Hz sine. Automate the bypass on and off four times per second. Look at the waveform.

- Without a ramp: there is a vertical jump.
- With a ramp: there is a smooth transition.

**Acceptance criterion.** The maximum jump between consecutive samples during switching cannot exceed twice the jump of the sine in steady state. Measure it and paste the number.

**The optional improvement.** Pick one of these four. Each one comes with its measurement.

| Improvement | How it is shown | What it costs |
|---|---|---|
| Oversampling 2× or 4× | Aliasing energy with a 5 kHz sine, before and after | Latency, which must be declared in samples |
| Polarity and output trim | Add the original signal to the processed one and invert one: it should give silence | Two new controls, and the saved state changes |
| Level or correlation meter | In mono it reads +1; with one channel inverted it reads −1 | Writing from the audio thread, with atomics |
| State version | Open a session saved with the previous version and see it restored | Compatibility and a migration |

**The document.** One page, with these four questions in order.

1. What the plugin did before your change. Two or three sentences.
2. What defect you found, and how you measured it. With the number before.
3. What you changed, and why that fixes it. One sentence on the mechanism.
4. What number came out after, and what the change costs.

The fourth question is what separates a report from a sales pitch. Every improvement costs something: latency, CPU, one more control, or a case that can no longer be saved.

**The rubric.**

| Criterion | What is looked at | Weight |
|---|---|---|
| The improvement exists and is measured | The number before and after, reproducible | 35 % |
| The documentation explains the mechanism | Why it works | 25 % |
| The A/B is level-matched | It says how the levels were matched, and the difference is audible | 25 % |
| Nothing broke | Builds from clean and loads in the DAW | 15 % |

Without a measured number there is no first criterion, even if the code compiles.

## 2. What is in this repository

| File | What it contains |
|---|---|
| `PluginProcessor.cpp` | The two DSP functions and the audio loop |
| `PluginProcessor.h` | The parameters and the state |
| `PluginEditor.cpp` | The window, one control per parameter |
| `PluginEditor.h` | The editor declaration |
| `RighteousLookAndFeel.h` | The skin: radial panel and colours |
| `check.cpp` | A program that runs the processor without a DAW |
| `CMakeLists.txt` | The build for AU, VST3 and Standalone |
| `tests.cpp` | The suite: checks each improvement against a measurement |
| `run-tests.sh` | One command to build and run the suite |
| [`docs/documentacion-de-clase.md`](docs/documentacion-de-clase.md) | **The class documentation (in Spanish)**: controls, units, tests and references |

The DSP lives in the first 40 lines of `PluginProcessor.cpp`. They are two functions, sixteen lines in total. Everything else is the scaffolding a plugin needs to exist.

## 3. Requirements

| What | Version |
|---|---|
| C++ | 17 |
| JUCE | series 8. Anything from 8.0.12 to 8.0.16 works |
| CMake | 3.22 or later |
| Compiler | Xcode on macOS, Visual Studio on Windows |
| DAW | any that loads VST3. AU only exists on macOS |

**About the JUCE licence.** JUCE is dual-licensed: AGPLv3 or commercial. This repository is published under AGPLv3, so you can build it without paying. If one day you sell a plugin made with JUCE and do not want to open the source, you will need to buy the commercial licence.

## 4. How to build it and how to test it in the DAW

### 4.1 Build

Three commands. The first is run once; the other two, every time you change code.

```bash
cmake -S . -B build -DJUCE_DIR=/Applications/JUCE-8.0.16-security
cmake --build build --config Release -j 8
```

If JUCE is in `/Applications/JUCE` or in `/Applications/JUCE-8.0.16-security`, `JUCE_DIR` is optional and you can write only:

```bash
cmake -S . -B build
cmake --build build --config Release -j 8
```

On Windows, with Visual Studio installed:

```bat
cmake -S . -B build -DJUCE_DIR=C:/JUCE
cmake --build build --config Release -j 8
```

### 4.2 Only the VST3

If you do not want to build all three formats, ask for the target by name.

```bash
cmake --build build --config Release --target Plugin4_VST3 -j 8
```

The other two targets are called `Plugin4_AU` and `Plugin4_Standalone`.

### 4.3 Where the files end up

The project has `COPY_PLUGIN_AFTER_BUILD` enabled, so every build **installs** the plugin into your user folders. No `sudo` and no copying by hand.

| Format | Path | On Windows |
|---|---|---|
| VST3 | `~/Library/Audio/Plug-Ins/VST3/Plugin4.vst3` | `C:\Program Files\Common Files\VST3\Plugin4.vst3` |
| AU | `~/Library/Audio/Plug-Ins/Components/Plugin4.component` | does not exist |
| Standalone | `build/Plugin4_artefacts/Release/Standalone/Plugin4.app` | `build\Plugin4_artefacts\Release\Standalone\Plugin4.exe` |

The VST3 also stays in `build/Plugin4_artefacts/Release/VST3/Plugin4.vst3`. That copy is the build one, not the installed one.

**Check that the installation is from right now.** If the date is not your build time, the DAW will load the old binary.

```bash
ls -l ~/Library/Audio/Plug-Ins/VST3/Plugin4.vst3/Contents/MacOS/Plugin4
```

### 4.4 Open it in the DAW

**REAPER.** Nothing to scan. Open the FX browser and look for `Plugin4` in the VST3 folder. Drag it to a track. If it does not appear, close and reopen REAPER.

**Ableton Live.** Preferences, Plug-Ins, enable VST3 and press *Rescan*. It appears under effects, inside the Casa Occidente vendor.

**Logic Pro.** It only loads the AU. If you just built, close Logic before opening it. If it does not appear, quit Logic and run `killall -9 AudioComponentRegistrar` to force a rescan.

**Standalone.** The `.app` does not need a DAW. Double-click it. It is the quickest way to see that the plugin starts.

### 4.5 Test it with a signal

1. Create an audio track and put a 440 Hz sine, or a vocal loop.
2. Insert `Plugin4`.
3. Raise `Drive` to 100 % and `Input Gain` to +12 dB. The sound hardens.
4. Lower `Sides` to 0. The image moves to the centre and drops 6 dB.
5. Raise `Sides` to 2. The image widens and the right channel is inverted.
6. Set `Auto Makeup` to 100 % and toggle bypass. The level does not change, and you hear only the timbre change.

### 4.6 If the DAW does not see it, or the old plugin plays

These are the four failures, in the order they happen.

| Symptom | Cause | Fix |
|---|---|---|
| It does not appear in the list | The host has not rescanned | Rescan in preferences, or restart the DAW |
| It appears and does nothing | It loaded an earlier binary still in memory | Quit the DAW completely, reopen it, remove the plugin and insert it again |
| Logic does not list it | The AU registry has not refreshed | Quit Logic and run `killall -9 AudioComponentRegistrar` |
| macOS blocks it | The binary is not signed | System Settings, Security & Privacy, *Open Anyway* |

**How to know which version you loaded.** This plugin shows its name and its number of controls in the window. If the window does not match what you built, it is the old binary.

## 5. The signal flow

```
stereo input → Tanh Saturation → Mid/Side → stereo output
```

The order matters. `Tanh Saturation` works per channel. `Mid/Side` works across channels, so it needs both.

## 6. The two processes, with their code

These are the sixteen lines you need to understand.

```cpp
static inline void tanhSat (float& s, float inputGain, float drive, float outputGain)
{
    // The controls are in dB; the process works in linear gain.
    const float entrada = std::pow (10.0f, inputGain / 20.0f);
    const float salida  = std::pow (10.0f, outputGain / 20.0f);

    s *= entrada;

    const float wet = std::tanh (s);                    // the curve is the whole process

    s = drive * wet + (1.0f - drive) * s;               // dry/wet
    s *= salida;
}

static inline void midside (float& l, float& r, float mid, float sides)
{
    const float m = ((l + r) * mid) / 1.414213562f;      // the square root of 2
    const float sd = ((l - r) * sides) / 1.414213562f;
    l = (m + sd) / 1.414213562f;
    r = (m - sd) / 1.414213562f;
}
```

**Why `tanh` produces only odd harmonics.** The curve is symmetric: `tanh(−x) = −tanh(x)`. A symmetric curve cannot tell top from bottom, so it cannot produce the second harmonic. It does produce the third, the fifth and the seventh.

Measured with an FFT on `tanh(2·sin t)`, with the fundamental at 1:

| Harmonic | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 9 |
|---|---|---|---|---|---|---|---|---|
| Amplitude | 1.000 | 0.000 | 0.169 | 0.000 | 0.038 | 0.000 | 0.009 | 0.002 |

The even ones come out at exact zero. They are not small: they do not exist.

**Why Mid/Side is transparent at 1 and 1.** With both gains at 1, the output is `L = ((L+R) + (L−R)) / 2 = L`. The matrix is the identity until a control moves.

**About the `1/√2`.** It is a gain normalisation, not a property of the matrix. The canonical references write `M = L + R` and reconstruct with `L = (M+S)/2`. With the square root of 2, Mid and Side keep the power of L and R.

## 7. The controls

| Control | Range | Default | What it does |
|---|---|---|---|
| Input Gain | −24 to +24 dB | 0 dB | Gain before the curve |
| Drive | 0 to 100 % | 50 % | Dry/wet mix. At 0 there is no saturation |
| Output Gain | −24 to +24 dB | 0 dB | Gain after the curve |
| Mid | 0 to 2, read in dB | 1, i.e. 0 dB | How much of the L+R sum survives |
| Sides | 0 to 2, read in dB | 1, i.e. 0 dB | How much of the L−R difference survives |
| Auto Makeup | 0 to 100 % | 0 % | Automatic level compensation |

The controls are smoothed at 20 ms. A knob jump does not produce steps.

**Auto Makeup.** It measures the RMS of the dry signal and of the processed signal, and applies the ratio at the end. It matches the level between bypass and active. It does not match peaks, and that is on purpose: `tanh` lowers the crest factor, and that difference is what you are supposed to hear.

With the control at 0, the audio path is left untouched.

## 8. The presets

The preset names are in Spanish in the code (`nombresPreset` in `PluginProcessor.cpp`).

| # | Name | What it sets |
|---|---|---|
| 0 | Init | Everything at default |
| 1 | Transparente | `drive` 0, no makeup |
| 2 | Saturacion 30 % | `input` +6 dB, `drive` 30 %, makeup 100 % |
| 3 | Saturacion 60 % | `input` +12 dB, `drive` 60 %, makeup 100 % |
| 4 | Saturacion 100 % | `input` +18 dB, `drive` 100 %, makeup 100 % |
| 5 | Solo Mid | `sides` 0: only what the channels share |
| 6 | Solo Side | `mid` 0: only the difference between channels |
| 7 | Ancho x2 | `sides` 2 |

The three saturation presets set Auto Makeup to 100 % so the comparison is about timbre, not volume.

Each preset sets **every** parameter, not only its own. Otherwise, choosing a preset would inherit the values of the previous one.

## 9. Five tests to hear what it does

They are done with a 440 Hz sine and the DAW's spectrum analyser.

| # | Settings | What should happen |
|---|---|---|
| 1 | Drive 0, Mid 1, Sides 1 | The output is identical to the input |
| 2 | Input +12 dB, Drive 100 % | The analyser shows 440, 1320, 2200 and 3080. 880 does not appear |
| 3 | Raise Input from 0 to +12 dB | The peak rises, but by less than 12 dB. `tanh` compresses the crests |
| 4 | Sides 0, then 2 | Mono, then wide with the right channel inverted |
| 5 | Output −6 dB | The level drops 6 dB |

**With a mono source there is no stereo effect.** If `L = R`, the side is zero and `Sides` does nothing. That is the arithmetic of the matrix, not a defect. To widen a mono signal you need decorrelation, which is another process.

To know whether your source is mono: duplicate the track, invert the phase of one copy and sum them. If it comes out silent, it is mono.

## 10. How to measure without opening a DAW

The project ships a program that runs the real processor, without the plugin wrapper.

```bash
cmake --build build --config Release --target CheckPlugin4
./build/CheckPlugin4_artefacts/Release/CheckPlugin4
```

It prints two things. First, the Mid/Side matrix with three input signals and three `Sides` values. Then, the eight presets and what each one sets.

That program is the model for what the practice asks: **a reproducible number before believing that something works**.

## 11. How to know whether your improvement is done

There is a suite. Run it with one command, from the root of the repo:

```bash
./run-tests.sh
```

It builds the real processor and tests it without a DAW. It takes less than a minute.

**How to read it.** Each improvement prints `PASA`, `FALLA` or `OMITE`. At the end:

- `VERDE` and exit code 0: the mandatory one passes and there is at least one optional one.
- `ROJO` and exit code 1: something is missing.

**Today the suite is red, and that is correct.** The starting repo does not ship the bypass, so the first test fails. Verified: with a reference implementation, the ratio drops to 0.66 and it turns green. The suite can pass.

**The contract.** Each improvement is requested by the name of its parameter. If the name does not match, the test fails and says which one is missing. It is not a whim: without a fixed name, the test cannot find your control.

| Improvement | Parameter | Range | Meaning |
|---|---|---|---|
| Bypass (mandatory) | `master.bypass` | 0 to 1 | 0 processes, 1 bypasses |
| Polarity | `master.polarity` | 0 to 1 | 0 normal, 1 inverted |
| Output trim | `master.trimDb` | −24 to 24 | final gain in dB |
| Oversampling | `master.oversample` | 0 to 1 | 0 off, 1 with 4× |
| Meter | `master.correlation` | −1 to 1 | L/R correlation |

They are declared in `createLayout()`, next to the other parameters, following the same pattern.

**What each test measures.**

1. **Bypass.** A 48 Hz sine with the bypass switched at the crest and at the trough. It compares the maximum jump during switching with the steady-state one. The first cannot exceed twice the second.
2. **Polarity and trim.** The inverted signal has to be the exact negative. The trim at −6 dB has to scale by 0.501.
3. **Oversampling.** A 5 kHz sine at +12 dB. The aliasing at 3 kHz has to drop 6 dB or more when enabled. The plugin also has to declare its latency.
4. **Meter.** In mono it reads +1. With one channel inverted, −1.

**If a test does not apply**, it prints `OMITE` and does not count as a failure. But if there is no optional improvement, the suite comes out red.

## 12. What you deliver

1. The code, which builds from clean with the commands in section 4.
2. A one-page PDF or Markdown document with the four questions from section 1.
3. A 20 to 40 second video with the A/B level-matched.

The video needs no editing. It can be a screen capture of the DAW.

## 13. The rubric

| Criterion | Weight | How it is checked |
|---|---|---|
| The improvement exists and is measured | 35 % | The number before and after, reproducible by the instructor |
| The documentation explains the mechanism | 25 % | Answers the four questions, in order |
| The A/B is level-matched | 25 % | It says how the level was matched, and the difference is audible |
| Nothing broke | 15 % | Builds from clean, loads in the DAW, the presets still work |

A plugin that improves the sound but brings no number scores zero on the first criterion.

## 14. The rule for the A/B video

One passage, two listens: with and without bypass.

**The two listens must be at the same level.** If the improvement raises the volume, the comparison does not count and that criterion scores zero.

There are two ways to match them:

1. Set **Auto Makeup** to 100 %. The plugin matches the RMS by itself.
2. Match by hand with `Output Gain` until both meters read the same.

## 15. Known limits

They go here, not in small print.

- **`auval` can fail on a machine with a broken audio unit registry.** It is not the plugin.
- **The project uses `RighteousLookAndFeel.h`.** If you change the skin, the editor stops matching the other practices.
- **The Auto Makeup comparison is RMS.** With very dynamic signals the follower takes time to settle.

## 16. License

AGPLv3. You can use, study, modify and share this code. If you distribute a modified version, it must go with its source code and under the same licence.

Made with [JUCE](https://juce.com). The module is *Diseño de aplicaciones interactivas de tecnología musical* (Interactive Music Technology Application Design), Bachelor's in Music Technology and Production.
