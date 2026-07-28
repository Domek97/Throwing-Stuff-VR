# Asset compatibility

`Data/ThrowStuff.esp` is a full replacement for the February 2025 VR port
plugin. It retains that plugin's gameplay records and adds the MCM records
required by the 28 February native source. It is not a patch ESP.

The original mod remains a runtime dependency for meshes, textures, and
gameplay scripts not owned by this repository.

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

The repository-owned asset package provides the seven globals and Papyrus
mapping listed in the README. The shipped ESP intentionally uses the historical
EditorID `_SOL_breakingDispelsInvis`.

The `_SOL_MCMQuest` record is Start Game Enabled and Run Once. It attaches
`_SOL_MCM`, binds all seven globals, and uses a forced Player alias carrying
SkyUI's `SKI_PlayerLoadGameAlias` script. The global defaults are:

```text
_SOL_preventingHits            0
_SOL_onlyPlayerHits            1
_SOL_chainExplosions           1
_SOL_potionChainExplosions     0
_SOL_followersGetAngry         0
_SOL_breakingIsCrime           1
_SOL_breakingDispelsInvis      1
```

Do not describe a package as MCM-ready until its ESP and `_SOL_NativeScript`
have been inspected together and the index mapping 1–7 has been exercised in
game.
