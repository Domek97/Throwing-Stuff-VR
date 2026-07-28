# More Interactive Objects - Throwing Stuff VR

SKSE plugin porting Solus200's **More Interactive Objects - Throwing Stuff** to
Skyrim VR.

## Runtime requirements

- Skyrim VR 1.4.15
- SKSEVR 2.0.12
- VR Address Library for SKSEVR
- The original mod's meshes, textures, and legacy gameplay scripts

This project deliberately builds against the VR-only CommonLibSSE NG port. It
does not claim Skyrim SE or AE compatibility.

## Build requirements

- Windows 10 or 11
- Visual Studio 2022 with **Desktop development with C++** and the v143 toolset
- CMake 3.25 or newer
- Git
- vcpkg

The dependency revisions are pinned by `vcpkg-configuration.json`. Do not edit
headers under `vcpkg_installed`; a clean build must work without modifying
generated dependency files. The repository-owned triplet pins vcpkg and the
plugin to the same v143 compiler and static C runtime.

## Clean configure and build

Set `VCPKG_ROOT` to a normal vcpkg checkout, then run from a Developer
PowerShell:

```powershell
cmake --preset windows
cmake --build --preset debug
cmake --build --preset release
```

The artifacts are produced under:

```text
build/windows/Debug/ThrowingStuffVR.dll
build/windows/Debug/ThrowingStuffVR.pdb
build/windows/Release/ThrowingStuffVR.dll
build/windows/Release/ThrowingStuffVR.pdb
```

To prove reproducibility, delete `build/windows` and repeat all three commands.

## Optional deployment

Builds do not write into Skyrim or Mod Organizer by default. To deploy into a
separate test mod, configure with an explicit mod root:

```powershell
cmake --preset windows -DTHROWINGSTUFFVR_DEPLOY_ROOT="D:/path/to/MO2/mods/Throwing Stuff VR - Local Test"
```

The DLL and its matching PDB are then copied to `SKSE/Plugins` beneath that
root. Never point this option at the original mod when validating changes.

## Versioning

`project(... VERSION ...)` in `CMakeLists.txt` is the source of truth for the
SKSE plugin version. Keep the manifest's `version-string` synchronized when
changing it.

## Test installation

Package the Debug and Release builds as separate higher-priority MO2 mods. A
PR2 test package contains the native artifacts and replacement MCM assets:

```text
ThrowStuff.esp
Scripts/_SOL_MCM.pex
Scripts/_SOL_NativeScript.pex
Source/Scripts/_SOL_MCM.psc
Source/Scripts/_SOL_NativeScript.psc
SKSE/Plugins/ThrowingStuffVR.dll
SKSE/Plugins/ThrowingStuffVR.pdb
build-info.txt
```

Install it at higher priority than the original mod and the February 2025 VR
port. The original mod remains required for meshes, textures, and gameplay
scripts not owned by this repository. `ThrowStuff.esp` is a full replacement
plugin, not a patch ESP.

## MCM integration contract

The DLL reads the following `TESGlobal` EditorIDs after both new-game creation
and saved-game load:

```text
_SOL_preventingHits
_SOL_onlyPlayerHits
_SOL_chainExplosions
_SOL_potionChainExplosions
_SOL_followersGetAngry
_SOL_breakingIsCrime
_SOL_breakingDispelsInvis
```

`Data/ThrowStuff.esp`, `Data/Source/Scripts/_SOL_MCM.psc`, and the compiled PEX
files implement this contract. `_SOL_NativeScript.SetValue(index, value)` uses
indices 1–7 in the same order. Missing globals are logged by exact EditorID and
gameplay processing remains disabled. Invalid indices are ignored with a
warning.

See [`docs/ASSET_COMPATIBILITY.md`](docs/ASSET_COMPATIBILITY.md) for the
required ESP layout and [`docs/TESTING.md`](docs/TESTING.md) for the Skyrim VR
regression matrix.
