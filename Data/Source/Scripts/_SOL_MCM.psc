Scriptname _SOL_MCM extends SKI_ConfigBase

; These properties are bound to records in ThrowStuff.esp. The record defaults
; intentionally match the values previously shipped in ThrowingStuffVR.ini.
GlobalVariable Property _SOL_preventingHits Auto
GlobalVariable Property _SOL_onlyPlayerHits Auto
GlobalVariable Property _SOL_chainExplosions Auto
GlobalVariable Property _SOL_potionChainExplosions Auto
GlobalVariable Property _SOL_followersGetAngry Auto
GlobalVariable Property _SOL_breakingIsCrime Auto
GlobalVariable Property _SOL_breakingDispelsInvis Auto

Int _preventingHitsOID
Int _onlyPlayerHitsOID
Int _chainExplosionsOID
Int _potionChainExplosionsOID
Int _followersGetAngryOID
Int _breakingIsCrimeOID
Int _breakingDispelsInvisOID

Int Function GetVersion()
    Return 1
EndFunction

Event OnConfigInit()
    ModName = "Throwing Stuff VR"
    Pages = New String[1]
    Pages[0] = "Settings"

    ; The DLL also reads the globals when SKSE reports a new/load game. This
    ; initial sync covers a quest starting after the native plugin is ready.
    SyncNativeSettings()
EndEvent

Event OnVersionUpdate(Int newVersion)
    If newVersion >= 1
        ModName = "Throwing Stuff VR"
        Pages = New String[1]
        Pages[0] = "Settings"
        SyncNativeSettings()
    EndIf
EndEvent

Event OnConfigOpen()
    ; Reconcile the native state if another Papyrus script changed a global.
    SyncNativeSettings()
EndEvent

Event OnPageReset(String page)
    If page == ""
        LoadCustomContent("skyui/mcm_splash.dds", 0.0, 0.0)
        Return
    EndIf

    UnloadCustomContent()
    SetCursorFillMode(TOP_TO_BOTTOM)

    AddHeaderOption("Hit handling")
    _preventingHitsOID = AddToggleOption("Prevent physical hits", ReadSetting(_SOL_preventingHits))
    _onlyPlayerHitsOID = AddToggleOption("Only player-thrown hits", ReadSetting(_SOL_onlyPlayerHits))

    AddHeaderOption("Explosion chaining")
    _chainExplosionsOID = AddToggleOption("Chain explosions", ReadSetting(_SOL_chainExplosions))
    _potionChainExplosionsOID = AddToggleOption("Potions trigger chains", ReadSetting(_SOL_potionChainExplosions))

    AddHeaderOption("World reactions")
    _followersGetAngryOID = AddToggleOption("Followers react to hits", ReadSetting(_SOL_followersGetAngry))
    _breakingIsCrimeOID = AddToggleOption("Breaking objects is a crime", ReadSetting(_SOL_breakingIsCrime))
    _breakingDispelsInvisOID = AddToggleOption("Throwing dispels invisibility", ReadSetting(_SOL_breakingDispelsInvis))
EndEvent

Event OnOptionSelect(Int option)
    If option == _preventingHitsOID
        ToggleSetting(_SOL_preventingHits, 1, option)
    ElseIf option == _onlyPlayerHitsOID
        ToggleSetting(_SOL_onlyPlayerHits, 2, option)
    ElseIf option == _chainExplosionsOID
        ToggleSetting(_SOL_chainExplosions, 3, option)
    ElseIf option == _potionChainExplosionsOID
        ToggleSetting(_SOL_potionChainExplosions, 4, option)
    ElseIf option == _followersGetAngryOID
        ToggleSetting(_SOL_followersGetAngry, 5, option)
    ElseIf option == _breakingIsCrimeOID
        ToggleSetting(_SOL_breakingIsCrime, 6, option)
    ElseIf option == _breakingDispelsInvisOID
        ToggleSetting(_SOL_breakingDispelsInvis, 7, option)
    EndIf
EndEvent

Event OnOptionDefault(Int option)
    If option == _preventingHitsOID
        WriteSetting(_SOL_preventingHits, 1, False, option)
    ElseIf option == _onlyPlayerHitsOID
        WriteSetting(_SOL_onlyPlayerHits, 2, True, option)
    ElseIf option == _chainExplosionsOID
        WriteSetting(_SOL_chainExplosions, 3, True, option)
    ElseIf option == _potionChainExplosionsOID
        WriteSetting(_SOL_potionChainExplosions, 4, False, option)
    ElseIf option == _followersGetAngryOID
        WriteSetting(_SOL_followersGetAngry, 5, False, option)
    ElseIf option == _breakingIsCrimeOID
        WriteSetting(_SOL_breakingIsCrime, 6, True, option)
    ElseIf option == _breakingDispelsInvisOID
        WriteSetting(_SOL_breakingDispelsInvis, 7, True, option)
    EndIf
EndEvent

Event OnOptionHighlight(Int option)
    If option == _preventingHitsOID
        SetInfoText("Suppress the normal physical hit when a handled object is processed by Throwing Stuff.")
    ElseIf option == _onlyPlayerHitsOID
        SetInfoText("Only process hits caused by objects thrown by the player.")
    ElseIf option == _chainExplosionsOID
        SetInfoText("Allow breakable-object explosions to trigger other supported breakable objects.")
    ElseIf option == _potionChainExplosionsOID
        SetInfoText("Allow potion explosions to participate in explosion chains.")
    ElseIf option == _followersGetAngryOID
        SetInfoText("Allow followers to react when struck by a thrown object.")
    ElseIf option == _breakingIsCrimeOID
        SetInfoText("Treat breaking owned objects as a crime.")
    ElseIf option == _breakingDispelsInvisOID
        SetInfoText("Dispels invisibility when the player throws an object.")
    EndIf
EndEvent

Bool Function ReadSetting(GlobalVariable setting)
    Return setting.GetValueInt() != 0
EndFunction

Function ToggleSetting(GlobalVariable setting, Int nativeIndex, Int option)
    WriteSetting(setting, nativeIndex, !ReadSetting(setting), option)
EndFunction

Function WriteSetting(GlobalVariable setting, Int nativeIndex, Bool enabled, Int option)
    Int value = 0
    If enabled
        value = 1
    EndIf

    setting.SetValueInt(value)
    _SOL_NativeScript.SetValue(nativeIndex, value)
    SetToggleOptionValue(option, enabled)
EndFunction

Function SyncNativeSettings()
    _SOL_NativeScript.SetValue(1, _SOL_preventingHits.GetValueInt())
    _SOL_NativeScript.SetValue(2, _SOL_onlyPlayerHits.GetValueInt())
    _SOL_NativeScript.SetValue(3, _SOL_chainExplosions.GetValueInt())
    _SOL_NativeScript.SetValue(4, _SOL_potionChainExplosions.GetValueInt())
    _SOL_NativeScript.SetValue(5, _SOL_followersGetAngry.GetValueInt())
    _SOL_NativeScript.SetValue(6, _SOL_breakingIsCrime.GetValueInt())
    _SOL_NativeScript.SetValue(7, _SOL_breakingDispelsInvis.GetValueInt())
EndFunction
