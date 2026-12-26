// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/AttributeSet/GCFCombatAttributeSet.h"
#include "AbilitySystem/AttributeSet/GCFHealthAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Actor/Character/GCFCharacterWithAbilities.h"
#include "Actor/GCFHealthComponent.h"
#include "Common/GCFGameplayTags.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFHealthAttributeSetsTest, "GCF.Health.AttributeSets", GCFGameTestFlags)
bool FGCFHealthAttributeSetsTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		const UAbilitySystemComponent* ASC = Pawns.GetASC(Pawns.Attacker);
		for (const TSubclassOf<UAttributeSet> SetClass : { UGCFHealthAttributeSet::StaticClass(), UGCFCombatAttributeSet::StaticClass() }) {
			const UAttributeSet* Set = ASC->GetAttributeSet(SetClass);
			if (TestNotNull(TEXT("The health component adds the attribute set"), Set)) {
				TestTrue(TEXT("The outer of the attribute set is the pawn"), Set->GetOuter() == Pawns.Attacker);
				TestTrue(TEXT("Clients can find the attribute set by name"), Set->IsNameStableForNetworking());
			}
		}

		// Without the component, a pawn has abilities but no health.
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		APawn* PawnWithoutHealth = Pawns.Attacker->GetWorld()->SpawnActor<AGCFCharacterWithAbilities>(Pawns.Attacker->GetActorLocation(), FRotator::ZeroRotator, SpawnParameters);
		if (TestNotNull(TEXT("Pawn without health"), PawnWithoutHealth)) {
			TestNull(TEXT("No health component"), UGCFHealthComponent::FindGCFHealthComponent(PawnWithoutHealth));
			TestTrue(TEXT("No attribute sets"), Pawns.GetASC(PawnWithoutHealth)->GetSpawnedAttributes().IsEmpty());
			PawnWithoutHealth->Destroy();
		}
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFDeathTest, "GCF.Health.Death", GCFGameTestFlags)
bool FGCFDeathTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFHealthComponent* Health = UGCFHealthComponent::FindGCFHealthComponent(Pawns.Target);
		if (!TestNotNull(TEXT("Health component"), Health)) {
			return;
		}
		TestTrue(TEXT("The health component reads the pawn's health"), Health->GetHealth() == FGCFTestPawns::MaxHealth);
		TestTrue(TEXT("The pawn has collision while it is alive"), Pawns.Target->GetActorEnableCollision() && Pawns.Target->GetRootComponent()->IsCollisionEnabled());

		Health->StartDeath();
		TestTrue(TEXT("The death state has started"), Health->GetDeathState() == EDeathState::DeathStarted);
		TestTrue(TEXT("The pawn has the dying tag"), Pawns.GetASC(Pawns.Target)->HasMatchingGameplayTag(GCFGameplayTags::Status_Death_Dying));
		TestFalse(TEXT("The pawn was told about its death and disabled its collision"), Pawns.Target->GetRootComponent()->IsCollisionEnabled());
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
