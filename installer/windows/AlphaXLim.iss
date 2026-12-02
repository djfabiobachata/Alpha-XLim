; Alpha XLim - Windows installer (Inno Setup 6)
#ifndef Version
  #define Version "1.0.0"
#endif

[Setup]
AppId={{14479EFB-C411-4A77-8099-06E2EB302AD7}
AppName=Alpha XLim
AppVersion={#Version}
AppVerName=Alpha XLim {#Version}
AppPublisher=Alpha Audio
AppPublisherURL=https://github.com/djfabiobachata/Alpha-XLim
DefaultDirName={autopf}\Alpha XLim
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputDir={#OutDir}
OutputBaseFilename=AlphaXLim-{#Version}-Windows-Setup
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin
UninstallDisplayName=Alpha XLim {#Version}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#Stage}\VST3\Alpha XLim.vst3\*"; DestDir: "{commoncf64}\VST3\Alpha XLim.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Stage}\INSTALL.md"; DestDir: "{app}"; Flags: ignoreversion

[Messages]
FinishedLabel=Alpha XLim has been installed in C:\Program Files\Common Files\VST3. Rescan your plug-ins in your DAW or video editor (in FL Studio: Options > Manage plugins > Find more plugins).
