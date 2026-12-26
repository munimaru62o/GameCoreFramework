// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/Abilities/GCFGameplayAbility_Possession.h"
#include "AbilitySystem/GCFAbilitySystemFunctionLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/GCFGameplayAbility_Interact.h"
#include "Interaction/GCFInteractionComponent.h"

/** Checks that the sample's interact ability runs OnInteract of its target, which lets the player take over a pawn. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFInteractTest, "GCF.Interaction.Interact", GCFGameTestFlags)
bool FGCFInteractTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		TestNotNull(TEXT("Interaction component of the controller"), Pawns.PlayerController->FindComponentByClass<UGCFInteractionComponent>());

		UAbilitySystemComponent* ASC = UGCFAbilitySystemFunctionLibrary::GetPlayerStateAbilitySystemComponent(Pawns.PlayerController);
		if (!TestNotNull(TEXT("ASC of the player"), ASC)) {
			return;
		}
		const FGameplayAbilitySpec* Spec = ASC->GetActivatableAbilities().FindByPredicate(
			[](const FGameplayAbilitySpec& Item) { return Item.Ability && Item.Ability->IsA<UGCFGameplayAbility_Interact>(); });
		if (!TestNotNull(TEXT("Interact ability of the player"), Spec)) {
			return;
		}
		const FGameplayAbilitySpecHandle Handle = Spec->Handle;

		FGameplayEventData Payload;
		Payload.Target = Pawns.Other;
		ASC->TriggerAbilityFromGameplayEvent(Handle, ASC->AbilityActorInfo.Get(), FGameplayTag(), &Payload, *ASC);
		TestTrue(TEXT("The player has the target pawn"), Pawns.PlayerController->GetPawn() == Pawns.Other);

		const FGameplayAbilitySpec* EndedSpec = ASC->FindAbilitySpecFromHandle(Handle);
		TestTrue(TEXT("The ability has ended"), EndedSpec && !EndedSpec->IsActive());

		// The possession lasts until its ability ends. End it here, so that it does not affect the next test.
		const FGameplayAbilitySpec* PossessionSpec = ASC->GetActivatableAbilities().FindByPredicate(
			[](const FGameplayAbilitySpec& Item) { return Item.IsActive() && Item.Ability->IsA<UGCFGameplayAbility_Possession>(); });
		if (TestNotNull(TEXT("Active possession ability"), PossessionSpec)) {
			ASC->CancelAbilityHandle(PossessionSpec->Handle);
			TestTrue(TEXT("The player is back in the original pawn"), Pawns.PlayerController->GetPawn() == Pawns.Attacker);
		}
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
