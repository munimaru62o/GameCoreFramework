// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/AttributeSet/GCFCombatAttributeSet.h"
#include "AbilitySystem/AttributeSet/GCFHealthAttributeSet.h"
#include "AbilitySystem/Execution/GCFDamageExecution.h"
#include "AbilitySystem/GCFAbilitySystemFunctionLibrary.h"
#include "AbilitySystemComponent.h"
#include "Actor/Data/GCFPawnData.h"
#include "Common/GCFCombatGameplayTags.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "System/Lifecycle/GCFPawnExtensionComponent.h"

namespace
{
constexpr double SetupTimeoutSeconds = 30.0;

struct FTestState
{
	TWeakObjectPtr<APlayerController> PlayerController;
	TWeakObjectPtr<APawn> OriginalPawn;
	TArray<TWeakObjectPtr<APawn>> Spawned;
	double StartTime = 0.0;
};

APlayerController* FindLocalPlayerController()
{
	for (const FWorldContext& Context : GEngine->GetWorldContexts()) {
		if (Context.World() && Context.World()->IsGameWorld()) {
			return Context.World()->GetFirstPlayerController();
		}
	}
	return nullptr;
}

/** The pawn extension has an ASC only after the pawn finished its initialization. */
bool IsReady(const APawn* Pawn)
{
	const UGCFPawnExtensionComponent* Extension = UGCFPawnExtensionComponent::FindGCFPawnExtensionComponent(Pawn);
	return Extension && Extension->GetAbilitySystemComponent();
}

APawn* SpawnCopy(APawn& Source, const FVector& Offset)
{
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APawn* Pawn = Source.GetWorld()->SpawnActor<APawn>(Source.GetClass(), Source.GetActorLocation() + Offset, FRotator::ZeroRotator, Parameters);

	const UGCFPawnData* PawnData = UGCFPawnExtensionComponent::FindGCFPawnExtensionComponent(&Source)->GetPawnData<UGCFPawnData>();
	UGCFPawnExtensionComponent::FindGCFPawnExtensionComponent(Pawn)->SetPawnData(PawnData);
	return Pawn;
}

void SetAttributes(APawn* Pawn, float BaseDamage)
{
	UAbilitySystemComponent* ASC = FGCFTestPawns::GetASC(Pawn);
	ASC->SetNumericAttributeBase(UGCFHealthAttributeSet::GetMaxHealthAttribute(), FGCFTestPawns::MaxHealth);
	ASC->SetNumericAttributeBase(UGCFHealthAttributeSet::GetHealthAttribute(), FGCFTestPawns::MaxHealth);
	ASC->SetNumericAttributeBase(UGCFCombatAttributeSet::GetBaseDamageAttribute(), BaseDamage);
}
} // namespace

void FGCFTestPawns::Run(FAutomationTestBase& Test, TFunction<void(FGCFTestPawns&)> Body)
{
	TSharedRef<FTestState> State = MakeShared<FTestState>();

	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([&Test, State, Body = MoveTemp(Body)]() {
		const double Now = FPlatformTime::Seconds();
		if (State->StartTime == 0.0) {
			State->StartTime = Now;
		}

		auto Finish = [&State]() {
			if (State->PlayerController.IsValid() && State->OriginalPawn.IsValid() && State->PlayerController->GetPawn() != State->OriginalPawn.Get()) {
				State->PlayerController->Possess(State->OriginalPawn.Get());
			}
			for (const TWeakObjectPtr<APawn>& Pawn : State->Spawned) {
				if (Pawn.IsValid()) {
					Pawn->Destroy();
				}
			}
			return true;
		};

		if (Now - State->StartTime > SetupTimeoutSeconds) {
			Test.AddError(TEXT("The pawns were not ready in time. Run this test with -game and a map that spawns a GCF pawn."));
			return Finish();
		}

		// 1. Wait for the player's pawn, then spawn the others.
		if (State->Spawned.IsEmpty()) {
			APlayerController* PlayerController = FindLocalPlayerController();
			APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
			if (Pawn && IsReady(Pawn)) {
				State->PlayerController = PlayerController;
				State->OriginalPawn = Pawn;
				for (const float Offset : { -300.0f, 300.0f, 600.0f }) {
					State->Spawned.Add(SpawnCopy(*Pawn, FVector(0.0f, Offset, 0.0f)));
				}
			}
			return false;
		}

		// 2. Wait for the spawned pawns.
		for (const TWeakObjectPtr<APawn>& Pawn : State->Spawned) {
			if (!Pawn.IsValid() || !State->PlayerController.IsValid()) {
				Test.AddError(TEXT("A pawn was destroyed before the test started."));
				return Finish();
			}
			if (!IsReady(Pawn.Get())) {
				return false;
			}
		}

		// 3. Run the test.
		FGCFTestPawns Pawns;
		Pawns.PlayerController = State->PlayerController.Get();
		Pawns.Attacker = State->Spawned[0].Get();
		Pawns.Other = State->Spawned[1].Get();
		Pawns.Target = State->Spawned[2].Get();
		SetAttributes(Pawns.Attacker, AttackerDamage);
		SetAttributes(Pawns.Other, OtherDamage);
		SetAttributes(Pawns.Target, 0.0f);

		Pawns.DamageEffect.Reset(NewObject<UGameplayEffect>());
		Pawns.DamageEffect->DurationPolicy = EGameplayEffectDurationType::Instant;
		FGameplayEffectExecutionDefinition Execution;
		Execution.CalculationClass = UGCFDamageExecution::StaticClass();
		Pawns.DamageEffect->Executions.Add(Execution);

		Pawns.PlayerController->Possess(Pawns.Attacker);
		Body(Pawns);
		return Finish();
	}));
}

UAbilitySystemComponent* FGCFTestPawns::GetASC(APawn* Pawn)
{
	return UGCFAbilitySystemFunctionLibrary::GetAvatarAbilitySystemComponent(Pawn);
}

FGameplayEffectSpec FGCFTestPawns::MakeDamage(const UAbilitySystemComponent& Source, float Multiplier) const
{
	FGameplayEffectSpec Spec(DamageEffect.Get(), Source.MakeEffectContext(), 1.0f);
	Spec.SetSetByCallerMagnitude(GCFCombatGameplayTags::SetByCaller_DamageMultiplier, Multiplier);
	return Spec;
}

float FGCFTestPawns::ApplyToTarget(FGameplayEffectSpec& Spec) const
{
	UAbilitySystemComponent* ASC = GetASC(Target);
	const FGameplayAttribute Health = UGCFHealthAttributeSet::GetHealthAttribute();
	const float OldHealth = ASC->GetNumericAttribute(Health);
	ASC->ApplyGameplayEffectSpecToSelf(Spec);
	return OldHealth - ASC->GetNumericAttribute(Health);
}

#endif // WITH_DEV_AUTOMATION_TESTS
