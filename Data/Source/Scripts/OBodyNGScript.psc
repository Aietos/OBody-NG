ScriptName OBodyNGScript extends Quest

bool Property ORefitEnabled auto
bool Property NippleSlidersORefitEnabled auto
bool Property NippleRandEnabled auto
bool Property GenitalRandEnabled auto
bool Property LegacyStorageUtilUsageEnabled auto

int Property PresetKey auto

Actor property PlayerRef auto


Event OnInit()
	PlayerRef = Game.GetPlayer()

    Quest OBodyMCMOldQuest = Game.GetFormFromFile(0x00001D69, "OBody.esp") as Quest

	if OBodyMCMOldQuest && OBodyMCMOldQuest.IsRunning()
        Console("Stopping old MCM quest....")
	 	OBodyMCMOldQuest.Stop()
	endif

	OnLoad()
EndEvent


Function OnLoad()
    Console("Game loaded...")
	PlayerRef = Game.GetPlayer()

	OBodyNative.SetORefit(ORefitEnabled)
	OBodyNative.SetNippleSlidersORefitEnabled(NippleSlidersORefitEnabled)
	OBodyNative.SetNippleRand(NippleRandEnabled)
	OBodyNative.SetGenitalRand(GenitalRandEnabled)
	OBodyNative.SetLegacyStorageUtilUsageEnabled(LegacyStorageUtilUsageEnabled)
	OBodyNative.UpdatePresetMenuKey(PresetKey)

	string currentDistributionKey = StorageUtil.GetStringValue(none, "obody_ng_distribution_key", missing = "obody_processed")

	Console("Current distribution key is " + currentDistributionKey)

	OBodyNative.SetDistributionKey(currentDistributionKey)

	OBodyNative.RegisterForOBodyEvent(self as Quest)
EndFunction


Event OnActorGenerated(Actor akActor, string presetName)
	; Dear mod authors,
	; This method of preset assignment storage has been obsoleted by OBody's native code.
	; Please use `OBodyNative.GetPresetAssignedToActor` and `OBodyNative.AssignPresetToActor`
	; instead of manipulating this key directly.
	; Thank you.

	if LegacyStorageUtilUsageEnabled
		string actorPresetKey = "obody_" + akActor.GetFormID() + "_preset"
		StorageUtil.SetStringValue(none, actorPresetKey, presetName)
	endif
EndEvent


; No longer used by the MCM (the OBody menu's "Re-roll all NPCs" replaces it), kept for the mods that call it
Function ResetDistribution()
	int distributionResetAmount = StorageUtil.GetIntValue(none, "obody_ng_distribution_reset_amount") + 1

	string newDistributionKey = "obody_processed" + distributionResetAmount

	StorageUtil.SetStringValue(none, "obody_ng_distribution_key", newDistributionKey)
	StorageUtil.SetIntValue(none, "obody_ng_distribution_reset_amount", distributionResetAmount)

	OBodyNative.SetDistributionKey(newDistributionKey)
EndFunction


Function Console(String In)
	MiscUtil.PrintConsole("OBody NG: " + In)
EndFunction
