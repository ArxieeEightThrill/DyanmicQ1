$ErrorActionPreference = "Stop"

Write-Host "Configuring CMake..."
cmake -B build -G "Visual Studio 17 2022" -A x64

Write-Host "Building DynamicQ1_VST3 (Release)..."
cmake --build build --config Release --target DynamicQ1_VST3 --parallel

Write-Host "Packaging VST3..."
New-Item -ItemType Directory -Force dist | Out-Null
$vst3Dest = Join-Path "dist" "Arsiix Dynamic Q1.vst3"
if (Test-Path $vst3Dest) { Remove-Item -Recurse -Force $vst3Dest }
Copy-Item -Recurse "build/DynamicQ1_artefacts/Release/VST3/Arsiix Dynamic Q1.vst3" "dist/"

$iscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (Test-Path $iscc) {
    Write-Host "Building installer .exe with Inno Setup..."
    & $iscc installer/ArsiixDynamicQ1.iss
    Write-Host "Done! Output in dist\Arsiix-Dynamic-Q1-Setup.exe"
} else {
    Write-Warning "Inno Setup 6 not found at '$iscc'. VST3 is ready at '$vst3Dest'."
}
