// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Actor/Data/GCFPawnData.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Movement/Locomotion/GCFLocomotionInputHandler.h"
#include "Movement/Mover/GCFCharacterMoverComponent.h"
#include "System/Lifecycle/GCFPawnExtensionComponent.h"

namespace
{
struct FMoverTestState
{
	TWeakObjectPtr<APawn> Pawn;
	double StartTime = 0.0;
	double StopTime = 0.0;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFMoverStopTest, "GCF.Mover.StopMovement", GCFGameTestFlags)
bool FGCFMoverStopTest::RunTest(const FString& Parameters)
{
	TSharedRef<FMoverTestState> State = MakeShared<FMoverTestState>();

	// 1. Spawn a humanoid that uses Mover, above the player's pawn so that nothing blocks it.
	FGCFTestPawns::Run(*this, [this, State](FGCFTestPawns& Pawns) {
		UClass* PawnClass = LoadClass<APawn>(nullptr, TEXT("/Game/Blueprints/Actor/BP_Quinn_Humanoid.BP_Quinn_Humanoid_C"));
		const UGCFPawnData* PawnData = LoadObject<UGCFPawnData>(nullptr, TEXT("/Game/DataAssets/PawnData/DA_PawnData_Quinn_Humanoid.DA_PawnData_Quinn_Humanoid"));
		if (!TestNotNull(TEXT("Pawn class"), PawnClass) || !TestNotNull(TEXT("Pawn data"), PawnData)) {
			return;
		}
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		APawn* Pawn = Pawns.PlayerController->GetWorld()->SpawnActor<APawn>(PawnClass, Pawns.Attacker->GetActorLocation() + FVector(0.0f, 0.0f, 300.0f), FRotator::ZeroRotator, SpawnParameters);
		UGCFPawnExtensionComponent::FindGCFPawnExtensionComponent(Pawn)->SetPawnData(PawnData);
		Pawn->SpawnDefaultController();
		State->Pawn = Pawn;
	});

	// 2. Stop it while it moves, as when it dies, and check that no velocity is left for the animation.
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]() {
		constexpr double TimeoutSeconds = 15.0;
		constexpr double StopSeconds = 0.5;
		constexpr double MinSpeed = 100.0;

		APawn* Pawn = State->Pawn.Get();
		UGCFCharacterMoverComponent* Mover = Pawn ? Pawn->FindComponentByClass<UGCFCharacterMoverComponent>() : nullptr;
		if (!TestNotNull(TEXT("Mover component"), Mover)) {
			return true;
		}

		const double Now = FPlatformTime::Seconds();
		if (State->StartTime == 0.0) {
			State->StartTime = Now;
		}
		if (State->StopTime == 0.0) {
			if (Mover->GetVelocity().Size2D() > MinSpeed) {
				Mover->RequestStopMovement();
				State->StopTime = Now;
			} else if (Now - State->StartTime > TimeoutSeconds) {
				AddError(TEXT("The pawn did not start to move."));
				Pawn->Destroy();
				return true;
			} else {
				IGCFLocomotionInputHandler::Execute_HandleMoveInput(Pawn, FVector2D(1.0, 0.0), FRotator::ZeroRotator);
			}
			return false;
		}
		if (Now - State->StopTime < StopSeconds) {
			return false;
		}
		TestEqual(TEXT("Velocity after the pawn stopped"), Mover->GetVelocity(), FVector::ZeroVector);
		TestEqual(TEXT("Movement intent after the pawn stopped"), Mover->GetMovementIntent(), FVector::ZeroVector);
		Pawn->Destroy();
		return true;
	}));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
