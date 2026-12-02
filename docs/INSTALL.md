# Alpha XLim - installation

## macOS

**Installer (.pkg)**: double-click `AlphaXLim-x.y.z-macOS.pkg`. If macOS says it cannot verify the
developer, click **Done**, open **System Settings > Privacy & Security** and click **Open Anyway**.
The installer puts:

- the Audio Unit in `/Library/Audio/Plug-Ins/Components/Alpha XLim.component`
- the VST3 in `/Library/Audio/Plug-Ins/VST3/Alpha XLim.vst3`

**Manual (.zip)**: copy `Alpha XLim.component` and `Alpha XLim.vst3` to the folders above, then
open Terminal and run once:

    xattr -cr "/Library/Audio/Plug-Ins/Components/Alpha XLim.component"
    xattr -cr "/Library/Audio/Plug-Ins/VST3/Alpha XLim.vst3"

## Windows

Run `AlphaXLim-x.y.z-Windows-Setup.exe`, or copy the `Alpha XLim.vst3` folder to
`C:\Program Files\Common Files\VST3` (`install-windows.bat` does it for you: right click >
Run as administrator).

## After installing

Restart or rescan plug-ins in your host:

- FL Studio: Options > Manage plugins > Find more plugins
- Ableton Live: Preferences > Plug-ins > Rescan
- Logic Pro / Final Cut Pro: restart the application (Audio Units are validated automatically)
- Premiere Pro / Audition: Preferences > Audio > Audio Plug-in Manager > Scan for Plug-ins
- DaVinci Resolve: Preferences > Audio Plugins, then Fairlight / Edit > Effects > Audio FX

Alpha XLim appears under the manufacturer **Alpha Audio**.
