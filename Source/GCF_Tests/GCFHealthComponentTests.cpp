// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/AttributeSet/GCFCombatAttributeSet.h"
#include "AbilitySystem/AttributeSet/GCFHealthAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Actor/Character/GCFCharacterWithAbilities.h"
#include "Actor/GCFHealthComponent.h"
#include "Blueprint/UserWidget.h"
#include "Common/GCFGameplayTags.h"
#include "Components/ProgressBar.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameplayEffect.h"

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFHealthBarTest, "GCF.Health.HealthBar", GCFGameTestFlags)
bool FGCFHealthBarTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFHealthComponent* Health = UGCFHealthComponent::FindGCFHealthComponent(Pawns.Target);
		UClass* WidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/Health/WBP_HealthBar.WBP_HealthBar_C"));
		if (!TestNotNull(TEXT("Health component"), Health) || !TestNotNull(TEXT("Widget class"), WidgetClass)) {
			return;
		}

		// The widget can be created before the health component is ready. Its maximum health is still 0 then.
		Health->UninitializeFromAbilitySystem();
		UUserWidget* Widget = CreateWidget<UUserWidget>(Pawns.PlayerController, WidgetClass);
		struct { UGCFHealthComponent* HealthComponent; } InitializeTargetParameters{ Health };
		Widget->ProcessEvent(Widget->FindFunctionChecked(TEXT("InitializeTarget")), &InitializeTargetParameters);
		Health->InitializeWithAbilitySystem(Pawns.GetASC(Pawns.Target));

		const UProgressBar* Bar = Cast<UProgressBar>(Widget->GetWidgetFromName(TEXT("ProgressBar")));
		if (!TestNotNull(TEXT("Progress bar"), Bar)) {
			return;
		}
		TestTrue(TEXT("The bar is visible"), Widget->GetVisibility() != ESlateVisibility::Hidden);
		TestEqual(TEXT("The bar is full"), Bar->GetPercent(), 1.0f);

		FGameplayEffectSpec Damage = Pawns.MakeDamage(*Pawns.GetASC(Pawns.Attacker));
		const float Lost = Pawns.ApplyToTarget(Damage);
		TestEqual(TEXT("The bar shows the damage"), Bar->GetPercent(), 1.0f - Lost / FGCFTestPawns::MaxHealth, 0.001f);

		UUserWidget* LateWidget = CreateWidget<UUserWidget>(Pawns.PlayerController, WidgetClass);
		LateWidget->ProcessEvent(LateWidget->FindFunctionChecked(TEXT("InitializeTarget")), &InitializeTargetParameters);
		const UProgressBar* LateBar = Cast<UProgressBar>(LateWidget->GetWidgetFromName(TEXT("ProgressBar")));
		TestEqual(TEXT("A bar created later shows the current health"), LateBar->GetPercent(), Bar->GetPercent());

		// The maximum health can change without a change of the health.
		Pawns.GetASC(Pawns.Target)->SetNumericAttributeBase(UGCFHealthAttributeSet::GetMaxHealthAttribute(), FGCFTestPawns::MaxHealth * 2.0f);
		TestEqual(TEXT("The bar shows the new maximum health"), Bar->GetPercent(), (1.0f - Lost / FGCFTestPawns::MaxHealth) * 0.5f, 0.001f);
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
