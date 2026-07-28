# Asset compatibility

The DLL does not redistribute the original mod's ESP, scripts, MCM, meshes, or
textures. Those assets remain a runtime dependency.

## Required gameplay forms

The following EditorIDs must resolve with the types used by the DLL:

```text
_SOL_ExplosionsFL                 FormList
_SOL_ChainableExplosionsFL        FormList
_SOL_MarkerBox                    Misc
_SOL_OilPool                      Activator
_SOL_BlameSpell                   Spell
_SOL_SilverDmgSpell               Spell
_SOL_HeartSpell                   Spell
Gold001                           Misc
_SOL_ImpulseSm                    Explosion
_SOL_ImpulseTiny                  Explosion
```

`_SOL_ExplosionsFL` must contain explosion forms at indices 0–22. Soul-gem
handling specifically requires filled and empty soul-gem explosions at indices
16 and 17. `_SOL_ChainableExplosionsFL` must contain explosion forms at indices
0, 1, 8, and 9.

The DLL validates these requirements at data load. A missing or mistyped form
is logged and gameplay event processing remains disabled.

## Required MCM contract

The companion asset package must provide the seven globals and Papyrus mapping
listed in the README. In particular, confirm that the shipped ESP intentionally
uses the historical EditorID `_SOL_breakingDispelsInvis`.

Do not describe a package as MCM-ready until its ESP and `_SOL_NativeScript`
have been inspected together and the index mapping 1–7 has been exercised in
game.
