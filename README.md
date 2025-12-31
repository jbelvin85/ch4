# SynthTube SDL2

Neon synthwave tube shooter with first-person and orbit views, jump obstacles, enemies, powerups, and audio-driven chart generation.

## Build

### Linux (system SDL2)
```bash
sudo apt-get install libsdl2-dev pkg-config
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j
```

### Windows (vcpkg)
```powershell
vcpkg install sdl2
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake -A x64
cmake --build . --config Release
```

## Run
```bash
./SynthTube --audio path/to/track.ogg --difficulty normal
./SynthTube --import-chart chart.json
```
Controls: Left/Right or A/D rotate, Up/W jump, Space shoot, V toggle view, Esc pause, R restart, M mute, +/- volume.

## Notes
- Audio formats: OGG (stb_vorbis) and WAV.
- Chart export/import uses JSON; generated chart is deterministic via audio fingerprint + seeded PRNG.

## Build script
- `build_all.sh` builds Linux (native) and Windows (via vcpkg toolchain) targets, then increments `build_number.txt` on success.
- Usage:
  - Linux: `./build_all.sh`
  - Windows build (from any platform with vcpkg): `WIN_TOOLCHAIN=<vcpkg>/scripts/buildsystems/vcpkg.cmake ./build_all.sh`
- Build outputs land in `build/linux` and `build/windows`; build number stored in `build_number.txt`.
- Windows batch helper: `build_windows.bat` (run in a VS or Developer shell with CMake in PATH). Set `WIN_TOOLCHAIN=<vcpkg>\scripts\buildsystems\vcpkg.cmake` before running to build and bump `build_number.txt`.
