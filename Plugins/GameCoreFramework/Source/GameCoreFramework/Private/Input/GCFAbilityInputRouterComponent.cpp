// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input/GCFAbilityInputRouterComponent.h"
#include "GCFShared.h"
#include "Common/GCFBitmaskUtils.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystem/GCFAbilitySystemComponent.h"
#include "System/Binder/GCFPossessedPawnReadyStateBinder.h"
#include "System/Binder/GCFPlayerReadyStateBinder.h"
#include "Components/GameFrameworkComponentManager.h"
#include "AbilitySystem/GCFAbilitySystemFunctionLibrary.h" 
#include "Misc/EnumClassFlags.h"
#include "System/GCFDebugFunctionLibrary.h"


UGCFAbilityInputRouterComponent::UGCFAbilityInputRouterComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	bWantsInitializeComponent = true;
}


void UGCFAbilityInputRouterComponent::InitializeComponent()
{
	Super::InitializeComponent();

	if (AController* Controller = GetController<AController>()) {
		// Only active for Local Players (Input Source)
		if (!Controller->IsLocalController()) {
			Deactivate();
			return;
		}

		if (UGameFrameworkComponentManager* GFCM = UGameFrameworkComponentManager::GetForActor(GetOwner())) {
			// Observe the possessed pawn's readiness to update the "Body" ASC reference.
			// Also resolves a pawn that was already possessed before this component initialized.
			BinderList.Emplace(FGCFPossessedPawnReadyStateBinder::CreateBinder(
				GFCM, Controller, FGCFOnPawnReadyStateChangedNative::FDelegate::CreateUObject(this, &ThisClass::HandlePossessedPawnReadyStateChanged)));

			// Observe Player Readiness to update the "Soul" ASC reference
			BinderList.Emplace(FGCFPlayerReadyStateBinder::CreateBinder(
				GFCM, Controller, FGCFOnPlayerReadyStateChangedNative::FDelegate::CreateUObject(this, &ThisClass::HandlePlayerReadyStateChanged)));
		}
	}
}


void UGCFAbilityInputRouterComponent::BeginPlay()
{
	Super::BeginPlay();
}


void UGCFAbilityInputRouterComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	BinderList.Empty();
	Super::EndPlay(EndPlayReason);
}


void UGCFAbilityInputRouterComponent::HandlePossessedPawnReadyStateChanged(const FGCFPawnReadyStateSnapshot& Snapshot)
{
	// Possessed: this controller owns the pawn. Ability: the pawn's ASC has been initialized.
	// Evaluated statelessly on every notification: on a pawn swap the old pawn reports losing 'Possessed'
	// (reset) before the new pawn's binding reports its own state (set once ready).
	static const EGCFPawnReadyState Required = EGCFPawnReadyState::Possessed | EGCFPawnReadyState::Ability;
	if (GCF::Bitmask::AreFlagsSet(Snapshot.State, Required)) {
		CurrentPawnASC = UGCFAbilitySystemFunctionLibrary::GetAvatarAbilitySystemComponent<UGCFAbilitySystemComponent>(Snapshot.Pawn.Get());
	} else {
		CurrentPawnASC.Reset();
	}
}


void UGCFAbilityInputRouterComponent::HandlePlayerReadyStateChanged(const FGCFPlayerReadyStateSnapshot& Snapshot)
{
	static const EGCFPlayerReadyState Required = EGCFPlayerReadyState::GamePlay;
	if (GCF::Bitmask::HasFlagsChanged(CachedPlayerReadyState, Snapshot.State, Required)) {
		if (GCF::Bitmask::AreFlagsSet(Snapshot.State, Required)) {
			PlayerStateASC = UGCFAbilitySystemFunctionLibrary::GetPlayerStateAbilitySystemComponent<UGCFAbilitySystemComponent>(Snapshot.PlayerState.Get());
		}
	}
	CachedPlayerReadyState = Snapshot.State;
}


void UGCFAbilityInputRouterComponent::RouteInputTag(const FGameplayTag& InputTag, bool bPressed)
{
	// Determine the routing destination based on the tag namespace.
	const bool bIsPlayerTag = InputTag.MatchesTag(GCFGameplayTags::InputTag_Ability_Player);
	const bool bIsPawnTag = InputTag.MatchesTag(GCFGameplayTags::InputTag_Ability_Pawn);

	if (!bIsPlayerTag && !bIsPawnTag) {
		UE_LOG(LogGCFSystem, Warning, TEXT("GCFAbilityInputRouter: Invalid input tag [%s]. Expected %s.* or %s.*"), 
			*InputTag.ToString(), 
			*GCFGameplayTags::InputTag_Ability_Player.GetTag().ToString(), 
			*GCFGameplayTags::InputTag_Ability_Pawn.GetTag().ToString());
		return;
	}

	FGameplayEventData EventData;
	EventData.EventTag = InputTag;
	EventData.Instigator = GetOwner();
	EventData.Target = GetOwner();

	// Route to "Soul" (PlayerState)
	if (bIsPlayerTag && PlayerStateASC.Get()) {
		InjectInputToASC(PlayerStateASC.Get(), InputTag, bPressed);
	}

	// Route to "Body" (Pawn)
	if (bIsPawnTag && CurrentPawnASC.Get()) {
		InjectInputToASC(CurrentPawnASC.Get(), InputTag, bPressed);
	}
}


bool UGCFAbilityInputRouterComponent::HasMatchingAbility(UAbilitySystemComponent* ASC, const FGameplayTag& InputTag) const
{
	if (!ASC) {
		return false;
	}

	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities()) {
		if (Spec.GetDynamicSpecSourceTags().HasTag(InputTag)) {
			return true;
		}
	}
	return false;
}


void UGCFAbilityInputRouterComponent::InjectInputToASC(UGCFAbilitySystemComponent* ASC, const FGameplayTag& InputTag, bool bPressed) const
{
	if (!ASC) {
		return;
	}

	const bool bHasMatchingAbility = HasMatchingAbility(ASC, InputTag);
	if (bHasMatchingAbility) {
		if (bPressed) {
			ASC->AbilityInputTagPressed(InputTag);
		} else {
			ASC->AbilityInputTagReleased(InputTag);
		}
	}

	// Logging based on routing success
	if (bPressed) {
		if (bHasMatchingAbility) {
			UGCFDebugFunctionLibrary::SendLogMessage(this, EGCFDebugLogVerbosity::Success, FString::Printf(TEXT("%s: Routed to %s"), *InputTag.GetTagName().ToString(), *ASC->GetOwner()->GetName()));
		} else {
			UGCFDebugFunctionLibrary::SendLogMessage(this, EGCFDebugLogVerbosity::Error, TEXT("No Target (Ability Not Found)"));
		}
	}
}