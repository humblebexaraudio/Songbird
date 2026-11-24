# Songbird — vocal polish by Humble Bexar Audio (AU / VST3 / AUv3 for macOS, Windows and iOS)

**Download:** the latest macOS and Windows installers are on the [Releases page](https://github.com/humblebexaraudio/Songbird/releases/latest).

An original plug-in that makes a lead vocal sound like a confident, trained singer. It pulls every note onto pitch while keeping the singer's own voice, can add a steady vibrato to held notes, evens out loud and soft words, shapes the tone, and puts the voice in a polished, doubled, reverberant space. Set the key (or press **Learn**) and most of the work is done.

![Songbird, Silver finish](docs/images/silver.png)

## How it works
- **Pitch detection:** a YIN detector runs on a 16 kHz copy of the vocal and gives a new pitch every 4 ms, from 75 Hz (low bass) to 1050 Hz (high soprano). A three-frame median removes octave slips; quiet or noisy frames (breaths, S sounds) are treated as unvoiced.
- **Correction:** each note is matched to the nearest note of the key and scale (with hysteresis, so it doesn't flip between notes). The shift glides toward the target with a time constant set by **Correction**, and **Humanize** slows that glide on notes held longer than 0.3 s.
- **Pitch shifting:** pitch-synchronous overlap-add (PSOLA). Grains one pitch period apart are re-spaced to raise or lower the pitch, so the formants (the vowel and the character of the voice) stay where they are. Unvoiced sounds pass through at their original pitch. Shifts are limited to ±2 semitones.
- **Vibrato:** a 5.4 Hz vibrato that starts 0.22 s into a held note and fades in over 0.45 s, like a trained singer's.
- **Learn:** builds a histogram of the sung notes and matches it to major and minor key profiles (Krumhansl–Kessler) to set Key and Scale.
- **Voice and Stage:** a 75 Hz low cut, a soft-knee compressor with automatic make-up, three tone filters and soft saturation; then a two-voice modulated doubler and an 8-line feedback-delay-network plate.
- **Latency:** about 34 ms (1606 samples at 48 kHz), reported to the DAW so playback lines up.

## Controls
| Control | Range | What it does |
|---|---|---|
| **KEY** | C to B | The key's root note. |
| **SCALE** | Chromatic, Major, Minor, Major Pentatonic, Minor Pentatonic | Which notes are allowed. Chromatic snaps to the nearest semitone. |
| **LEARN / STOP** | button | Press, play 10–30 s of singing, press again. Sets Key and Scale. Needs at least 3 s of singing; stops itself after 60 s. The green LED blinks while it listens. |
| **CORRECTION** | 0–100 % | How hard and fast notes are pulled onto pitch. 0 % leaves pitch alone; 50–70 % is firm but natural; 100 % is the instant, hard-tuned effect. |
| **HUMANIZE** | 0–100 % | Slows correction on held notes (up to 5×) so they keep their natural movement. Short notes are still caught quickly. |
| **VIBRATO** | 0–100 % | Adds a 5.4 Hz vibrato to held notes, up to ±38 cents. |
| **TUNE ON** | on/off | Tune section in or out (red LED). Latency stays the same. |
| **SMOOTH** | 0–100 % | Gentle compressor with auto make-up: threshold −8 to −30 dBFS, ratio 1.5:1 to 4:1. |
| **WARMTH** | 0–100 % | Up to +4 dB at 190 Hz, −2.5 dB at 420 Hz, and soft saturation. |
| **PRESENCE** | 0–100 % | Up to +6 dB at 3.2 kHz. |
| **AIR** | 0–100 % | Up to +7 dB high shelf at 11 kHz. |
| **VOICE ON** | on/off | Voice section in or out (blue LED). |
| **SMOOTHING meter** | 0–12 dB | How much SMOOTH is turning the vocal down. |
| **DOUBLE** | 0–100 % | Two copies at 17 and 26 ms, gently detuned, left and right. |
| **SPACE** | 0–100 % | Plate reverb, 2 s decay, 22 ms pre-delay, low end kept out. |
| **STAGE ON** | on/off | Stage section in or out (amber LED). |
| **LEVEL** | −24 to +24 dB | Output level. |
| **FINISH** | 8 round swatches, bottom left | Faceplate finish (see below). |
| **? INSTRUCTIONS** | button, bottom right | Opens the built-in quick start. |

Every ON button fades in and out without clicks. With all three off, the output is the input delayed by the latency, bit for bit.

## The panel
The window is the Songbird faceplate: brushed metal (or polished enamel) drawn live in code (no image files), with **Humble Bexar Audio** at the top right. On it are:
- four Phillips screws, a bevelled plate edge and engraved lettering, and an original songbird logo
- machined metal knob caps on black knurled skirts, turning over a printed scale, with an amber readout under each knob (the light on the caps stays fixed as they turn)
- metal push buttons with built-in LEDs (red = Tune, blue = Voice, amber = Stage, blinking green = Learn)
- a black glass **pitch screen** showing the last 6 s: note lines for the key (root in amber), grey = sung pitch, amber = output; a green status line shows the key, Learn's progress and its result
- a **NOTE readout** with the note being tuned to, how many cents off the singer was, and a 21-segment tuning meter
- KEY and SCALE windows with step arrows (click the name for a list) and a 12-segment SMOOTHING meter

### Faceplate finishes
Songbird has eight finishes. Choose one with the small round **FINISH** swatches at the **bottom left of the faceplate**: the selected swatch has an amber ring and its name is shown beside the swatches. Right-clicking the faceplate or clicking the SONGBIRD logo gives the same choices. "Humble Bexar Audio" is on every finish. Six are brushed metal; the two **Polished Enamel** finishes are smooth, glossy enamel with no brushing.

| Finish | Surface | Lettering | Knob caps |
|---|---|---|---|
| **Silver** (default) | Brushed aluminium | Black | Aluminium |
| **Gunmetal Blue** | Brushed dark blued steel | White | Blued steel |
| **Burnt Orange** | Brushed burnt-orange metal | White | Bronze |
| **Vintage** | Brushed champagne brass with darker worn edges and a light patina | Dark brown | Brass |
| **Glacier Blue** | Brushed pale icy-blue metal | Deep navy | Frosted aluminium |
| **Pecan** | Brushed warm brown metal | Cream | Copper |
| **Polished Enamel Cream** | Glossy cream enamel (not brushed) | Dark brown | Chrome |
| **Polished Enamel Black** | Glossy black enamel (not brushed) | Cream | Chrome |

| Silver | Gunmetal Blue |
|---|---|
| ![](docs/images/silver.png) | ![](docs/images/gunmetal-blue.png) |
| **Burnt Orange** | **Vintage** |
| ![](docs/images/burnt-orange.png) | ![](docs/images/vintage.png) |
| **Glacier Blue** | **Pecan** |
| ![](docs/images/glacier-blue.png) | ![](docs/images/pecan.png) |
| **Polished Enamel Cream** | **Polished Enamel Black** |
| ![](docs/images/enamel-cream.png) | ![](docs/images/enamel-black.png) |

The finish only changes the look. It's saved with your session, and the last finish you pick becomes the default for new instances. That default is stored in `~/Library/Application Support/Humble Bexar Audio/Songbird.settings` (on Windows, `%APPDATA%\Humble Bexar Audio\Songbird.settings`).

- **Knobs:** drag up or down. Double-click resets to the default. Click the number to type a value.
- **Resizing:** drag the corner. The panel scales from half to double size (1040 × 620 at 100 %) and keeps its proportions.
- **Changing the look:** the colours of each finish are in `ui::palette()` in `PluginEditor.cpp` (set `enamel` for a glossy, unbrushed finish). The brushed and enamel surfaces come from `ui::makeBrushedMetal()`, the enamel gloss is drawn in `SongbirdContent::paint()`, the knobs from `KnobLookAndFeel`, and the control positions are in `SongbirdContent::resized()`.

The screenshots in `docs/images` are rendered by the real editor code: `tools/snapshot` builds a small program that runs a sung phrase through the plug-in and saves the faceplate in every finish (`cmake -B build-snap -S tools/snapshot && cmake --build build-snap`, then run `songbird_snapshot docs/images 1.5`).

## User guide
`docs/Songbird User Guide.pdf` is the guide for people using the plug-in, laid out like the Frazzler guide. It covers what Songbird does, installing on macOS, Windows and iOS, loading it in each DAW, a quick start with Learn, the panel, every control, the finishes, starting settings, getting the best results, troubleshooting, uninstalling and specifications. Both installers include it:
- **macOS:** `/Applications/Humble Bexar Audio/Songbird User Guide.pdf`
- **Windows:** `C:\Program Files\Humble Bexar Audio\Songbird\`, plus a Start menu shortcut

To change it, edit `docs/make_user_guide.py` and run `python3 docs/make_user_guide.py` (needs `pip install reportlab pillow`). Its screenshots are in `docs/images`.

The plug-in also has quick instructions built in (**? INSTRUCTIONS** on the faceplate). The installers show setup notes too: welcome, readme and conclusion pages on macOS, and before/after pages on Windows.

![Built-in instructions](docs/images/instructions.png)

## Build (macOS)
Requirements: Xcode (with its command-line tools), CMake 3.22 or newer (`brew install cmake`), and internet access the first time, because JUCE 8 is downloaded automatically.

```bash
cd Songbird
cmake -B build -G Xcode
cmake --build build --config Release
```

The build copies the plug-in here automatically:
- `~/Library/Audio/Plug-Ins/Components/Songbird.component` (AU, used by Logic)
- `~/Library/Audio/Plug-Ins/VST3/Songbird.vst3` (Ableton, Cubase, Reaper, Studio One, FL Studio, Bitwig…)
- The standalone app is in `build/Songbird_artefacts/Release/Standalone/`

The binary is universal (Apple Silicon and Intel). It targets macOS 10.13 (the oldest the current Xcode can build for; Apple Silicon Macs start at macOS 11), and the installer doesn't check the macOS version.

**Windows:** the same CMake project builds a VST3 and a standalone app with Visual Studio 2022 or newer (`cmake -B build` then `cmake --build build --config Release`). AU is skipped automatically. To pick formats yourself, pass `-DSONGBIRD_FORMATS="VST3;Standalone"`.

### Validate and load in Logic
```bash
auval -v aufx Sgbd Hmbx
```
1. Restart Logic. If it doesn't show up, go to **Logic Pro → Settings → Plug-in Manager**, select it and click **Reset & Rescan Selection**.
2. On a vocal channel strip, open **Audio FX → Audio Units → Humble Bexar Audio → Songbird**. Pick **Mono → Stereo** on a mono track so Double and Space are stereo.

## Building for iPhone and iPad (AUv3)
Requirements: a Mac with Xcode, and an Apple account signed in to Xcode (**Xcode › Settings › Accounts**). A free account works for your own devices; TestFlight and the App Store need a paid Apple Developer Program membership. It runs on **iOS / iPadOS 12 or later**.

```bash
cd Songbird
cmake -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS
open build-ios/Songbird.xcodeproj
```

1. In Xcode, select the **Songbird_Standalone** target, then under **Signing & Capabilities** choose your team. Do the same for **Songbird_AUv3**. If Xcode says the bundle ID is taken, add a suffix to `BUNDLE_ID` in `CMakeLists.txt` and run the cmake command again.
2. Plug in your iPhone or iPad, pick it as the run destination, choose the **Songbird_Standalone** scheme and press **Run**.
3. Open Songbird once on the device. Then add it as an effect in GarageBand, Logic Pro for iPad, AUM, Cubasis or any AUv3 host (**Audio Units › Humble Bexar Audio › Songbird**).

Or from the command line: `TEAM_ID=ABCDE12345 ./installer/ios/build_ios.sh` makes a development `.ipa` for your devices. Add `METHOD=app-store` to make one for TestFlight or the App Store.

Apps installed with a free account expire after 7 days. For longer, or to share with others, archive it (**Product › Archive**) and upload to TestFlight or the App Store with a paid account. iOS has no installer files like the Mac and Windows ones; apps reach other people only through TestFlight or the App Store.

The GitHub build compiles the iOS version too (unsigned) to check that it builds.

## Starting points
- **Natural pop lead:** Learn or set the key, Correction 55, Humanize 45, Vibrato 0–20, Smooth 40, Warmth 30, Presence 40, Air 35, Space 20.
- **Unsure singer, needs lots of help:** Correction 75, Humanize 30, Vibrato 40, Smooth 55, Double 25, Space 30.
- **Hard-tuned effect:** exact key, Correction 100, Humanize 0, Vibrato 0.
- **Ballad:** Correction 45, Humanize 70, Vibrato 35, Warmth 45, Space 40.
- **Backing vocals:** Correction 70, Humanize 20, Smooth 60, Air 40, Double 60, Space 30.
- **Rap / spoken word:** Tune off (or Correction 20, Chromatic), Smooth 60, Presence 45, Space 10.

## Tests
The DSP core (`Source/SongbirdDSP.h`) is plain C++ and has its own tests on synthetic sung vowels. They check that:
- notes sung 25–45 cents sharp land within 1.3 cents at Correction 100 % and within 4 cents at 60 % (44.1 and 96 kHz), and Correction 0 % leaves pitch within 1 cent of the input
- low bass to high soprano (92–659 Hz) sung 30 cents flat is corrected; in C major an F# +20 cents comes out as G
- Vibrato adds about ±38 cents at 5.4 Hz to held notes and nothing at 0 %; Humanize keeps more of a held note's movement
- a +3 semitone shift keeps the vowel (spectral centroid 836 → 841 Hz, where resampling would give 994 Hz)
- a melody with leaps and scoops has no clicks
- Learn finds Eb major, A minor, G major and F# minor from melodies sung up to 22 cents off, and refuses to guess from under 3 s
- with every section off the output is the input delayed by exactly 1606 samples, bit for bit; breath noise keeps its level; silence stays exact silence
- Double widens a mono vocal, Stage off keeps it centred, the plate leaves a tail
- everything stays finite and bounded from 22.05 to 192 kHz with every knob at maximum, and CPU use is about 1.5 % of one core at 48 kHz

```bash
cmake -B build-tests -DSONGBIRD_TESTS_ONLY=ON
cmake --build build-tests
./build-tests/songbird_tests
```

## Making an installer to share
After a Release build, run `./installer/macos/make_installer.sh`. It creates `dist/Songbird-1.0.0-macOS.pkg`, which installs the AU and VST3 for all users, plus the user guide in `/Applications/Humble Bexar Audio`. **Customize** in the installer lets people pick which of the three to install.

- **Unsigned** (free): works, but macOS blocks it the first time. The other person has to Control-click it and choose Open, or go to **System Settings → Privacy & Security** (**System Preferences → Security & Privacy** on macOS 12) and click **Open Anyway**.
- **Signed and notarized** (needs a paid Apple Developer account): opens with no warnings. Create "Developer ID Application" and "Developer ID Installer" certificates, run `xcrun notarytool store-credentials songbird-notary` once, then set `APP_CERT`, `INST_CERT` and `NOTARY_PROFILE` (see the top of the script) before running it.

**Windows:** after a Release build, run `iscc installer\windows\Songbird.iss` ([Inno Setup 6](https://jrsoftware.org/isinfo.php)). It creates `dist\Songbird-1.0.0-Windows-Setup.exe`, which installs the VST3, the standalone app, the user guide and Start menu shortcuts, and adds an uninstaller.

## Building installers on GitHub (no Mac or PC needed)
Push this folder to a GitHub repository. The workflow in `.github/workflows/build.yml` runs on every push. It runs the DSP tests, publishes the user guide, then builds:
- **Songbird-1.0.0-macOS.pkg** for macOS (AU + VST3, universal, checked with auval), on GitHub's Mac machines
- **Songbird-1.0.0-Windows-Setup.exe** for Windows (VST3 + standalone, made with Inno Setup from `installer/windows/Songbird.iss`)
- the iOS AUv3 and app, unsigned, to check that it compiles

Both installers include the user guide.

When the run finishes, a push to `main` also publishes both installers and the user guide as the **Songbird 1.0.0** release on the repository's **Releases** page (re-running replaces the files). You can also download them from the run's **Artifacts** section on the **Actions** tab. To run it by hand, open **Actions → Build installers → Run workflow**.

The Mac installer is unsigned unless you add your Apple Developer ID certificates and notarization login as repository secrets. The top of the workflow lists the secret names. The Windows installer is unsigned, so Windows SmartScreen will warn the first time: click **More info → Run anyway**.

## Customizing
The company is **Humble Bexar Audio** (manufacturer code `Hmbx`) and the plug-in code is `Sgbd`; both are set in `CMakeLists.txt`. Keep these codes the same in every future version, or hosts treat it as a different plug-in and old sessions lose their settings. To distribute to other Macs without warnings, sign and notarize it (see above).

Sound tuning lives at the top of `Source/SongbirdDSP.h`:
- `kMinHz`, `kMaxHz`: the pitch range (lowering `kMinHz` raises the latency)
- `kYinThreshold`, `kVoicedMaxAperiod`, `kGateDb`: what counts as a sung note
- `kHysteresisSemis`, `kHoldGapS`, `kMaxShiftSemis`: how notes are chosen and how far they can move
- `kVibratoRateHz`, `kVibratoDepthSemis`, `kVibratoDelayS`, `kVibratoFadeS`: the vibrato
- `kHumanizeHoldS`, `kHumanizeMaxSlow`: Humanize
- `Engine::updateTuner()`: how Correction maps to speed (`tau`)
- `Engine::updateVoiceFilters()` and the compressor in `processFrame()`: the Voice section
- `Plate::prepare()` and the doubler constants in `processFrame()`: the Stage section

## Source layout
| File | Purpose |
|---|---|
| `Source/SongbirdDSP.h` | Pitch detector, PSOLA shifter, scale quantizer, key learner, vibrato, voice chain, doubler, plate (no JUCE dependency) |
| `Source/PluginProcessor.*` | Parameters, Learn start/stop and applying its results, latency, finish setting, state save/restore |
| `Source/PluginEditor.*` | The faceplate: brushed metal and polished enamel, eight finishes, knobs, LED buttons, screws, pitch screen, tuner readout, meters, built-in instructions |
| `tools/snapshot/` | Renders the faceplate in each finish to `docs/images` |
| `docs/make_user_guide.py` | Builds `docs/Songbird User Guide.pdf` |
| `docs/images/` | Faceplate renders used by the guide and this README |
| `installer/macos/` | `make_installer.sh`, `distribution.xml` and the installer's pages |
| `installer/windows/` | Inno Setup script and the installer's pages |
| `installer/ios/` | `build_ios.sh` and `ExportOptions.plist` |
| `tests/core_test.cpp` | DSP tests |

## A note on naming
Auto-Tune (Antares) and Melodyne (Celemony) are trademarks of their owners. Songbird is an independent design that does a similar kind of job. It doesn't use their names, artwork or code and isn't affiliated with them. Keep it that way if you release it publicly.
