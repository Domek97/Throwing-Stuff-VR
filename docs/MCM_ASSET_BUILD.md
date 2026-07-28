# MCM asset build

PR2 includes a full replacement `Data/ThrowStuff.esp`, the `_SOL_MCM` and
`_SOL_NativeScript` sources, and optimized PEX files.

## Plugin

The deterministic builder is pinned to Mutagen in
`tools/BuildMcmPlugin/BuildMcmPlugin.csproj`. Supply the February 2025 VR port
plugin as the input:

```powershell
dotnet run --project tools/BuildMcmPlugin/BuildMcmPlugin.csproj -c Release -- `
  "path/to/VR-port/ThrowStuff.esp" `
  "Data/ThrowStuff.esp"
```

The expected input SHA-256 is:

```text
f5f637fae9549f45eedb6f43bb4c96f3b99b72b9d8aa8dad512816f5a72affd0
```

The builder refuses to add a second copy if any reserved MCM EditorID already
exists.

Verify that every original record identity was retained and exactly eight MCM
records were added:

```powershell
dotnet run --project tools/BuildMcmPlugin/BuildMcmPlugin.csproj -c Release -- `
  --verify "path/to/VR-port/ThrowStuff.esp" "Data/ThrowStuff.esp"
```

## Papyrus

Use Bethesda's Skyrim Special Edition Papyrus compiler with:

- complete Skyrim source headers;
- SKSEVR source headers;
- SkyUI source headers;
- `tools/PapyrusHeaders/TESV_Papyrus_Flags.flg`.

`tools/Build-Papyrus.ps1` produces debugging and optimized variants under
`build/papyrus`, then copies the optimized PEX files into `Data/Scripts`.

The local validation build used:

- SkyUI source commit `835428728e2305865e220fdfc99d791434955eb1`;
- Skyrim source-header reference commit
  `4ba71332b4851985240f582a76017216a3bd452f`;
- the installed SKSEVR 2.0.12 source headers.

The generated PEX files must be distributed with the PSC sources so the
property and native index contracts remain reviewable.
