# Bedrock DX12 Unlocker (`dxgi.dll`)

A lightweight `dxgi.dll` proxy for **Minecraft: Bedrock Edition (GDK, Windows x64)** that lets Direct3D 12-capable Intel integrated GPUs (such as Intel HD Graphics 520) run in **Direct3D 12** mode instead of being locked to Direct3D 11.

Tested with **Flarial Client (New World Renderer / NWR)** on Minecraft Bedrock 1.26.x.

## Why this works
Some older Intel iGPUs (e.g. Skylake / Intel HD 520) fully support Direct3D 12 Feature Level 12_1, Shader Model 6.5, and Resource Binding Tier 3 in hardware, but Minecraft's RenderDragon engine reads `DXGI_ADAPTER_DESC` / `DXGI_ADAPTER_DESC1` at startup and falls back to Direct3D 11 without ever calling `D3D12CreateDevice`.

This proxy forwards all `dxgi.dll` exports to `C:\Windows\System32\dxgi.dll` and temporarily spoofs the reported `VendorId` / `DeviceId` / `DedicatedVideoMemory` on Intel adapters (`0x8086`) when `d3d11.dll` is not loaded, allowing RenderDragon to initialize Direct3D 12.

## Installation
1. Find your Minecraft Bedrock (GDK) install folder in PowerShell:
   ```powershell
   & "$env:SystemRoot\explorer.exe" "$((Get-AppxPackage "Microsoft.MinecraftUWP").InstallLocation)"
   ```
2. Place `dxgi.dll` directly in that folder (next to `Minecraft.Windows.exe`).
3. Launch Minecraft.
   - If you're using **Flarial New World Renderer (NWR)**, set **Settings → Video → Graphics Mode** to **Fancy** (NWR hooks the classic D3D12 graph, not Vibrant Visuals).

To **uninstall**, simply delete or rename `dxgi.dll` in that folder.

> **Note:** After a Minecraft update, the `WindowsApps\Microsoft.MinecraftUWP_*` folder path changes, so you'll need to copy `dxgi.dll` into the new folder.

## Building from Source
Requires Visual Studio with **Desktop development with C++** (MSVC x64 + `ml64`).

Run `build.bat` from this directory:
```bat
build.bat
```
This outputs `dxgi.dll`.

## Requirements & Disclaimer
- Your GPU and graphics driver must actually support **Direct3D 12 (Feature Level 12_0+)** — this does not add D3D12 support to hardware that lacks it.
- Update your Intel graphics driver if D3D12 fails to initialize.
- Use at your own risk.
