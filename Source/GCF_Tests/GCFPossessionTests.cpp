// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AIController.h"
#include "AbilitySystem/Abilities/GCFGameplayAbility_Possession.h"
#include "AbilitySystem/GCFAbilitySystemFunctionLibrary.h"
#include "AbilitySystemComponent.h"
#include "Common/GCFGameplayTags.h"
#include "Common/GCFNames.h"
#include "Components/GameFrameworkComponentManager.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Messages/GCFGameplayMessages.h"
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

namespace
{
/** Takes over the pawn with the possession ability of the player. Returns false and fails the test if this is not possible. */
bool TakeOver(FAutomationTestBase& Test, const FGCFTestPawns& Pawns, APawn* Target)
{
	if (UAbilitySystemComponent* ASC = UGCFAbilitySystemFunctionLibrary::GetPlayerStateAbilitySystemComponent(Pawns.PlayerController)) {
		FGameplayEventData Payload;
		Payload.EventTag = GCFGameplayTags::Ability_Possession_Activate;
		Payload.Target = Target;
		ASC->HandleGameplayEvent(Payload.EventTag, &Payload);
	}
	return Test.TestTrue(TEXT("The player took over the pawn"), Pawns.PlayerController->GetPawn() == Target);
}

void EndTakeOver(const FGCFTestPawns& Pawns)
{
	UAbilitySystemComponent* ASC = UGCFAbilitySystemFunctionLibrary::GetPlayerStateAbilitySystemComponent(Pawns.PlayerController);
	const FGameplayAbilitySpec* Spec = ASC->GetActivatableAbilities().FindByPredicate(
		[](const FGameplayAbilitySpec& Item) { return Item.IsActive() && Item.Ability->IsA<UGCFGameplayAbility_Possession>(); });
	if (Spec) {
		ASC->CancelAbilityHandle(Spec->Handle);
	}
}
} // namespace

/** Checks that the end of a takeover restores both sides. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFTakeOverRestoreTest, "GCF.Possession.TakeOverRestore", GCFGameTestFlags)
bool FGCFTakeOverRestoreTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		AAIController* AI = Pawns.Other->GetWorld()->SpawnActor<AAIController>();
		AI->Possess(Pawns.Other);

		if (TakeOver(*this, Pawns, Pawns.Other)) {
			EndTakeOver(Pawns);
			TestTrue(TEXT("The player is back in the original pawn"), Pawns.PlayerController->GetPawn() == Pawns.Attacker);
			TestTrue(TEXT("The AI has its pawn again"), AI->GetPawn() == Pawns.Other);
		}
		if (TakeOver(*this, Pawns, Pawns.Other)) {
			Pawns.Other->Destroy();
			TestTrue(TEXT("The player is back after the pawn was destroyed"), Pawns.PlayerController->GetPawn() == Pawns.Attacker);
			TestNull(TEXT("Pawn of the AI after the pawn was destroyed"), AI->GetPawn());
		}
		AI->Destroy();
	});
	return true;
}

/** Checks that the end of a takeover does not take a pawn away from anyone who got it in the meantime. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFTakeOverMovedOnTest, "GCF.Possession.TakeOverMovedOn", GCFGameTestFlags)
bool FGCFTakeOverMovedOnTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UWorld* World = Pawns.Other->GetWorld();
		AAIController* AI = World->SpawnActor<AAIController>();
		AAIController* Newcomer = World->SpawnActor<AAIController>();
		AI->Possess(Pawns.Other);

		// Another controller has the original pawn.
		if (TakeOver(*this, Pawns, Pawns.Other)) {
			Newcomer->Possess(Pawns.Attacker);
			EndTakeOver(Pawns);
			TestTrue(TEXT("The newcomer keeps the original pawn"), Newcomer->GetPawn() == Pawns.Attacker);
			TestNull(TEXT("Pawn of the player"), Pawns.PlayerController->GetPawn());
		}
		Pawns.PlayerController->Possess(Pawns.Attacker);

		// The player moved on, and another controller has the pawn that was taken over.
		if (TakeOver(*this, Pawns, Pawns.Other)) {
			Pawns.PlayerController->Possess(Pawns.Target);
			Newcomer->Possess(Pawns.Other);
			EndTakeOver(Pawns);
			TestTrue(TEXT("The player keeps the third pawn"), Pawns.PlayerController->GetPawn() == Pawns.Target);
			TestTrue(TEXT("The newcomer keeps the taken pawn"), Newcomer->GetPawn() == Pawns.Other);
		}
		Pawns.PlayerController->Possess(Pawns.Attacker);
		Newcomer->UnPossess();

		// The player moved on, and the pawn that was taken over is destroyed.
		if (TakeOver(*this, Pawns, Pawns.Other)) {
			Pawns.PlayerController->Possess(Pawns.Target);
			Pawns.Other->Destroy();
			TestTrue(TEXT("The player keeps the third pawn after the taken pawn was destroyed"), Pawns.PlayerController->GetPawn() == Pawns.Target);
		}
		Newcomer->Destroy();
		AI->Destroy();
	});
	return true;
}

/** Checks that a player who dies in a taken pawn returns to the original pawn, if the respawn removes the dead one. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFTakeOverRespawnTest, "GCF.Possession.TakeOverRespawn", GCFGameTestFlags)
bool FGCFTakeOverRespawnTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		if (!TakeOver(*this, Pawns, Pawns.Other)) {
			return;
		}
		// Does the same as UGCFCorpseDisposalPolicy_OnOwnerRespawn.
		UWorld* World = Pawns.Other->GetWorld();
		FGameplayMessageListenerHandle Listener = UGameplayMessageSubsystem::Get(World).RegisterListener<FGCFPlayerRespawningMessage>(
			GCFGameplayTags::Message_PlayerRespawning, [&Pawns](FGameplayTag, const FGCFPlayerRespawningMessage&) { Pawns.Other->Destroy(); });

		UGCFPlayerSpawningManagerComponent* Manager = NewObject<UGCFPlayerSpawningManagerComponent>(World->GetGameState());
		FGCFSpawningManagerAccess::Respawn(*Manager, Pawns.PlayerController);
		Listener.Unregister();

		APawn* NewPawn = Pawns.PlayerController->GetPawn();
		TestTrue(TEXT("The player is back in the original pawn"), NewPawn == Pawns.Attacker);
		if (NewPawn && NewPawn != Pawns.Attacker) {
			NewPawn->Destroy();
		}
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
