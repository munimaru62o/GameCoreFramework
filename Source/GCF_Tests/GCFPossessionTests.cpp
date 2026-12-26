// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Common/GCFNames.h"
#include "Components/GameFrameworkComponentManager.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Player/GCFControllerPossessionComponent.h"
#include "Player/GCFPlayerSpawningManagerComponent.h"
#include "System/Binder/GCFControllerPossessionBinder.h"
#include "System/Binder/GCFPawnPossessionBinder.h"
#include "System/Lifecycle/GCFGameFeatureFunctionLibrary.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFPossessionHandoverTest, "GCF.Possession.Handover", GCFGameTestFlags)
bool FGCFPossessionHandoverTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerController* OldController = Pawns.PlayerController;
		APawn* Pawn = Pawns.Attacker;
		UWorld* World = OldController->GetWorld();

		APlayerController* NewController = World->SpawnActor<APlayerController>(OldController->GetClass());
		if (!TestNotNull(TEXT("Second controller"), NewController)) {
			return;
		}
		UGCFControllerPossessionComponent* OldTracker = OldController->FindComponentByClass<UGCFControllerPossessionComponent>();
		UGCFControllerPossessionComponent* NewTracker = NewController->FindComponentByClass<UGCFControllerPossessionComponent>();

		bool bNewControllerHasPawn = false;
		const TUniquePtr<FGCFControllerPossessionBinder> Binder = FGCFControllerPossessionBinder::CreateBinder(
			UGameFrameworkComponentManager::GetForActor(NewController), NewController,
			FGCFBooleanStateSignature::CreateLambda([&bNewControllerHasPawn](AActor*, bool bPossessed) { bNewControllerHasPawn = bPossessed; }));

		// On a client with two local players, the new controller can receive the pawn before the old one learns that it lost it.
		// The server always notifies in order, so set the replicated values directly.
		Pawn->Controller = NewController;
		NewController->SetPawn(Pawn);
		NewTracker->HandleNewPawn(Pawn);
		TestTrue(TEXT("The new controller has the pawn"), bNewControllerHasPawn);

		OldController->SetPawn(nullptr);
		OldTracker->HandleNewPawn(nullptr);
		TestTrue(TEXT("The pawn is still possessed"), UGCFGameFeatureFunctionLibrary::IsFeatureReady(Pawn, GCF::Names::Feature_Pawn_Possessed));
		TestTrue(TEXT("The new controller still has the pawn"), bNewControllerHasPawn);

		NewController->UnPossess();
		TestFalse(TEXT("The pawn is no longer possessed"), UGCFGameFeatureFunctionLibrary::IsFeatureReady(Pawn, GCF::Names::Feature_Pawn_Possessed));
		TestFalse(TEXT("The new controller lost the pawn"), bNewControllerHasPawn);
		NewController->Destroy();
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFControllerReplicatedFirstTest, "GCF.Possession.ControllerReplicatedFirst", GCFGameTestFlags)
bool FGCFControllerReplicatedFirstTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		// On a client, the controller of a pawn can arrive before the pawn of the controller. The engine then sets the pawn of the controller.
		Pawns.PlayerController->UnPossess();
		Pawns.Other->Controller = Pawns.PlayerController;
		Pawns.Other->ProcessEvent(Pawns.Other->FindFunctionChecked(TEXT("OnRep_Controller")), nullptr);
		TestTrue(TEXT("The controller has the pawn"), Pawns.PlayerController->GetPawn() == Pawns.Other);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFBinderDestroyedPawnTest, "GCF.Possession.BinderDestroyedPawn", GCFGameTestFlags)
bool FGCFBinderDestroyedPawnTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		int32 Count = 0;
		const TUniquePtr<FGCFPawnPossessionBinder> Binder = FGCFPawnPossessionBinder::CreateBinder(
			UGameFrameworkComponentManager::GetForActor(Pawns.PlayerController), Pawns.Target,
			FGCFBooleanStateSignature::CreateLambda([&Count](AActor*, bool) { ++Count; }));

		Pawns.PlayerController->Possess(Pawns.Target);
		TestEqual(TEXT("The binder follows its pawn"), Count, 1);
		Pawns.PlayerController->Possess(Pawns.Other);
		TestEqual(TEXT("The binder ignores other pawns"), Count, 2);

		Pawns.Target->Destroy();
		Pawns.PlayerController->Possess(Pawns.Attacker);
		TestEqual(TEXT("The binder ignores other pawns after its pawn was destroyed"), Count, 2);
	});
	return true;
}

/** Gives the test access to the respawn, which otherwise runs after a delay. */
struct FGCFSpawningManagerAccess : UGCFPlayerSpawningManagerComponent
{
	static void Respawn(UGCFPlayerSpawningManagerComponent& Manager, APlayerController* PlayerController)
	{
		(Manager.*(&FGCFSpawningManagerAccess::ExecuteRespawn))(PlayerController);
	}
};

/** Checks that respawning gives the player a new pawn, even if nothing has removed the old one. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFRespawnTest, "GCF.Possession.Respawn", GCFGameTestFlags)
bool FGCFRespawnTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFPlayerSpawningManagerComponent* Manager = NewObject<UGCFPlayerSpawningManagerComponent>(Pawns.PlayerController->GetWorld()->GetGameState());
		FGCFSpawningManagerAccess::Respawn(*Manager, Pawns.PlayerController);

		APawn* NewPawn = Pawns.PlayerController->GetPawn();
		TestNotNull(TEXT("Pawn after respawning"), NewPawn);
		TestNotEqual(TEXT("Pawn after respawning"), NewPawn, Pawns.Attacker);
		TestNull(TEXT("Controller of the old pawn"), Pawns.Attacker->GetController());

		if (NewPawn && NewPawn != Pawns.Attacker) {
			NewPawn->Destroy();
		}
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
