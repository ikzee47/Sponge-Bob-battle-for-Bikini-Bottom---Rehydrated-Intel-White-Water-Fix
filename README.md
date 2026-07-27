SpongeBob Intel Water Fix

An unofficial compatibility fix for solid-white water in **SpongeBob
SquarePants: Battle for Bikini Bottom – Rehydrated** on Intel GPUs.

The game uses a broken rendering path when this older Unreal Engine build sees
Intel's GPU vendor ID. This fix reports a neutral vendor ID to the game while
the real Intel GPU and driver still create the Direct3D 11 device and perform
all rendering.

Tested successfully on an Intel Arc B580. Other Intel GPUs may also benefit,
but have not yet been confirmed.

## Installation

1. Download `SpongeBob-Intel-Water-Fix-v1.0.0.zip` from GitHub Releases.
2. Close the game.
3. Open the game's installation directory and go to:

   `Pineapple\Binaries\Win64`

4. Copy these three files beside `Pineapple-Win64-Shipping.exe`:

   - `d3d11.dll`
   - `dxgi.dll`
   - `intel_water_fix.dll`

5. Launch the game normally through Steam.

## Uninstalling

Close the game and delete the same three files from
`Pineapple\Binaries\Win64`.

## Features

- Fixes water appearing completely white on affected Intel GPUs.
- Does not modify the game executable, saves, assets, or shaders.
- Keeps the real Intel adapter, device ID, LUID, memory information, and D3D11
  device.
- Changes only the vendor ID reported to the game's adapter-selection code.
- Contains no capture, replay, hotkey, telemetry, network, or image-processing
  functionality.
- Has effectively no per-frame performance cost.

## Requirements and conflicts

- Windows 10 or Windows 11, 64-bit.
- The DirectX 11 Windows version of Battle for Bikini Bottom – Rehydrated.
- An Intel GPU affected by the white-water rendering bug.
- No other local `d3d11.dll` or `dxgi.dll` wrapper in the game folder.

This will normally conflict with ReShade, Special K, or another mod that uses
the same proxy DLL filenames. Do not overwrite somebody else's DLLs. Back up
or remove the other wrapper first.

## How it works

Intel's PCI vendor ID is `0x8086`. The fix wraps the DXGI factory and adapter
description calls made during startup. When an Intel adapter is encountered,
the game-facing description reports vendor ID `0x0000`. All other adapter
fields are preserved. Before Direct3D creates the device, the wrapper passes
the real Intel adapter back to the Windows D3D11 runtime.

The included smoke test confirms both sides independently: the game-facing
adapter is neutral while the actual D3D11 device remains Intel.

## Building from source

Requirements:

- Visual Studio 2022 with Desktop development with C++
- CMake 3.24 or newer
- A 64-bit Windows build environment

From a Visual Studio developer terminal:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

The three mod DLLs will be in `build\bin\Release`.

To run the focused adapter/device test:

```powershell
.\build\smoke\Release\intel_water_fix_smoke.exe
```

## Disclaimer

This is an unofficial community workaround. It is not affiliated with or
endorsed by Purple Lamp, THQ Nordic, Nickelodeon, Intel, or Microsoft.

## License

Source code is available under the [MIT License](LICENSE).
