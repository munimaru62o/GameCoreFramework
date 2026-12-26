// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

/**
 * Link test for GameCoreFramework and GCFVehicles classes that consumers may subclass in C++.
 *
 * [Purpose]
 * Derives from each GCF class in a separate module. If a class or one of its virtual functions is not
 * exported with the API macro of its module (e.g., GAMECOREFRAMEWORK_API), this module fails to link.
 *
 * [Notes]
 * - Only the Editor target detects missing exports. The Game target is monolithic, so everything links.
 * - This module is built but not listed in the .uproject, so it is never loaded and these classes are
 *   never registered with the engine.
 *
 * When adding a GCF class that consumers may subclass, add it to the list below.
 * Classes marked final and Blueprint function libraries are not covered.
 */

#include "AI/GCFAIController.h"
#include "AI/Tasks/GCFBTTask_ActivateAbilityByTag.h"
#include "AbilitySystem/Abilities/GCFGameplayAbility_Death.h"
#include "AbilitySystem/Abilities/GCFGameplayAbility_Possession.h"
#include "AbilitySystem/Abilities/GCFGameplayAbility_RequestRespawn.h"
#include "AbilitySystem/AttributeSet/GCFAttributeSet.h"
#include "AbilitySystem/AttributeSet/GCFCombatAttributeSet.h"
#include "AbilitySystem/AttributeSet/GCFHealthAttributeSet.h"
#include "AbilitySystem/Execution/GCFDamageExecution.h"
#include "AbilitySystem/Execution/GCFHealExecution.h"
#include "AbilitySystem/GCFAbilitySet.h"
#include "AbilitySystem/GCFAbilitySystemComponent.h"
#include "AbilitySystem/GCFAbilitySystemGlobals.h"
#include "AbilitySystem/GCFGameplayAbility.h"
#include "AbilitySystem/GCFGameplayCueManager.h"
#include "Actor/Avatar/GCFAvatarPawn.h"
#include "Actor/Avatar/GCFAvatarPawnWithAbilities.h"
#include "Actor/Character/GCFCharacter.h"
#include "Actor/Character/GCFCharacterWithAbilities.h"
#include "Actor/Corpse/DisposalPolicies/GCFCorpseDisposalPolicy_OnOwnerRespawn.h"
#include "Actor/Corpse/DisposalPolicies/GCFCorpseDisposalPolicy_Timer.h"
#include "Actor/Corpse/GCFCorpseDisposalPolicy.h"
#include "Actor/Corpse/GCFCorpseManagerComponent.h"
#include "Actor/Data/GCFPawnData.h"
#include "Actor/GCFHealthComponent.h"
#include "Actor/GCFPossessableComponent.h"
#include "Actor/Humanoid/GCFHumanoid.h"
#include "Actor/Humanoid/GCFHumanoidWithAbilities.h"
#include "Actor/Pawn/GCFPawn.h"
#include "Actor/Pawn/GCFPawnWithAbilities.h"
#include "Actor/Vehicle/GCFModularVehicle.h"
#include "Actor/Vehicle/GCFVehicleControlComponent.h"
#include "Actor/Vehicle/GCFWheeledVehiclePawn.h"
#include "Animation/GCFAvatarAnimInstance.h"
#include "Camera/GCFCameraComponent.h"
#include "Camera/GCFCameraControlComponent.h"
#include "Camera/GCFCameraModeStack.h"
#include "Camera/Mode/GCFCameraMode.h"
#include "Camera/Mode/GCFCameraMode_Orbit.h"
#include "Camera/Mode/GCFCameraMode_ThirdPerson.h"
#include "Experience/GCFExperienceManager.h"
#include "GameFeatures/GCFGameFeaturePolicy.h"
#include "GameFeatures/GameFeatureAction_WorldActionBase.h"
#include "Input/GCFInputComponent.h"
#include "Input/GCFInputConfig.h"
#include "Interaction/GCFGameplayAbilityTargetActor_Interaction.h"
#include "Interaction/GCFGameplayAbility_Interact.h"
#include "Interaction/GCFInteractionComponent.h"
#include "Interaction/GCFInteractionConfig.h"
#include "Interaction/Mode/GCFInteractionMode.h"
#include "Interaction/Mode/GCFInteractionMode_Proximity.h"
#include "Interaction/Mode/GCFInteractionMode_TopDown.h"
#include "Movement/GCFCharacterMovementComponent.h"
#include "Movement/GCFFloatingPawnMovement.h"
#include "Movement/GCFMovementConfig.h"
#include "Movement/Locomotion/GCFLocomotionActionComponent.h"
#include "Movement/Locomotion/GCFLocomotionDirectionComponent.h"
#include "Movement/Mover/GCFCharacterMoverComponent.h"
#include "Movement/Mover/GCFMoverComponent.h"
#include "Movement/Mover/Producer/GCFHumanoidInputProducer.h"
#include "Movement/Mover/Producer/GCFLocomotionInputProducer.h"
#include "Player/GCFLocalPlayer.h"
#include "Player/GCFPlayerController.h"
#include "Player/GCFPlayerSpawningManagerComponent.h"
#include "Player/GCFPlayerState.h"
#include "Player/GCFSettingsLocal.h"
#include "Player/GCFSettingsShared.h"
#include "System/Asset/GCFAssetManager.h"
#include "System/GCFDeveloperSettings.h"
#include "System/GCFGameData.h"
#include "System/GCFGameInstance.h"
#include "System/GCFGameMode.h"
#include "System/GCFGameSession.h"
#include "System/GCFGameState.h"
#include "System/GCFWorldSettings.h"
#include "UI/GCFActivatableWidget.h"
#include "UI/GCFGameViewportClient.h"
#include "UI/GCFHUD.h"
#include "UI/GCFHUDLayout.h"
#include "UI/GCFUIManagerSubsystem.h"

#include "GCFInheritanceLinkTest.generated.h"


// AI
UCLASS() class ALinkTest_GCFAIController : public AGCFAIController { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFBTTask_ActivateAbilityByTag : public UGCFBTTask_ActivateAbilityByTag { GENERATED_BODY() };


// AbilitySystem
UCLASS() class ULinkTest_GCFGameplayAbility_Death : public UGCFGameplayAbility_Death { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFGameplayAbility_Possession : public UGCFGameplayAbility_Possession { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFGameplayAbility_RequestRespawn : public UGCFGameplayAbility_RequestRespawn { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFAttributeSet : public UGCFAttributeSet { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFCombatAttributeSet : public UGCFCombatAttributeSet { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFHealthAttributeSet : public UGCFHealthAttributeSet { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFDamageExecution : public UGCFDamageExecution { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFHealExecution : public UGCFHealExecution { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFAbilitySet : public UGCFAbilitySet { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFAbilitySystemComponent : public UGCFAbilitySystemComponent { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFAbilitySystemGlobals : public UGCFAbilitySystemGlobals { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFGameplayAbility : public UGCFGameplayAbility { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFGameplayCueManager : public UGCFGameplayCueManager { GENERATED_BODY() };


// Actor
UCLASS() class ALinkTest_GCFAvatarPawn : public AGCFAvatarPawn { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFAvatarPawnWithAbilities : public AGCFAvatarPawnWithAbilities { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFCharacter : public AGCFCharacter { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFCharacterWithAbilities : public AGCFCharacterWithAbilities { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFCorpseDisposalPolicy_OnOwnerRespawn : public UGCFCorpseDisposalPolicy_OnOwnerRespawn { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFCorpseDisposalPolicy_Timer : public UGCFCorpseDisposalPolicy_Timer { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFCorpseDisposalPolicy : public UGCFCorpseDisposalPolicy { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFCorpseManagerComponent : public UGCFCorpseManagerComponent { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFPawnData : public UGCFPawnData { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFHealthComponent : public UGCFHealthComponent { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFPossessableComponent : public UGCFPossessableComponent { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFHumanoid : public AGCFHumanoid { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFHumanoidWithAbilities : public AGCFHumanoidWithAbilities { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFPawn : public AGCFPawn { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFPawnWithAbilities : public AGCFPawnWithAbilities { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFModularVehicle : public AGCFModularVehicle { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFVehicleControlComponent : public UGCFVehicleControlComponent { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFWheeledVehiclePawn : public AGCFWheeledVehiclePawn { GENERATED_BODY() };


// Animation
UCLASS() class ULinkTest_GCFAvatarAnimInstance : public UGCFAvatarAnimInstance { GENERATED_BODY() };


// Camera
UCLASS() class ULinkTest_GCFCameraComponent : public UGCFCameraComponent { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFCameraControlComponent : public UGCFCameraControlComponent { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFCameraModeStack : public UGCFCameraModeStack { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFCameraMode : public UGCFCameraMode { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFCameraMode_Orbit : public UGCFCameraMode_Orbit { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFCameraMode_ThirdPerson : public UGCFCameraMode_ThirdPerson { GENERATED_BODY() };


// Experience
UCLASS() class ULinkTest_GCFExperienceManager : public UGCFExperienceManager { GENERATED_BODY() };


// GameFeatures
UCLASS() class ULinkTest_GCFGameFeaturePolicy : public UGCFGameFeaturePolicy { GENERATED_BODY() };
UCLASS() class ULinkTest_GameFeatureAction_WorldActionBase : public UGameFeatureAction_WorldActionBase { GENERATED_BODY() };


// Input
UCLASS() class ULinkTest_GCFInputComponent : public UGCFInputComponent { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFInputConfig : public UGCFInputConfig { GENERATED_BODY() };


// Interaction
UCLASS() class ALinkTest_GCFGameplayAbilityTargetActor_Interaction : public AGCFGameplayAbilityTargetActor_Interaction { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFGameplayAbility_Interact : public UGCFGameplayAbility_Interact { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFInteractionComponent : public UGCFInteractionComponent { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFInteractionConfig : public UGCFInteractionConfig { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFInteractionMode : public UGCFInteractionMode { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFInteractionMode_Proximity : public UGCFInteractionMode_Proximity { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFInteractionMode_TopDown : public UGCFInteractionMode_TopDown { GENERATED_BODY() };


// Movement
UCLASS() class ULinkTest_GCFCharacterMovementComponent : public UGCFCharacterMovementComponent { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFFloatingPawnMovement : public UGCFFloatingPawnMovement { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFMovementConfig : public UGCFMovementConfig { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFLocomotionActionComponent : public UGCFLocomotionActionComponent { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFLocomotionDirectionComponent : public UGCFLocomotionDirectionComponent { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFCharacterMoverComponent : public UGCFCharacterMoverComponent { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFMoverComponent : public UGCFMoverComponent { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFHumanoidInputProducer : public UGCFHumanoidInputProducer { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFLocomotionInputProducer : public UGCFLocomotionInputProducer { GENERATED_BODY() };


// Player
UCLASS() class ULinkTest_GCFLocalPlayer : public UGCFLocalPlayer { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFPlayerController : public AGCFPlayerController { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFPlayerSpawningManagerComponent : public UGCFPlayerSpawningManagerComponent { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFPlayerState : public AGCFPlayerState { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFSettingsLocal : public UGCFSettingsLocal { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFSettingsShared : public UGCFSettingsShared { GENERATED_BODY() };


// System
UCLASS() class ULinkTest_GCFAssetManager : public UGCFAssetManager { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFDeveloperSettings : public UGCFDeveloperSettings { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFGameData : public UGCFGameData { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFGameInstance : public UGCFGameInstance { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFGameMode : public AGCFGameMode { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFGameSession : public AGCFGameSession { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFGameState : public AGCFGameState { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFWorldSettings : public AGCFWorldSettings { GENERATED_BODY() };


// UI
UCLASS() class ULinkTest_GCFActivatableWidget : public UGCFActivatableWidget { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFGameViewportClient : public UGCFGameViewportClient { GENERATED_BODY() };
UCLASS() class ALinkTest_GCFHUD : public AGCFHUD { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFHUDLayout : public UGCFHUDLayout { GENERATED_BODY() };
UCLASS() class ULinkTest_GCFUIManagerSubsystem : public UGCFUIManagerSubsystem { GENERATED_BODY() };
