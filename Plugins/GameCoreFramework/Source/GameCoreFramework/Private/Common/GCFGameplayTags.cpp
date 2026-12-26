// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.

#include "Common/GCFGameplayTags.h"

#include "Engine/EngineTypes.h"
#include "GameplayTagsManager.h"
#include "Common/GCFLogChannels.h"

namespace GCFGameplayTags
{
UE_DEFINE_GAMEPLAY_TAG_COMMENT(FeatureState_Initial, "FeatureState.Initial", "Event that fires on death");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(FeatureState_Ready, "FeatureState.Ready", "Event that fires on death");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(Gameplay_Movement_Stop, "Gameplay.Movement.Stop", "Movement stop");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayEvent_Dead, "Gameplay.Event.Dead", "Event that fires on death");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayEffect_DamageType_Basic, "GameplayEffect.DamageType.Basic", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayEffect_DamageType_Heal, "GameplayEffect.DamageType.Heal", "");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Death, "Status.Death", "Target has the death status.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Death_Dying, "Status.Death.Dying", "Target has begun the death process.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Death_Dead, "Status.Death.Dead", "Target has finished the death process.");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(InitState_Spawned, "InitState.Spawned", "1: Actor/component has initially spawned and can be extended");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(InitState_DataAvailable, "InitState.DataAvailable", "2: All required data has been loaded/replicated and is ready for initialization");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(InitState_DataInitialized, "InitState.DataInitialized", "3: The available data has been initialized for this actor/component, but it is not ready for full gameplay");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(InitState_GameplayReady, "InitState.GameplayReady", "4: The actor/component is fully ready for active gameplay");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_ActivateFail_IsDead, "Ability.ActivateFail.IsDead", "Ability failed to activate because its owner is dead.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_ActivateFail_Cooldown, "Ability.ActivateFail.Cooldown", "Ability failed to activate because it is on cool down.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_ActivateFail_Cost, "Ability.ActivateFail.Cost", "Ability failed to activate because it did not pass the cost checks.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_ActivateFail_TagsBlocked, "Ability.ActivateFail.TagsBlocked", "Ability failed to activate because tags are blocking it.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_ActivateFail_TagsMissing, "Ability.ActivateFail.TagsMissing", "Ability failed to activate because tags are missing.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_ActivateFail_Networking, "Ability.ActivateFail.Networking", "Ability failed to activate because it did not pass the network checks.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_ActivateFail_ActivationGroup, "Ability.ActivateFail.ActivationGroup", "Ability failed to activate because of its activation group.");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Behavior_SurvivesDeath, "Ability.Behavior.SurvivesDeath", "An ability with this type tag should not be canceled due to death.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Possession_Activate, "Ability.Possession.Activate", "An ability to activate possession.");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Move, "InputTag.Move", "Move input.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_MoveUp, "InputTag.MoveUp", "MoveUp input.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Look_Mouse, "InputTag.Look.Mouse", "Look (mouse) input.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Look_Stick, "InputTag.Look.Stick", "Look (stick) input.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_AutoRun, "InputTag.AutoRun", "Auto-run input.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Camera_Zoom, "InputTag.Camera.Zoom", "Camera Zoom input.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Interact, "InputTag.Interact", "Interact input.");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Crouch, "InputTag.Crouch", "Crouch input.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Jump, "InputTag.Jump", "Jump input.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Vehicle_HandBrake, "InputTag.Vehicle.HandBrake", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Vehicle_Light, "InputTag.Vehicle.Light", "");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Ability_Player, "InputTag.Ability.Player", "InputTag Ability Player Prefix.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Ability_Pawn, "InputTag.Ability.Pawn", "InputTag Ability Pawn Prefix.");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(Camera_Mode_TopDown, "Camera.Mode.TopDown", "Camera Mode TopDown");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Camera_Mode_ThirdPerson, "Camera.Mode.ThirdPerson", "Camera Mode ThirdPerson");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayEvent_Reset, "GameplayEvent.Reset", "Event that fires once a player reset is executed.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayEvent_RequestReset, "GameplayEvent.RequestReset", "Event to request a player's pawn to be instantly replaced with a new one at a valid spawn location.");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_DamageMultiplier, "SetByCaller.DamageMultiplier", "SetByCaller tag used by damage multiplier gameplay effects.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_HealMultiplier, "SetByCaller.HealMultiplier", "SetByCaller tag used by heal multiplier gameplay effects.");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cheat_GodMode, "Cheat.GodMode", "GodMode cheat is active on the owner.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cheat_UnlimitedHealth, "Cheat.UnlimitedHealth", "UnlimitedHealth cheat is active on the owner.");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Crouching, "Status.Crouching", "Target is crouching.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_AutoRunning, "Status.AutoRunning", "Target is auto-running.");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_JumpBlocked, "State.JumpBlocked", "Jump is blocking.");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_Layer_Game, "UI.Layer.Game", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_Layer_GameMenu, "UI.Layer.GameMenu", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_Layer_Modal, "UI.Layer.Modal", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_Layer_Menu, "UI.Layer.Menu", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_Action_Escape, "UI.Action.Escape", "");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(Message_Elimination, "Message.Elimination", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Message_RequestRespawn, "Message.RequestRespawn", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Message_PlayerRespawning, "Message.PlayerRespawning", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Message_CorpseCreated, "Message.CorpseCreated", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Message_Camera_ModeChange, "Message.Camera.ModeChange", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Message_PolicyChange_Cursor, "Message.PolicyChange.Cursor", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Message_PolicyChange_MovementRotation, "Message.PolicyChange.MovementRotation", "");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(Message_Debug_Log, "Message.Debug.Log", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Message_Debug_State, "Message.Debug.State", "");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Message_Debug_Input, "Message.Debug.Input", "");

//					  
// These are mapped to the movement modes inside GetMovementModeTagMap()
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Movement_Mode_Walking, "Movement.Mode.Walking", "Default Character movement tag");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Movement_Mode_NavWalking, "Movement.Mode.NavWalking", "Default Character movement tag");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Movement_Mode_Falling, "Movement.Mode.Falling", "Default Character movement tag");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Movement_Mode_Swimming, "Movement.Mode.Swimming", "Default Character movement tag");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Movement_Mode_Flying, "Movement.Mode.Flying", "Default Character movement tag");

// When extending Mws, you can create your own movement modes but you need to update GetCustomMovementModeTagMap()
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Movement_Mode_Custom, "Movement.Mode.Custom", "This is invalid and should be replaced with custom tags.  See MwsGameplayTags::CustomMovementModeTagMap.");

// Unreal Movement Modes
const TMap<uint8, FGameplayTag> MovementModeTagMap =
{
	{ MOVE_Walking, Movement_Mode_Walking },
	{ MOVE_NavWalking, Movement_Mode_NavWalking },
	{ MOVE_Falling, Movement_Mode_Falling },
	{ MOVE_Swimming, Movement_Mode_Swimming },
	{ MOVE_Flying, Movement_Mode_Flying },
	{ MOVE_Custom, Movement_Mode_Custom }
};

// Custom Movement Modes
const TMap<uint8, FGameplayTag> CustomMovementModeTagMap =
{
	// Fill these in with your custom modes
};

FGameplayTag FindTagByString(const FString& TagString, bool bMatchPartialString)
{
	const UGameplayTagsManager& Manager = UGameplayTagsManager::Get();
	FGameplayTag Tag = Manager.RequestGameplayTag(FName(*TagString), false);

	if (!Tag.IsValid() && bMatchPartialString) {
		FGameplayTagContainer AllTags;
		Manager.RequestAllGameplayTags(AllTags, true);

		for (const FGameplayTag& TestTag : AllTags) {
			if (TestTag.ToString().Contains(TagString)) {
				UE_LOG(LogGCFSystem, Display, TEXT("Could not find exact match for tag [%s] but found partial match on tag [%s]."), *TagString, *TestTag.ToString());
				Tag = TestTag;
				break;
			}
		}
	}

	return Tag;
}
}
