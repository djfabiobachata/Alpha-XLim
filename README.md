# Alpha XLim

**Look-ahead brickwall peak maximizer** for mastering, mixing and video post-production.
VST3 and Audio Unit, for macOS (Apple Silicon + Intel) and Windows (x64).

![Alpha XLim](docs/screenshot.png)

Alpha XLim makes a track louder without letting a single peak go over the level you choose.
Turn **THRESHOLD** down to push the signal into the limiter, set the **OUT CEILING** to the maximum
output level you want, and the plug-in takes care of the rest: transparent gain reduction,
program-adaptive release, true-peak safe output and optional dither for the final bounce.

---

## Features

- **Brickwall limiting with 1.5 ms look-ahead.** The output never goes above the ceiling: the gain
  is already reduced when a peak arrives, so it is not clipped. The attack is smooth, so there are no clicks.
- **Threshold + Out Ceiling workflow.** Lowering the threshold raises the level, and the ceiling sets the output peak.
- **Auto release (program adaptive).** It recovers fast after short transients and slowly on
  sustained limiting, which gives less pumping and less low-frequency distortion. It can be turned off to use a fixed release time
  (1 ms – 1 s).
- **True-peak mode.** 8x oversampled detection also catches the peaks *between* samples
  (inter-sample peaks), the ones that cause distortion after MP3/AAC encoding or in a DAC. The output
  stays under the ceiling on an ITU-R BS.1770 true-peak meter, so you can use it for streaming, broadcast and video
  delivery specs such as -1 dBTP.
- **Stereo link (0–100 %).** At 100 % the stereo image stays stable. Lower values let each channel be limited
  more independently.
- **Dither and noise shaping.** Quantize to 24, 20 or 16 bit with TPDF dither and three noise-shaping
  curves (Moderate, Normal, Ultra), for the final 16-bit CD master or a fixed-point export.
- **Metering.** You get an analog attenuation meter, a 3-second history display (output level and gain reduction),
  input/output LED meters, and a loudness section (short-term and integrated LUFS, BS.1770 gating, plus output
  true-peak hold).
- **14 factory presets**, from transparent mastering to club, broadcast (EBU R128), podcast and video dialogue.
- **Constant, reported latency.** Latency is 1.81 ms at 48 kHz. It never changes with the settings, so delay
  compensation stays locked in every host. Bypass keeps the same latency, so toggling it never shifts audio in time.
- **Light on CPU.** About 2 % of one core at 44.1 kHz stereo with true peak and dither on.
- **Fast, smooth interface.** All static graphics are rendered once and cached, and meters repaint only
  their own small area when the value visibly changes. The window is resizable (60 – 200 %) and stays sharp on
  Retina / HiDPI screens.

## Controls

| Control | What it does |
|---|---|
| **THRESHOLD** (0 to -30 dB) | Gain into the limiter. Turning the dial clockwise lowers the threshold and makes the track louder. |
| **OUT CEILING** (0 to -30 dB) | Highest output peak. The dial has fine resolution between -3 and 0 dB. |
| **RELEASE** (1 ms – 1 s) | Recovery time. With **AUTO** on, it sets the base of the adaptive release. |
| **AUTO** | Program-adaptive release (recommended for full mixes). |
| **TRUE PEAK** | Inter-sample-peak safe detection (adds a 0.1 dB safety margin). |
| **STEREO LINK** | 100 % = same gain on both channels. Lower = more independent limiting per channel. |
| **QUANTIZE** OFF / 24 / 20 / 16 | Output word length with dither (OFF keeps the full floating-point output). |
| **NOISE SHAPING** MOD / NORM / ULTRA | Dither noise-shaping curve (active when QUANTIZE is not OFF). |
| **BYPASS** | Bypass with a click-free crossfade. The latency is kept. |
| Loudness read-outs | Click **INTEGRATED** or **TRUE PEAK** to reset them. |

Tips: hold **Shift** while dragging a knob for fine steps. Double-click a knob to reset it, and use the
mouse wheel for small changes. Click the preset display to open the preset list.

## Download and installation

Get the latest version from the [**Releases**](https://github.com/djfabiobachata/Alpha-XLim/releases/latest) page.

### macOS: `AlphaXLim-x.y.z-macOS.pkg`

1. Double-click the `.pkg`. macOS may say it cannot verify the developer, because the installer is not notarized.
   Click **Done**, then open **System Settings → Privacy & Security** and click **Open Anyway** next to the
   Alpha XLim message.
2. Follow the installer. It puts the **Audio Unit** in `/Library/Audio/Plug-Ins/Components` and the
   **VST3** in `/Library/Audio/Plug-Ins/VST3`.
3. Restart your DAW or video editor.

The `.zip` contains the bare bundles for manual installation. If you copy them yourself, run
`xattr -cr "/Library/Audio/Plug-Ins/VST3/Alpha XLim.vst3"` (and the same for the `.component`) once,
so macOS does not block the downloaded files.

### Windows: `AlphaXLim-x.y.z-Windows-Setup.exe`

Run the installer. It installs `Alpha XLim.vst3` in `C:\Program Files\Common Files\VST3`.
If Windows SmartScreen appears, click **More info → Run anyway**. You can also copy the
`.vst3` folder from the `.zip` there yourself, or run `install-windows.bat` from the zip as administrator.

### Where to find it

| Host | Format | Where |
|---|---|---|
| FL Studio | VST3 | *Options → Manage plugins → Find more plugins*, then a Mixer insert slot → *Alpha Audio → Alpha XLim* |
| Ableton Live | VST3 / AU | *Preferences → Plug-ins → Rescan*, then *Plug-ins → Alpha Audio* |
| Logic Pro / GarageBand | AU | *Audio FX → Audio Units → Alpha Audio → Alpha XLim* |
| Cubase / Nuendo, Studio One, Reaper, Bitwig | VST3 | Insert slot → *Alpha Audio → Alpha XLim* (rescan if needed) |
| Final Cut Pro | AU | *Effects browser → Audio → Alpha Audio* |
| Adobe Premiere Pro / Audition | VST3 / AU | *Preferences → Audio → Audio Plug-in Manager → Scan for Plug-ins*, then *Effects → Audio Effects* |
| DaVinci Resolve (Fairlight / Edit) | VST3 / AU | *Preferences → Audio Plugins* (enable it), then *Effects → Audio FX* |

Use it as the **last plug-in** on the master bus or on a dialogue/music bus. In video editors, put it on the
mix/master track for the final delivery level.

## Recommended settings

| Delivery | Ceiling | True peak | Notes |
|---|---|---|---|
| Streaming (Spotify, Apple Music, YouTube) | -1.0 dB | ON | Set the threshold by ear, and check short-term / integrated LUFS. |
| Broadcast (EBU R128 / ATSC A/85) | -1.0 dB (EBU) / -2.0 dB (ATSC) | ON | Reach the loudness target with level automation and use the limiter as a safety net. |
| CD master | -0.3 dB | ON | Set QUANTIZE to 16 with ULTRA shaping, as the very last step. |
| Mix bus / stems | -0.5 dB | optional | Use a gentle threshold (-1 to -3 dB). |

## Technical specifications

| | |
|---|---|
| Formats | VST3 (macOS, Windows), Audio Unit (macOS) |
| Platforms | macOS 10.15 or later (Universal: Apple Silicon + Intel), Windows 10/11 x64 |
| Channels | mono, stereo, and up to 8 channels (surround buses in video editors), all linked |
| Sample rates | any (44.1 – 192 kHz and beyond) |
| Look-ahead | 1.5 ms |
| Latency | 1.5 ms + 16 samples (87 samples at 48 kHz), constant and reported to the host |
| Detection | sample peak, or 8x oversampled true peak (Kaiser windowed sinc, 32 taps per phase) |
| Dither | TPDF ±1 LSB, error-feedback noise shaping (1st, 3rd, 9th order) |
| Loudness | ITU-R BS.1770 K-weighting: momentary, short-term, gated integrated |
| Processing | 32-bit float internally, 64-bit hosts are supported |

## Building from source

Requirements: CMake 3.22+ and a C++17 compiler (Xcode 14+ on macOS, Visual Studio 2022 on Windows).
JUCE 8 is downloaded automatically.

```bash
# macOS (universal binary)
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --target AlphaXLim_VST3 AlphaXLim_AU

# Windows
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target AlphaXLim_VST3
```

Plug-ins are written to `build/AlphaXLim_artefacts/Release/`.

Tests and tools:

- `xlim_engine_tests` checks the DSP engine: brickwall accuracy, true peak against a BS.1770 meter,
  latency, bypass, block-size independence, dither, loudness and CPU load.
- `xlim_snapshot` (configure with `-DXLIM_BUILD_SNAPSHOT=ON`) renders the editor to a PNG with live
  meters. With `--paintbench` it also measures how long the editor takes to repaint.

## Releases

Every push to `main` is built and tested on GitHub Actions. Each build runs the engine tests, the UI paint
benchmark, `auval` and `pluginval` (strictness 5). If they all pass, the workflow publishes (or refreshes) the release
for the version in `CMakeLists.txt` (`project (AlphaXLim VERSION x.y.z)`). To publish a new version, raise that
number and update `docs/RELEASE_NOTES.md`.

## Third-party components

See [THIRD_PARTY.md](THIRD_PARTY.md).
