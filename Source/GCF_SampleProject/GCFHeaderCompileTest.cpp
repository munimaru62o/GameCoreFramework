// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

/**
 * Compile-only test for GameCoreFramework, GCFCombat, GCFInteraction, GCFMover and GCFVehicles public headers.
 *
 * [Purpose]
 * Includes every header under the Public folder of both modules from a separate (consumer) module.
 * This verifies that:
 * - All modules referenced from GCF public headers are exposed via the module's PublicDependencyModuleNames.
 * - Each public header is reachable and compiles outside its own module.
 *
 * This file contains no runtime code. When adding or removing a GCF public header, update the list below.
 */

// AI
#include "AI/GCFAIController.h"
#include "AI/Tasks/GCFBTTask_ActivateAbilityByTag.h"

// AbilitySystem
#include "AbilitySystem/Abilities/GCFGameplayAbility_CameraMode.h"
#include "AbilitySystem/Abilities/GCFGameplayAbility_Possession.h"
#include "AbilitySystem/AsyncActions/GCFAsyncAction_ListenAttributeChange.h"
#include "AbilitySystem/AsyncActions/GCFAsyncAction_ListenAttributeRatioChange.h"
#include "AbilitySystem/AttributeSet/GCFAttributeSet.h"
#include "AbilitySystem/GCFAbilitySet.h"
#include "AbilitySystem/GCFAbilitySourceInterface.h"
#include "AbilitySystem/GCFAbilitySystemComponent.h"
#include "AbilitySystem/GCFAbilitySystemFunctionLibrary.h"
#include "AbilitySystem/GCFAbilitySystemGlobals.h"
#include "AbilitySystem/GCFAbilityTagRelationshipMapping.h"
#include "AbilitySystem/GCFAbilityTypes.h"
#include "AbilitySystem/GCFGameplayAbility.h"
#include "AbilitySystem/GCFGameplayAbilitySystemTypes.h"
#include "AbilitySystem/GCFGameplayCueManager.h"
#include "AbilitySystem/GCFGameplayEffectContext.h"
#include "AbilitySystem/GCFGlobalAbilitySystem.h"

// Actor
#include "Actor/Character/GCFCharacter.h"
#include "Actor/Character/GCFCharacterWithAbilities.h"
#include "Actor/Data/GCFPawnData.h"
#include "Actor/Data/GCFPawnDataProvider.h"
#include "Actor/GCFActorFunctionLibrary.h"
#include "Actor/GCFDeathHandler.h"
#include "Actor/GCFPossessableComponent.h"
#include "Actor/GCFTeamAgentInterface.h"
#include "Actor/Pawn/GCFPawn.h"
#include "Actor/Pawn/GCFPawnWithAbilities.h"

// Animation

// Camera
#include "Camera/GCFCameraComponent.h"
#include "Camera/GCFCameraControlComponent.h"
#include "Camera/GCFCameraFunctionLibrary.h"
#include "Camera/GCFCameraModeRequest.h"
#include "Camera/GCFCameraModeStack.h"
#include "Camera/Mode/GCFCameraMode.h"
#include "Camera/Mode/GCFCameraMode_Orbit.h"
#include "Camera/Mode/GCFCameraMode_ThirdPerson.h"

// Common
#include "Common/GCFBitmaskUtils.h"
#include "Common/GCFContextUtils.h"
#include "Common/GCFDebugTypes.h"
#include "Common/GCFGameplayTags.h"
#include "Common/GCFLogChannels.h"
#include "Common/GCFMacros.h"
#include "Common/GCFNames.h"
#include "Common/GCFTypes.h"

// Experience
#include "Experience/GCFAsyncAction_ExperienceReady.h"
#include "Experience/GCFExperienceActionSet.h"
#include "Experience/GCFExperienceDefinition.h"
#include "Experience/GCFExperienceManager.h"
#include "Experience/GCFExperienceManagerComponent.h"
#include "Experience/GCFUserFacingExperienceDefinition.h"

// Module root
#include "GCFShared.h"
#include "GameCoreFrameworkModule.h"

// GameFeatures
#include "GameFeatures/GCFGameFeaturePolicy.h"
#include "GameFeatures/GameFeatureAction_AddAbilities.h"
#include "GameFeatures/GameFeatureAction_AddGameplayCuePath.h"
#include "GameFeatures/GameFeatureAction_AddInputBinding.h"
#include "GameFeatures/GameFeatureAction_AddInputContextMapping.h"
#include "GameFeatures/GameFeatureAction_AddWidget.h"
#include "GameFeatures/GameFeatureAction_SplitscreenConfig.h"
#include "GameFeatures/GameFeatureAction_WorldActionBase.h"

// Input
#include "Input/GCFAbilityInputRouterComponent.h"
#include "Input/GCFInputBindingManagerComponent.h"
#include "Input/GCFInputComponent.h"
#include "Input/GCFInputConfig.h"
#include "Input/GCFInputConfigProvider.h"
#include "Input/GCFInputContextComponent.h"
#include "Input/GCFInputFunctionLibrary.h"
#include "Input/GCFInputTypes.h"
#include "Input/GCFPawnInputBridgeComponent.h"
#include "Input/GCFPlayerInputBridgeComponent.h"

// Messages
#include "Messages/GCFGameplayMessages.h"
#include "Messages/GCFMessageTypes.h"
#include "Messages/GCFVerbMessage.h"
#include "Messages/GCFVerbMessageHelpers.h"
#include "Messages/GCFVerbMessageReplication.h"

// Movement
#include "Movement/GCFCharacterMovementComponent.h"
#include "Movement/GCFFloatingPawnMovement.h"
#include "Movement/GCFMovementConfig.h"
#include "Movement/GCFMovementConfigReceiver.h"
#include "Movement/GCFMovementFunctionLibrary.h"
#include "Movement/GCFMovementTypes.h"
#include "Movement/Locomotion/GCFLocomotionActionComponent.h"
#include "Movement/Locomotion/GCFLocomotionDirectionComponent.h"
#include "Movement/Locomotion/GCFLocomotionInputHandler.h"
#include "Movement/Locomotion/GCFLocomotionInputProvider.h"

// Player
#include "Player/GCFControllerPossessionComponent.h"
#include "Player/GCFPlayerController.h"
#include "Player/GCFPlayerSpawningManagerComponent.h"
#include "Player/GCFPlayerState.h"

// System
#include "System/Asset/GCFAssetManager.h"
#include "System/Asset/GCFAssetManagerStartupJob.h"
#include "System/Binder/GCFBooleanStateBinder.h"
#include "System/Binder/GCFContextBinder.h"
#include "System/Binder/GCFControllerPossessionBinder.h"
#include "System/Binder/GCFPawnControllerAssignedBinder.h"
#include "System/Binder/GCFPawnPossessionBinder.h"
#include "System/Binder/GCFPawnReadyStateBinder.h"
#include "System/Binder/GCFPlayerReadyStateBinder.h"
#include "System/Binder/GCFPossessedPawnReadyStateBinder.h"
#include "System/Composer/GCFGenericStateComposer.h"
#include "System/Composer/GCFStateComposer.h"
#include "System/GCFDebugFunctionLibrary.h"
#include "System/GCFDeveloperSettings.h"
#include "System/GCFGameData.h"
#include "System/GCFGameInstance.h"
#include "System/GCFGameMode.h"
#include "System/GCFGameSession.h"
#include "System/GCFGameState.h"
#include "System/GCFGameplayTagStack.h"
#include "System/GCFWorldSettings.h"
#include "System/Lifecycle/GCFGameFeatureFunctionLibrary.h"
#include "System/Lifecycle/GCFPawnExtensionComponent.h"
#include "System/Lifecycle/GCFPawnReadyStateComponent.h"
#include "System/Lifecycle/GCFPlayerExtensionComponent.h"
#include "System/Lifecycle/GCFPlayerReadyStateComponent.h"
#include "System/Lifecycle/GCFPossessionContextComponent.h"
#include "System/Lifecycle/GCFStateFunctionLibrary.h"
#include "System/Lifecycle/GCFStateTypes.h"
#include "System/Predicate/GCFExistPredicate.h"
#include "System/Predicate/GCFFeaturePredicate.h"
#include "System/Predicate/GCFGameplayTagPredicate.h"
#include "System/Predicate/GCFStatePredicate.h"

// UI
#include "UI/GCFActivatableWidget.h"
#include "UI/GCFGameViewportClient.h"
#include "UI/GCFHUD.h"
#include "UI/GCFHUDLayout.h"
#include "UI/GCFUIManagerSubsystem.h"

// GCFCombat
#include "AbilitySystem/Abilities/GCFGameplayAbility_Death.h"
#include "AbilitySystem/Abilities/GCFGameplayAbility_RequestRespawn.h"
#include "AbilitySystem/AttributeSet/GCFCombatAttributeSet.h"
#include "AbilitySystem/AttributeSet/GCFHealthAttributeSet.h"
#include "AbilitySystem/Execution/GCFDamageExecution.h"
#include "AbilitySystem/Execution/GCFHealExecution.h"
#include "Actor/Corpse/DisposalPolicies/GCFCorpseDisposalPolicy_OnOwnerRespawn.h"
#include "Actor/Corpse/DisposalPolicies/GCFCorpseDisposalPolicy_Timer.h"
#include "Actor/Corpse/GCFCorpseDisposalPolicy.h"
#include "Actor/Corpse/GCFCorpseManagerComponent.h"
#include "Actor/Corpse/GCFCorpseTypes.h"
#include "Actor/GCFHealthComponent.h"
#include "Common/GCFCombatGameplayTags.h"

// GCFInteraction
#include "Common/GCFInteractionChannels.h"
#include "Interaction/GCFGameplayAbility_Interact.h"
#include "Interaction/GCFGameplayAbilityTargetActor_Interaction.h"
#include "Interaction/GCFInteractable.h"
#include "Interaction/GCFInteractionComponent.h"
#include "Interaction/GCFInteractionConfig.h"
#include "Interaction/Mode/GCFInteractionMode.h"
#include "Interaction/Mode/GCFInteractionMode_Proximity.h"
#include "Interaction/Mode/GCFInteractionMode_TopDown.h"

// GCFMover
#include "Actor/Avatar/GCFAvatarPawn.h"
#include "Actor/Avatar/GCFAvatarPawnWithAbilities.h"
#include "Actor/Humanoid/GCFHumanoid.h"
#include "Actor/Humanoid/GCFHumanoidWithAbilities.h"
#include "Animation/GCFAvatarAnimInstance.h"
#include "Movement/Mover/GCFCharacterMoverComponent.h"
#include "Movement/Mover/GCFMoverComponent.h"
#include "Movement/Mover/Input/GCFHumanoidInputs.h"
#include "Movement/Mover/Input/GCFMoverInputsFunctionLibrary.h"
#include "Movement/Mover/Mode/GCFMovementMode_Disabled.h"
#include "Movement/Mover/Producer/GCFHumanoidInputProducer.h"
#include "Movement/Mover/Producer/GCFLocomotionInputProducer.h"

// GCFVehicles
#include "Actor/Vehicle/GCFModularVehicle.h"
#include "Actor/Vehicle/GCFVehicleControlComponent.h"
#include "Actor/Vehicle/GCFWheeledVehiclePawn.h"
#include "Common/GCFVehiclesGameplayTags.h"
