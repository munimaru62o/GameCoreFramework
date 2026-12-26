// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Interaction/GCFGameplayAbilityTargetActor_Interaction.h"
#include "Interaction/GCFInteractionComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "GameFramework/PlayerController.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFGameplayAbilityTargetActor_Interaction)


AGCFGameplayAbilityTargetActor_Interaction::AGCFGameplayAbilityTargetActor_Interaction(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// The client decides the target and sends it; the server only validates it.
	ShouldProduceTargetDataOnServer = false;

	// Local-only helper actor; nothing to replicate or tick.
	bReplicates = false;
	PrimaryActorTick.bCanEverTick = false;
}


bool AGCFGameplayAbilityTargetActor_Interaction::IsConfirmTargetingAllowed()
{
	// Always allow confirmation. An empty focus is reported as empty TargetData,
	// so the ability (and the server) can end cleanly instead of waiting forever.
	return true;
}


void AGCFGameplayAbilityTargetActor_Interaction::ConfirmTargetingAndContinue()
{
	check(ShouldProduceTargetData());

	FGameplayAbilityTargetDataHandle Handle;
	if (AActor* FocusedTarget = ResolveFocusedTarget()) {
		Handle = UAbilitySystemBlueprintLibrary::AbilityTargetDataFromActor(FocusedTarget);
	}

	TargetDataReadyDelegate.Broadcast(Handle);
}


AActor* AGCFGameplayAbilityTargetActor_Interaction::ResolveFocusedTarget() const
{
	if (!PrimaryPC) {
		return nullptr;
	}

	if (const UGCFInteractionComponent* InteractComp = PrimaryPC->FindComponentByClass<UGCFInteractionComponent>()) {
		return InteractComp->GetFocusedTarget();
	}
	return nullptr;
}
