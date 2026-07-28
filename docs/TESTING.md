# Testing

## Automated/local build checks

Run from a clean checkout:

```powershell
cmake --preset windows
cmake --build --preset debug
cmake --build --preset release
dotnet build tools/BuildMcmPlugin/BuildMcmPlugin.csproj -c Release
git diff --check
```

Delete `build/windows`, repeat the configure and both builds, and retain the
matching DLL/PDB pairs.

## Required Skyrim VR checks

Use separate higher-priority MO2 test mods for Debug and Release. Back up the
profile and saves first.

At minimum verify:

- Skyrim VR 1.4.15 and SKSEVR 2.0.12 load the plugin.
- WinDbg loads the PDB produced with the exact DLL under test.
- A hit event with source FormID zero logs raw source/target IDs in Debug and
  does not crash.
- A normal resolvable-source hit remains functional.
- Removing a required form/global logs its exact EditorID and disables gameplay
  processing without crashing.
- New games and existing saves load all seven MCM globals.
- The “Throwing Stuff VR” page appears in SkyUI MCM after registration.
- Resetting every toggle reproduces the documented INI-derived defaults.
- MCM changes for indices 1–7 affect behaviour immediately and an invalid index
  is ignored with a warning.
- `preventHits`, `onlyPlayerHits`, chain explosions, follower anger, crime, and
  invisibility behaviour match their settings.
- Null and non-actor causes do not crash.
- Empty, filled, reusable, and patched soul gems produce no more than one
  explosion/deletion across physical, spell, NPC, chain, and zero-source hits.
- Alcohol, blood potion, potion, poison, coin purse, elemental/oil/holy bombs,
  glass, white/black dust, soup, silver, heartstone, and chain paths behave as
  intended.
- A busy combat/chain scene does not create warning storms or unbounded pending
  event state.

Record failures and gameplay interpretation questions instead of changing
balance or semantics without review.
