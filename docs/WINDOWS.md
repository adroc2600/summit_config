# Windows 11 x64

For a native build use [the Visual Studio instructions](../README.md). JUCE uses WinMM for MIDI. Only the Mac target creates temporary virtual ports. Run `Test.cmd 2026` or `Test.cmd 2022` in a desktop session for seven checks covering generator selection, inventory, research, core, capture, coverage and offline rendering.

## Check the running version

Exit any older instance before launching. For a portable release, extract the whole archive to a fresh folder, run **Summit Studio.exe** and check the version in the title bar and Settings. For a source checkout, **Launch.cmd 2026** checks for missing or older output and uses the Visual Studio 2026 toolchain when rebuilding. A forced build remains available through **Build.cmd 2026**.

## Selecting Visual Studio

The scripts use the requested year first. Without a year, the Developer Command Prompt sets the version. Otherwise the scripts query [vswhere](https://github.com/microsoft/vswhere/wiki/Find-VC) for installed x64 C++ tools. When both versions are installed, automatic discovery chooses 2026 with CMake 4.2 or later and 2022 with older supported CMake versions.

If the 2026 generator is missing, run `where cmake` and `cmake --version`. Install [CMake](https://cmake.org/download/) 4.2 or newer and put its bin directory first on PATH in that prompt. If the compiler is missing, check the C++ workload and Windows SDK in Visual Studio Installer. A specific year always requires its matching Visual Studio installation or Build Tools. If the scripts cannot detect your installation, try `Setup.cmd 2026` from the corresponding Developer Command Prompt.

## Reproduce the experimental Mac cross-build

Use the [LLVM-MinGW 20261215 release](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215) with the UCRT macOS universal toolchain. Run these commands at the project root on macOS.

```sh
set -e
./Setup.command
tool=llvm-mingw-20261215-ucrt-macos-universal
curl -fL "https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/$tool.tar.xz" -o ".deps/$tool.tar.xz"
echo "b4351e7d29b9b0a706802a29e9006b0c617e06608d8d781d521d463c783bf46c  .deps/$tool.tar.xz" | shasum -a 256 -c -
tar -xf ".deps/$tool.tar.xz" -C .deps
export PATH="$PWD/.deps/cmake-cli-3.31.8/bin:$PWD/.deps/$tool/bin:$PATH"
cmake -S . -B build-win -G "Unix Makefiles" -DCMAKE_TOOLCHAIN_FILE="$PWD/tools/windows-x64.cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build build-win --parallel 4
cmake --install build-win --prefix dist/Windows-x64 --component Summit
cmake -E chdir dist cmake -E tar cf "Summit Studio Windows x64.zip" --format=zip Windows-x64
```

Use an empty staging directory when switching toolchains. The cross-build statically links the compiler runtime and includes its LLVM license file. Review the JUCE and LLVM notices before redistributing.

JUCE 8.0.12 rejects MinGW by default. The [compatibility header](../tools/LLVMMinGW.h) selects the x64 data model for LLVM-MinGW, adapts DXGI smart pointer interface IDs and supplies missing [caret position](https://learn.microsoft.com/en-us/windows/win32/api/uiautomationcore/ne-uiautomationcore-caretposition) and [saturation](https://learn.microsoft.com/en-us/windows/win32/api/d2d1effects/ne-d2d1effects-d2d1_saturation_prop) constants. The cross-build also links Windows SDK libraries explicitly and embeds a per-monitor DPI manifest. This path is experimental and isolated from MSVC and macOS builds.

## Windows acceptance

1. Extract the ZIP into a local folder with spaces. Close the editor and run **Check.cmd**. Confirm the protocol and capture tests pass and inspect the generated panel images in the printed temporary folder.
2. Start **Summit Studio.exe**. Verify USB MIDI opens by default. Choose Offline simulator to close MIDI ports, try Panel only and Escape, resize and test at 100% and 150% scaling. Try exporting a simulated pair into a folder with non-ASCII characters.
3. Close other applications using the Summit ports. With output off, follow the [hardware checklist](../HARDWARE_TESTING.md). Record the Windows version, MIDI driver and endpoint names. A successful simulator test cannot establish real device behavior.
