# Builds dist\AlphaXLim-<version>-Windows-Setup.exe (Inno Setup) and dist\AlphaXLim-<version>-Windows.zip
param([string]$Version = "1.0.0")
$ErrorActionPreference = "Stop"

$out   = "build\AlphaXLim_artefacts\Release"
$stage = Join-Path (Get-Location) "dist\stage"
New-Item -ItemType Directory -Force -Path "$stage\VST3" | Out-Null

Copy-Item -Recurse -Force "$out\VST3\Alpha XLim.vst3" "$stage\VST3\"
Copy-Item -Force "docs\INSTALL.md" "$stage\INSTALL.md"
Copy-Item -Force "scripts\install-windows.bat" "$stage\install-windows.bat"

Compress-Archive -Force -Path "$stage\VST3\Alpha XLim.vst3", "$stage\INSTALL.md", "$stage\install-windows.bat" `
                 -DestinationPath "dist\AlphaXLim-$Version-Windows.zip"

$iscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (-not (Test-Path $iscc)) {
    choco install innosetup -y --no-progress | Out-Null
}
& $iscc "/DVersion=$Version" "/DStage=$stage" "/DOutDir=$((Resolve-Path dist).Path)" "installer\windows\AlphaXLim.iss"
if ($LASTEXITCODE -ne 0) { throw "Inno Setup failed" }
Remove-Item -Recurse -Force $stage
Get-ChildItem dist
