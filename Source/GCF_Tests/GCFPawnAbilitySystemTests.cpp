// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/AttributeSet/GCFCombatAttributeSet.h"
#include "AbilitySystem/GCFAbilitySystemFunctionLibrary.h"
#include "AbilitySystemComponent.h"
#include "Common/GCFCombatGameplayTags.h"
#include "Common/GCFGameplayTags.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Messages/GCFVerbMessage.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFPawnOwnerTest, "GCF.AbilitySystem.PawnOwner", GCFGameTestFlags)
bool FGCFPawnOwnerTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UAbilitySystemComponent* ASC = Pawns.GetASC(Pawns.Attacker);
		TestTrue(TEXT("The pawn owns its ASC while a player possesses it"), ASC->GetOwnerActor() == Pawns.Attacker);
		TestTrue(TEXT("The ActorInfo has the player's controller"), ASC->AbilityActorInfo->PlayerController.Get() == Pawns.PlayerController);

		Pawns.PlayerController->Possess(Pawns.Other);
		TestTrue(TEXT("The pawn owns its ASC after the player left"), ASC->GetOwnerActor() == Pawns.Attacker);
		TestFalse(TEXT("The ActorInfo has no controller after the player left"), ASC->AbilityActorInfo->PlayerController.IsValid());
		TestTrue(TEXT("The ActorInfo of the new pawn has the player's controller"), Pawns.GetASC(Pawns.Other)->AbilityActorInfo->PlayerController.Get() == Pawns.PlayerController);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFEffectSourceTest, "GCF.AbilitySystem.EffectSource", GCFGameTestFlags)
bool FGCFEffectSourceTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UAbilitySystemComponent* ASC = Pawns.GetASC(Pawns.Attacker);
		UAbilitySystemComponent* SourceASC = ASC->MakeEffectContext().GetInstigatorAbilitySystemComponent();
		TestTrue(TEXT("The source of the effect is the pawn's own ASC"), SourceASC == ASC);

		const FGameplayEffectAttributeCaptureDefinition Definition(UGCFCombatAttributeSet::GetBaseDamageAttribute(), EGameplayEffectAttributeCaptureSource::Source, /*InSnapshot=*/ true);
		FGameplayEffectAttributeCaptureSpecContainer Captures;
		Captures.AddCaptureDefinition(Definition);
		Captures.CaptureAttributes(SourceASC, EGameplayEffectAttributeCaptureSource::Source);

		float BaseDamage = 0.0f;
		const FGameplayEffectAttributeCaptureSpec* Capture = Captures.FindCaptureSpecByDefinition(Definition, /*bOnlyIncludeValidCapture=*/ true);
		if (TestNotNull(TEXT("BaseDamage can be captured from the source"), Capture)) {
			Capture->AttemptCalculateAttributeMagnitude(FAggregatorEvaluateParameters(), BaseDamage);
			TestEqual(TEXT("Captured BaseDamage"), BaseDamage, FGCFTestPawns::AttackerDamage);
		}

		ASC->SetLooseGameplayTagCount(GCFGameplayTags::Status_Crouching, 1);
		TestTrue(TEXT("The source tags include the pawn's tags"), Pawns.MakeDamage(*ASC).CapturedSourceTags.GetAggregatedTags()->HasTag(GCFGameplayTags::Status_Crouching));
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFDamageSourceTest, "GCF.AbilitySystem.DamageSource", GCFGameTestFlags)
bool FGCFDamageSourceTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		const UAbilitySystemComponent& PawnASC = *Pawns.GetASC(Pawns.Attacker);
		FGameplayEffectSpec Damage = Pawns.MakeDamage(PawnASC);
		TestEqual(TEXT("Damage from the pawn's ability"), Pawns.ApplyToTarget(Damage), FGCFTestPawns::AttackerDamage);

		// The effect is created before the switch and applied after it, like a projectile or damage over time.
		FGameplayEffectSpec DelayedDamage = Pawns.MakeDamage(PawnASC);
		Pawns.PlayerController->Possess(Pawns.Other);
		TestEqual(TEXT("Damage applied after the player switched pawns"), Pawns.ApplyToTarget(DelayedDamage), FGCFTestPawns::AttackerDamage);

		const UAbilitySystemComponent* PlayerASC = UGCFAbilitySystemFunctionLibrary::GetPlayerStateAbilitySystemComponent(Pawns.PlayerController);
		if (TestNotNull(TEXT("ASC of the PlayerState"), PlayerASC)) {
			FGameplayEffectSpec PlayerDamage = Pawns.MakeDamage(*PlayerASC);
			TestEqual(TEXT("Damage from the player's ability uses the possessed pawn"), Pawns.ApplyToTarget(PlayerDamage), FGCFTestPawns::OtherDamage);
		}
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFEliminationMessageTest, "GCF.AbilitySystem.EliminationMessage", GCFGameTestFlags)
bool FGCFEliminationMessageTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		TArray<UObject*> Instigators;
		FGameplayMessageListenerHandle Listener = UGameplayMessageSubsystem::Get(Pawns.Target).RegisterListener<FGCFVerbMessage>(
			GCFCombatGameplayTags::Message_Elimination, [&Instigators](FGameplayTag, const FGCFVerbMessage& Message) { Instigators.Add(Message.Instigator); });

		FGameplayEffectSpec Damage = Pawns.MakeDamage(*Pawns.GetASC(Pawns.Attacker), FGCFTestPawns::MaxHealth);
		Pawns.ApplyToTarget(Damage);
		Listener.Unregister();

		if (TestEqual(TEXT("Number of elimination messages"), Instigators.Num(), 1)) {
			TestTrue(TEXT("The instigator is the PlayerState"), Instigators[0] && Instigators[0] == Pawns.PlayerController->PlayerState);
		}
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
