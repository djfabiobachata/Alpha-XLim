**Alpha XLim**: a look-ahead brickwall peak maximizer, VST3 + Audio Unit, for macOS (Apple Silicon + Intel) and Windows x64.

### Downloads
- **macOS**: `AlphaXLim-<version>-macOS.pkg` (installer: VST3 + AU) or `-macOS.zip` (bundles for manual install)
- **Windows**: `AlphaXLim-<version>-Windows-Setup.exe` (installer: VST3) or `-Windows.zip`

The macOS installer is not notarized. If macOS cannot verify it, click **Done**, then go to System Settings → Privacy & Security → **Open Anyway**.
On Windows, if SmartScreen appears, click **More info → Run anyway**.

After installing, rescan plug-ins in your DAW or video editor (FL Studio: Options → Manage plugins → Find more plugins). See the README for every host.

### 1.0.1
- Lighter interface: the history graph redraws at a steady 25 fps, the output true-peak read-out uses the
  BS.1770 meter filter (now it matches a standard true-peak meter exactly), less CPU in true-peak mode
- The history display stops redrawing when it only shows silence (transport stopped)

### 1.0.0
- Brickwall limiter with 1.5 ms look-ahead, Threshold + Out Ceiling workflow
- Program-adaptive auto release, or a fixed release from 1 ms to 1 s
- True-peak mode (8x oversampled detection, safe on BS.1770 true-peak meters)
- Stereo link, dither 24/20/16 bit with three noise-shaping curves
- Attenuation needle meter, 3-second history display, LED level meters, LUFS short-term / integrated, true-peak hold
- 14 factory presets (mastering, streaming, broadcast, video, podcast)
- Constant latency (1.81 ms at 48 kHz), click-free bypass, resizable HiDPI interface
