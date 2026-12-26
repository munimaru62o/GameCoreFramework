// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameplayEffect.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"

class APawn;
class APlayerController;
class UAbilitySystemComponent;

/** Flags for tests that need a running game. They are found only when the project runs with -game. */
constexpr EAutomationTestFlags GCFGameTestFlags = EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;

/**
 * Pawns for tests that need abilities and possession.
 *
 * [How to run]
 * Run the Editor target with a demo map and the tests, without a window:
 *   UnrealEditor-Cmd.exe <path>/GCF_SampleProject.uproject /Game/Maps/L_GCF_CombatDemo -game -nullrhi -unattended
 *   -ExecCmds="Automation RunTests GCF.;Quit"
 * The exit code is not 0 if a test fails.
 *
 * [Notes]
 * - The body of a test runs within one frame, so the other pawns of the map cannot affect the result.
 * - The spawned pawns are destroyed and the original possession is restored after each test.
 */
struct FGCFTestPawns
{
	static constexpr float MaxHealth = 1000.0f;
	static constexpr float AttackerDamage = 10.0f;
	static constexpr float OtherDamage = 99.0f;

	/** Waits for the player's pawn, spawns the pawns, and calls the body once their ability systems are ready. */
	static void Run(FAutomationTestBase& Test, TFunction<void(FGCFTestPawns&)> Body);

	APlayerController* PlayerController = nullptr;

	/** Possessed by the player when the test starts. Its BaseDamage is AttackerDamage. */
	APawn* Attacker = nullptr;

	/** Another pawn that the player can switch to. Its BaseDamage is OtherDamage. */
	APawn* Other = nullptr;

	/** Receives the damage. Its health is MaxHealth when the test starts. */
	APawn* Target = nullptr;

	/** Returns the pawn's own ASC. */
	static UAbilitySystemComponent* GetASC(APawn* Pawn);

	/** Creates an instant effect that runs UGCFDamageExecution, from the given source. */
	FGameplayEffectSpec MakeDamage(const UAbilitySystemComponent& Source, float Multiplier = 1.0f) const;

	/** Applies the effect to the target and returns the health it lost. */
	float ApplyToTarget(FGameplayEffectSpec& Spec) const;

private:
	TStrongObjectPtr<UGameplayEffect> DamageEffect;
};

#endif // WITH_DEV_AUTOMATION_TESTS
