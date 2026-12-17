# Arsiix Dynamic Q1 (VST3)

EQ dinamis 6 band untuk FL Studio (dan DAW VST3 lain). UI mengikuti desain Arsiix Dynamic Q1.

## Fitur
- 6 band: Bell, Low/High shelf, Low/High cut (12-96 dB/oct), Notch
- Dynamic EQ per band (Downward/Upward, threshold, range, attack, release), detektor internal/external sidechain, Listen, Solo
- Biquad presisi double, koefisien dihaluskan (tanpa zipper noise), pengaman NaN/Inf
- Oversampling 1x/2x/4x dengan kompensasi latency, Mix, Output gain, Auto gain
- Analyzer spektrum Pre/Post, meter output, A/B, Undo/Redo, preset bawaan, UI bisa di-resize

## Build di Windows (cara termudah: GitHub Actions)
1. Upload folder ini ke repo GitHub, push.
2. Tab **Actions** -> workflow "Build VST3 (Windows)" -> unduh artifact `Arsiix-Dynamic-Q1-Windows`.
3. Jalankan `Arsiix-Dynamic-Q1-Setup.exe` (otomatis memasang `Arsiix Dynamic Q1.vst3` ke `C:\Program Files\Common Files\VST3\`), atau salin folder `Arsiix Dynamic Q1.vst3` secara manual ke folder tersebut.

## Build lokal
Butuh Visual Studio 2022 (Desktop C++), CMake, dan Inno Setup 6 (opsional, untuk membuat `.exe` installer):

    .\build_installer.ps1

Atau manual via CMake:

    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release --target DynamicQ1_VST3

Hasil:
- `dist/Arsiix-Dynamic-Q1-Setup.exe` (installer Windows)
- `build/DynamicQ1_artefacts/Release/VST3/Arsiix Dynamic Q1.vst3`

## Di FL Studio
Options -> Manage plugins -> Find installed plugins. Plugin muncul di kategori Fx. Untuk sidechain eksternal, rutekan sinyal ke input sidechain plugin lewat mixer, lalu set Source = External.
