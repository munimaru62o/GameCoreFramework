// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Actor/GCFPossessableComponent.h"

#include "GCFShared.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/GCFAbilitySystemFunctionLibrary.h"
#include "GameFramework/Pawn.h"

UGCFPossessableComponent::UGCFPossessableComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UGCFPossessableComponent::HandleInteracted(AActor* Interactor)
{
	if (!bCanBePossessed || !Interactor) {
		return;
	}

	APawn* TargetPawn = Cast<APawn>(GetOwner());
	if (TargetPawn && TargetPawn->IsPlayerControlled()) {
		UE_LOG(LogGCFAbilitySystem, Log, TEXT("GCFPossessableComponent: %s is already player-controlled and cannot be possessed."), *GetNameSafe(TargetPawn));
		return;
	}

	UAbilitySystemComponent* InstigatorASC = UGCFAbilitySystemFunctionLibrary::GetPlayerStateAbilitySystemComponent(Interactor);
	if (!InstigatorASC) {
		return;
	}

	if (!RequiredInstigatorTags.IsEmpty() && !InstigatorASC->HasAllMatchingGameplayTags(RequiredInstigatorTags)) {
		UE_LOG(LogGCFAbilitySystem, Log, TEXT("GCFPossessableComponent: %s cannot possess %s (missing required tags)."), *GetNameSafe(Interactor), *GetNameSafe(GetOwner()));
		return;
	}

	FGameplayEventData Payload;
	Payload.EventTag = GCFGameplayTags::Ability_Possession_Activate;
	Payload.Instigator = Interactor;
	Payload.Target = GetOwner();

	InstigatorASC->HandleGameplayEvent(Payload.EventTag, &Payload);
}