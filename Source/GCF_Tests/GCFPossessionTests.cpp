// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AIController.h"
#include "AbilitySystem/Abilities/GCFGameplayAbility_Possession.h"
#include "AbilitySystem/GCFAbilitySystemFunctionLibrary.h"
#include "AbilitySystemComponent.h"
#include "Actor/Character/GCFCharacter.h"
#include "Actor/GCFTeamAgentInterface.h"
#include "Actor/Pawn/GCFPawn.h"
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
#include "System/Binder/GCFPawnReadyStateBinder.h"
#include "System/Binder/GCFPossessedPawnReadyStateBinder.h"
#include "System/Lifecycle/GCFGameFeatureFunctionLibrary.h"
#include "System/Lifecycle/GCFStateFunctionLibrary.h"

namespace
{
void SetReplicatedController(APawn* Pawn, AController* Controller)
{
	Pawn->Controller = Controller;
	Pawn->ProcessEvent(Pawn->FindFunctionChecked(TEXT("OnRep_Controller")), nullptr);
}

/**
 * Changes the pawn of a controller in the same order as a client does. The server always unpossesses first, so it cannot be used for this.
 * As in APlayerController::ClientRestart, the controller is told about its new pawn before the pawn refers to the controller.
 */
void SetReplicatedPawn(APlayerController* Controller, APawn* Pawn)
{
	APawn* OldPawn = Controller->GetPawn();
	Controller->SetPawn(Pawn);
	if (OldPawn && OldPawn != Pawn && OldPawn->GetController() == Controller) {
		SetReplicatedController(OldPawn, nullptr);
	}

	Controller->FindComponentByClass<UGCFControllerPossessionComponent>()->HandleNewPawn(Pawn);
	if (Pawn && Pawn->GetController() != Controller) {
		SetReplicatedController(Pawn, Controller);
	}
}
} // namespace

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

		bool bNewControllerHasPawn = false;
		const TUniquePtr<FGCFControllerPossessionBinder> Binder = FGCFControllerPossessionBinder::CreateBinder(
			UGameFrameworkComponentManager::GetForActor(NewController), NewController,
			FGCFBooleanStateSignature::CreateLambda([&bNewControllerHasPawn](AActor*, bool bPossessed) { bNewControllerHasPawn = bPossessed; }));

		// On a client with two local players, the new controller can receive the pawn before the old one learns that it lost it.
		SetReplicatedPawn(NewController, Pawn);
		TestTrue(TEXT("The new controller has the pawn"), bNewControllerHasPawn);

		SetReplicatedPawn(OldController, nullptr);
		TestTrue(TEXT("The pawn is still possessed"), UGCFGameFeatureFunctionLibrary::IsFeatureReady(Pawn, GCF::Names::Feature_Pawn_Possessed));
		TestTrue(TEXT("The new controller still has the pawn"), bNewControllerHasPawn);

		NewController->UnPossess();
		TestFalse(TEXT("The pawn is no longer possessed"), UGCFGameFeatureFunctionLibrary::IsFeatureReady(Pawn, GCF::Names::Feature_Pawn_Possessed));
		TestFalse(TEXT("The new controller lost the pawn"), bNewControllerHasPawn);
		NewController->Destroy();
	});
	return true;
}

/** Checks what the pawn and both controllers are told when a pawn moves from one local player to another on a client. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFPossessionHandoverNotificationsTest, "GCF.Possession.HandoverNotifications", GCFGameTestFlags)
bool FGCFPossessionHandoverNotificationsTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerController* OldController = Pawns.PlayerController;
		APawn* Pawn = Pawns.Attacker;
		APlayerController* NewController = OldController->GetWorld()->SpawnActor<APlayerController>(OldController->GetClass());
		if (!TestNotNull(TEXT("Second controller"), NewController)) {
			return;
		}
		UGameFrameworkComponentManager* Manager = UGameFrameworkComponentManager::GetForActor(Pawn);

		FString PawnEvents;
		const TUniquePtr<FGCFPawnPossessionBinder> PawnEventBinder = FGCFPawnPossessionBinder::CreateBinder(Manager, Pawn,
			FGCFBooleanStateSignature::CreateLambda([&PawnEvents](AActor*, bool bPossessed) { PawnEvents += bPossessed ? TEXT("+") : TEXT("-"); }));

		// Components of the pawn register their input when the pawn becomes possessed, with the controller it has then.
		bool bWasPossessed = true;
		AController* RegisteredController = OldController;
		const TUniquePtr<FGCFPawnReadyStateBinder> PawnStateBinder = FGCFPawnReadyStateBinder::CreateBinder(Manager, Pawn,
			FGCFOnPawnReadyStateChangedNative::FDelegate::CreateLambda([&](const FGCFPawnReadyStateSnapshot& Snapshot) {
				const bool bPossessed = EnumHasAnyFlags(Snapshot.State, EGCFPawnReadyState::Possessed);
				if (bPossessed && !bWasPossessed) {
					RegisteredController = Pawn->GetController();
				}
				bWasPossessed = bPossessed;
			}));

		bool bOldHasPawn = false;
		const TUniquePtr<FGCFPossessedPawnReadyStateBinder> OldBinder = FGCFPossessedPawnReadyStateBinder::CreateBinder(Manager, OldController,
			FGCFOnPawnReadyStateChangedNative::FDelegate::CreateLambda([&bOldHasPawn](const FGCFPawnReadyStateSnapshot& Snapshot) {
				bOldHasPawn = EnumHasAnyFlags(Snapshot.State, EGCFPawnReadyState::Possessed);
			}));
		bool bNewHasPawn = false;
		const TUniquePtr<FGCFPossessedPawnReadyStateBinder> NewBinder = FGCFPossessedPawnReadyStateBinder::CreateBinder(Manager, NewController,
			FGCFOnPawnReadyStateChangedNative::FDelegate::CreateLambda([&bNewHasPawn](const FGCFPawnReadyStateSnapshot& Snapshot) {
				bNewHasPawn = EnumHasAnyFlags(Snapshot.State, EGCFPawnReadyState::Possessed);
			}));
		TestTrue(TEXT("The old controller has the pawn at first"), bOldHasPawn);

		// The new controller is notified first, as in GCF.Possession.Handover.
		SetReplicatedPawn(NewController, Pawn);
		TestEqual(TEXT("Events of the pawn when the new controller gets it"), PawnEvents, TEXT("-+"));

		SetReplicatedPawn(OldController, nullptr);
		TestEqual(TEXT("Events of the pawn after the old controller lost it"), PawnEvents, TEXT("-+"));
		TestTrue(TEXT("The pawn registered its input for the new controller"), RegisteredController == NewController);
		TestFalse(TEXT("The old controller has the pawn"), bOldHasPawn);
		TestTrue(TEXT("The new controller has the pawn"), bNewHasPawn);

		NewController->UnPossess();
		TestFalse(TEXT("The new controller has the pawn after leaving it"), bNewHasPawn);
		TestEqual(TEXT("Events of the pawn after the new controller left it"), PawnEvents, TEXT("-+-"));

		// The new controller gets the pawn and leaves it before the old controller is notified.
		SetReplicatedPawn(OldController, Pawn);
		PawnEvents.Reset();
		SetReplicatedPawn(NewController, Pawn);
		SetReplicatedPawn(NewController, nullptr);
		SetReplicatedPawn(OldController, nullptr);
		TestEqual(TEXT("The pawn is reported as unpossessed only once"), PawnEvents, TEXT("-+-"));
		NewController->Destroy();
	});
	return true;
}

/** Checks the binders of a controller when it switches pawns. They are created late, so they are notified before the components of the controller. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFControllerBindersSwitchTest, "GCF.Possession.ControllerBindersSwitch", GCFGameTestFlags)
bool FGCFControllerBindersSwitchTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerController* Controller = Pawns.PlayerController;
		UGameFrameworkComponentManager* Manager = UGameFrameworkComponentManager::GetForActor(Controller);

		FString Events;
		const auto Name = [&Pawns](const AActor* Actor) {
			return Actor == Pawns.Attacker ? TEXT("Attacker ") : Actor == Pawns.Other ? TEXT("Other ") : TEXT("? ");
		};
		const TUniquePtr<FGCFControllerPossessionBinder> PossessionBinder = FGCFControllerPossessionBinder::CreateBinder(Manager, Controller,
			FGCFBooleanStateSignature::CreateLambda([&Events, &Name](AActor* Actor, bool bPossessed) {
				Events += (bPossessed ? TEXT("+") : TEXT("-"));
				Events += Name(Actor);
			}));

		// The pawn that the controller has, from the point of view of the listener.
		const APawn* ReadyPawn = nullptr;
		const TUniquePtr<FGCFPossessedPawnReadyStateBinder> ReadyBinder = FGCFPossessedPawnReadyStateBinder::CreateBinder(Manager, Controller,
			FGCFOnPawnReadyStateChangedNative::FDelegate::CreateLambda([&ReadyPawn](const FGCFPawnReadyStateSnapshot& Snapshot) {
				ReadyPawn = EnumHasAnyFlags(Snapshot.State, EGCFPawnReadyState::Possessed) ? Snapshot.Pawn.Get() : nullptr;
			}));
		TestEqual(TEXT("Events for the current pawn"), Events, TEXT("+Attacker "));
		TestTrue(TEXT("The current pawn is ready"), ReadyPawn == Pawns.Attacker);

		Events.Reset();
		Controller->Possess(Pawns.Other);
		TestEqual(TEXT("Events when switching"), Events, TEXT("-Attacker +Other "));
		TestTrue(TEXT("The new pawn is ready"), ReadyPawn == Pawns.Other);

		Events.Reset();
		Controller->UnPossess();
		TestEqual(TEXT("Events when leaving"), Events, TEXT("-Other "));
		TestNull(TEXT("Pawn after leaving"), ReadyPawn);

		Events.Reset();
		Controller->Possess(Pawns.Other);
		Pawns.Other->Destroy();
		TestEqual(TEXT("Events when the pawn is destroyed"), Events, TEXT("+Other -Other "));
		TestNull(TEXT("Pawn after it was destroyed"), ReadyPawn);
	});
	return true;
}

/** Checks that the binders of a controller end with the right pawn if a listener switches pawns while the controller is being notified. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFNestedPossessionTest, "GCF.Possession.Nested", GCFGameTestFlags)
bool FGCFNestedPossessionTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerController* Controller = Pawns.PlayerController;
		UGameFrameworkComponentManager* Manager = UGameFrameworkComponentManager::GetForActor(Controller);

		const AActor* CurrentPawn = nullptr;
		const auto Follow = [&CurrentPawn](AActor* Actor, bool bPossessed) { CurrentPawn = bPossessed ? Actor : nullptr; };
		const TUniquePtr<FGCFControllerPossessionBinder> First = FGCFControllerPossessionBinder::CreateBinder(Manager, Controller, FGCFBooleanStateSignature::CreateLambda(Follow));

		const TUniquePtr<FGCFPawnPossessionBinder> Redirect = FGCFPawnPossessionBinder::CreateBinder(Manager, Pawns.Other,
			FGCFBooleanStateSignature::CreateLambda([&Pawns, Controller](AActor*, bool bPossessed) {
				if (bPossessed) {
					Controller->Possess(Pawns.Target);
				}
			}));

		Controller->Possess(Pawns.Other);
		TestTrue(TEXT("The controller has the last pawn"), Controller->GetPawn() == Pawns.Target);
		TestTrue(TEXT("The binder has the last pawn"), CurrentPawn == Pawns.Target);
	});
	return true;
}

/**
 * Checks that only the pawn of the controller stays possessed if a listener switches to a third pawn when the old pawn is unpossessed.
 * The engine reports the loss of the old pawn first, and then finishes the original switch. The third pawn is lost again.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFNestedUnpossessionTest, "GCF.Possession.NestedUnpossession", GCFGameTestFlags)
bool FGCFNestedUnpossessionTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerController* Controller = Pawns.PlayerController;
		UGameFrameworkComponentManager* Manager = UGameFrameworkComponentManager::GetForActor(Controller);

		const AActor* CurrentPawn = nullptr;
		const TUniquePtr<FGCFControllerPossessionBinder> Binder = FGCFControllerPossessionBinder::CreateBinder(Manager, Controller,
			FGCFBooleanStateSignature::CreateLambda([&CurrentPawn](AActor* Actor, bool bPossessed) { CurrentPawn = bPossessed ? Actor : nullptr; }));
		const TUniquePtr<FGCFPawnPossessionBinder> Redirect = FGCFPawnPossessionBinder::CreateBinder(Manager, Pawns.Attacker,
			FGCFBooleanStateSignature::CreateLambda([&Pawns, Controller](AActor*, bool bPossessed) {
				if (!bPossessed) {
					Controller->Possess(Pawns.Target);
				}
			}));

		Controller->Possess(Pawns.Other);
		TestTrue(TEXT("The controller has the requested pawn"), Controller->GetPawn() == Pawns.Other);
		TestTrue(TEXT("The binder has the requested pawn"), CurrentPawn == Pawns.Other);

		const auto IsPossessed = [](APawn* Pawn) { return UGCFGameFeatureFunctionLibrary::IsFeatureReady(Pawn, GCF::Names::Feature_Pawn_Possessed); };
		TestFalse(TEXT("The old pawn is possessed"), IsPossessed(Pawns.Attacker));
		TestFalse(TEXT("The third pawn is possessed"), IsPossessed(Pawns.Target));
		TestTrue(TEXT("The requested pawn is possessed"), IsPossessed(Pawns.Other));
	});
	return true;
}

/** Checks that only the last pawn is reported if a listener switches to a third pawn and back when the old pawn is lost. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFNestedReturnTest, "GCF.Possession.NestedReturn", GCFGameTestFlags)
bool FGCFNestedReturnTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerController* Controller = Pawns.PlayerController;

		FString Events;
		const TUniquePtr<FGCFControllerPossessionBinder> Binder = FGCFControllerPossessionBinder::CreateBinder(
			UGameFrameworkComponentManager::GetForActor(Controller), Controller,
			FGCFBooleanStateSignature::CreateLambda([&](AActor* Actor, bool bPossessed) {
				Events += bPossessed ? TEXT("+") : TEXT("-");
				Events += Actor == Pawns.Attacker ? TEXT("Attacker ") : Actor == Pawns.Other ? TEXT("Other ") : TEXT("Target ");
				if (!bPossessed && Actor == Pawns.Attacker) {
					SetReplicatedPawn(Controller, Pawns.Target);
					SetReplicatedPawn(Controller, Pawns.Other);
				}
			}));

		Events.Reset();
		SetReplicatedPawn(Controller, Pawns.Other);
		TestEqual(TEXT("Events of the controller"), Events, TEXT("-Attacker +Other "));
	});
	return true;
}

/** Checks that a pawn is not left possessed if a listener releases it while it is handed over to another local player. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFReleaseDuringHandoverTest, "GCF.Possession.ReleaseDuringHandover", GCFGameTestFlags)
bool FGCFReleaseDuringHandoverTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APawn* Pawn = Pawns.Attacker;
		APlayerController* OldController = Pawns.PlayerController;
		APlayerController* NewController = OldController->GetWorld()->SpawnActor<APlayerController>(OldController->GetClass());
		if (!TestNotNull(TEXT("Second controller"), NewController)) {
			return;
		}

		FString PawnEvents;
		const TUniquePtr<FGCFPawnPossessionBinder> Binder = FGCFPawnPossessionBinder::CreateBinder(
			UGameFrameworkComponentManager::GetForActor(Pawn), Pawn,
			FGCFBooleanStateSignature::CreateLambda([&PawnEvents, NewController](AActor*, bool bPossessed) {
				PawnEvents += bPossessed ? TEXT("+") : TEXT("-");
				if (!bPossessed) {
					NewController->UnPossess();
				}
			}));

		SetReplicatedPawn(NewController, Pawn);
		TestNull(TEXT("Pawn of the new controller"), NewController->GetPawn());
		TestEqual(TEXT("Events of the pawn"), PawnEvents, TEXT("-"));
		TestFalse(TEXT("The pawn is possessed"), UGCFGameFeatureFunctionLibrary::IsFeatureReady(Pawn, GCF::Names::Feature_Pawn_Possessed));

		SetReplicatedPawn(OldController, nullptr);
		TestEqual(TEXT("Events of the pawn after the old controller lost it"), PawnEvents, TEXT("-"));
		NewController->Destroy();
	});
	return true;
}

/** Checks that an outdated notification does not clear the state of a pawn that another local player has taken in the meantime. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFTakenWhileReportedTest, "GCF.Possession.TakenWhileReported", GCFGameTestFlags)
bool FGCFTakenWhileReportedTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APawn* Pawn = Pawns.Other;
		APlayerController* FirstController = Pawns.PlayerController;
		APlayerController* SecondController = FirstController->GetWorld()->SpawnActor<APlayerController>(FirstController->GetClass());
		if (!TestNotNull(TEXT("Second controller"), SecondController)) {
			return;
		}

		// Bound last, so it is called before the component that notifies the pawn.
		const TUniquePtr<FGCFDelegateHandle> Handle = UGCFStateFunctionLibrary::BindPossessionScoped(
			FirstController, FOnPossessedPawnChangedNative::FDelegate::CreateLambda([=](APawn*, APawn* NewPawn) {
				if (NewPawn == Pawn) {
					SetReplicatedPawn(FirstController, nullptr);
					SetReplicatedPawn(SecondController, Pawn);
				}
			}));

		SetReplicatedPawn(FirstController, Pawn);
		TestTrue(TEXT("The second controller has the pawn"), SecondController->GetPawn() == Pawn);
		TestTrue(TEXT("The pawn is possessed"), UGCFGameFeatureFunctionLibrary::IsFeatureReady(Pawn, GCF::Names::Feature_Pawn_Possessed));
		SecondController->Destroy();
	});
	return true;
}

/** Checks that a pawn stays possessed if a listener takes it back as soon as the controller loses it. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFTakenBackTest, "GCF.Possession.TakenBack", GCFGameTestFlags)
bool FGCFTakenBackTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APawn* Pawn = Pawns.Attacker;
		APlayerController* Controller = Pawns.PlayerController;

		// Bound last, so it is called before the component that notifies the pawn.
		const TUniquePtr<FGCFDelegateHandle> Handle = UGCFStateFunctionLibrary::BindPossessionScoped(
			Controller, FOnPossessedPawnChangedNative::FDelegate::CreateLambda([=](APawn* OldPawn, APawn* NewPawn) {
				if (OldPawn == Pawn && !NewPawn) {
					Controller->Possess(Pawn);
				}
			}));

		Controller->UnPossess();
		TestTrue(TEXT("The controller has the pawn"), Controller->GetPawn() == Pawn);
		TestTrue(TEXT("The pawn is possessed"), UGCFGameFeatureFunctionLibrary::IsFeatureReady(Pawn, GCF::Names::Feature_Pawn_Possessed));
	});
	return true;
}

/**
 * Checks that a pawn is reported only when the pawn and the controller refer to each other, in both orders of replication.
 * Listeners such as UGameFeatureAction_AddInputBinding use the controller of the pawn when it becomes possessed.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFLinkedBothWaysTest, "GCF.Possession.LinkedBothWays", GCFGameTestFlags)
bool FGCFLinkedBothWaysTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APawn* Pawn = Pawns.Attacker;
		APlayerController* First = Pawns.PlayerController;
		APlayerController* Second = First->GetWorld()->SpawnActor<APlayerController>(First->GetClass());
		if (!TestNotNull(TEXT("Second controller"), Second)) {
			return;
		}

		FString Events;
		const TUniquePtr<FGCFPawnPossessionBinder> Binder = FGCFPawnPossessionBinder::CreateBinder(
			UGameFrameworkComponentManager::GetForActor(Pawn), Pawn,
			FGCFBooleanStateSignature::CreateLambda([&](AActor*, bool bPossessed) {
				Events += !bPossessed ? TEXT("- ") : Pawn->GetController() == First ? TEXT("+First ") : Pawn->GetController() == Second ? TEXT("+Second ") : TEXT("+None ");
			}));

		// The controller learns about the pawn first.
		SetReplicatedPawn(Second, Pawn);
		SetReplicatedPawn(First, nullptr);
		TestEqual(TEXT("Events if the controller is updated first"), Events, TEXT("- +Second "));

		// The pawn learns about the controller first.
		Events.Reset();
		SetReplicatedController(Pawn, First);
		SetReplicatedPawn(First, Pawn);
		SetReplicatedPawn(Second, nullptr);
		TestEqual(TEXT("Events if the pawn is updated first"), Events, TEXT("- +First "));
		Second->Destroy();
	});
	return true;
}

/** Checks that the old player loses a pawn first, even if the new player had it before and is therefore told about the change first. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFHandedBackTest, "GCF.Possession.HandedBack", GCFGameTestFlags)
bool FGCFHandedBackTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APawn* Pawn = Pawns.Other;
		APlayerController* First = Pawns.PlayerController;
		APlayerController* Second = First->GetWorld()->SpawnActor<APlayerController>(First->GetClass());
		if (!TestNotNull(TEXT("Second controller"), Second)) {
			return;
		}

		// The pawn of the second controller is not replicated as null in between if the pawn moves there and back quickly.
		SetReplicatedPawn(Second, Pawn);
		SetReplicatedPawn(First, Pawn);

		FString Events;
		const TUniquePtr<FGCFPawnPossessionBinder> Binder = FGCFPawnPossessionBinder::CreateBinder(
			UGameFrameworkComponentManager::GetForActor(Pawn), Pawn,
			FGCFBooleanStateSignature::CreateLambda([&Events](AActor*, bool bPossessed) { Events += bPossessed ? TEXT("+") : TEXT("-"); }));

		SetReplicatedController(Pawn, Second);
		TestEqual(TEXT("Events of the pawn"), Events, TEXT("-+"));
		TestTrue(TEXT("The pawn is possessed"), UGCFGameFeatureFunctionLibrary::IsFeatureReady(Pawn, GCF::Names::Feature_Pawn_Possessed));

		SetReplicatedPawn(First, nullptr);
		TestEqual(TEXT("Events of the pawn after the first controller was updated"), Events, TEXT("-+"));
		Second->Destroy();
	});
	return true;
}

/** Checks that a listener can release the pawn while it is reported because the pawn has just received its controller. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFReleaseWhenLinkedTest, "GCF.Possession.ReleaseWhenLinked", GCFGameTestFlags)
bool FGCFReleaseWhenLinkedTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerController* Controller = Pawns.PlayerController;
		Controller->UnPossess();

		FString Events;
		const TUniquePtr<FGCFDelegateHandle> Handle = UGCFStateFunctionLibrary::BindPossessionScoped(
			Controller, FOnPossessedPawnChangedNative::FDelegate::CreateLambda([&Events, Controller](APawn*, APawn* NewPawn) {
				Events += NewPawn ? TEXT("+") : TEXT("-");
				if (NewPawn) {
					Controller->UnPossess();
				}
			}));

		SetReplicatedPawn(Controller, Pawns.Other);
		TestEqual(TEXT("Events of the controller"), Events, TEXT("+-"));
		TestFalse(TEXT("The pawn is possessed"), UGCFGameFeatureFunctionLibrary::IsFeatureReady(Pawns.Other, GCF::Names::Feature_Pawn_Possessed));
	});
	return true;
}

/** Checks that a client stops looking through a pawn that another local player has taken. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFHandoverViewTargetTest, "GCF.Possession.HandoverViewTarget", GCFGameTestFlags)
bool FGCFHandoverViewTargetTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerController* First = Pawns.PlayerController;
		APlayerController* Second = First->GetWorld()->SpawnActor<APlayerController>(First->GetClass());
		if (!TestNotNull(TEXT("Second controller"), Second)) {
			return;
		}
		TestTrue(TEXT("The first player looks through the pawn"), First->GetViewTarget() == Pawns.Attacker);

		SetReplicatedPawn(Second, Pawns.Attacker);
		First->SetPawn(nullptr);
		First->ProcessEvent(First->FindFunctionChecked(TEXT("OnRep_Pawn")), nullptr);
		TestTrue(TEXT("The first player no longer looks through the pawn"), First->GetViewTarget() == First);
		Second->Destroy();
	});
	return true;
}

/** Checks that a listener does not miss a change that it makes itself while it is being registered. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFSwitchWhileBindingTest, "GCF.Possession.SwitchWhileBinding", GCFGameTestFlags)
bool FGCFSwitchWhileBindingTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerController* Controller = Pawns.PlayerController;

		const AActor* CurrentPawn = nullptr;
		const TUniquePtr<FGCFControllerPossessionBinder> Binder = FGCFControllerPossessionBinder::CreateBinder(
			UGameFrameworkComponentManager::GetForActor(Controller), Controller,
			FGCFBooleanStateSignature::CreateLambda([&](AActor* Actor, bool bPossessed) {
				CurrentPawn = bPossessed ? Actor : nullptr;
				if (CurrentPawn == Pawns.Attacker) {
					Controller->Possess(Pawns.Other);
				}
			}));
		TestTrue(TEXT("The binder has the new pawn"), CurrentPawn == Pawns.Other);
	});
	return true;
}

/** Checks that listeners that never stop switching pawns cannot freeze the game, and that the next change of any controller repairs the reported state. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFEndlessSwitchTest, "GCF.Possession.EndlessSwitch", GCFGameTestFlags)
bool FGCFEndlessSwitchTest::RunTest(const FString& Parameters)
{
	// The engine notifies the controller twice per call of Possess. The second notification tries again and is stopped, too.
	AddExpectedMessagePlain(TEXT("switch pawns endlessly"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, 2);

	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerController* Controller = Pawns.PlayerController;
		APlayerController* Bystander = Controller->GetWorld()->SpawnActor<APlayerController>(Controller->GetClass());
		if (!TestNotNull(TEXT("Second controller"), Bystander)) {
			return;
		}
		const UGCFControllerPossessionComponent* Component = Controller->FindComponentByClass<UGCFControllerPossessionComponent>();

		// The listener stops by itself, so that the test fails instead of freezing.
		constexpr int32 MaxReports = 100;
		int32 NumReports = 0;
		TUniquePtr<FGCFDelegateHandle> Handle = UGCFStateFunctionLibrary::BindPossessionScoped(
			Controller, FOnPossessedPawnChangedNative::FDelegate::CreateLambda([&](APawn*, APawn* NewPawn) {
				if (++NumReports < MaxReports && NewPawn) {
					Controller->Possess(NewPawn == Pawns.Other ? Pawns.Target : Pawns.Other);
				}
			}), false);

		Controller->Possess(Pawns.Other);
		TestTrue(TEXT("The reports ended before the listener stopped"), NumReports < MaxReports);
		TestNull(TEXT("Reported pawn after the reports were stopped"), Component->GetCurrentPawn());

		Handle.Reset();
		SetReplicatedPawn(Bystander, Pawns.Attacker);
		APawn* CurrentPawn = Controller->GetPawn();
		TestNotNull(TEXT("Pawn of the controller"), CurrentPawn);
		TestTrue(TEXT("The pawn is reported with the next change of another controller"), Component->GetCurrentPawn() == CurrentPawn);
		TestTrue(TEXT("The pawn is possessed"), UGCFGameFeatureFunctionLibrary::IsFeatureReady(CurrentPawn, GCF::Names::Feature_Pawn_Possessed));

		Controller->UnPossess();
		TestNull(TEXT("Reported pawn after leaving it"), Component->GetCurrentPawn());
		Bystander->Destroy();
	});
	return true;
}

/** Checks the order of the reports if two controllers take a pawn from each other endlessly. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFEndlessHandoverTest, "GCF.Possession.EndlessHandover", GCFGameTestFlags)
bool FGCFEndlessHandoverTest::RunTest(const FString& Parameters)
{
	AddExpectedMessagePlain(TEXT("switch pawns endlessly"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, 1);

	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APawn* Pawn = Pawns.Other;
		APlayerController* First = Pawns.PlayerController;
		APlayerController* Second = First->GetWorld()->SpawnActor<APlayerController>(First->GetClass());
		if (!TestNotNull(TEXT("Second controller"), Second)) {
			return;
		}
		First->UnPossess();

		constexpr int32 MaxReports = 100;
		int32 NumReports = 0;
		bool bHandOver = true;
		bool bInOrder = true;
		const APlayerController* Holder = nullptr;
		const auto Follow = [&](APlayerController* Controller, APlayerController* NextController) {
			return UGCFStateFunctionLibrary::BindPossessionScoped(
				Controller, FOnPossessedPawnChangedNative::FDelegate::CreateLambda([&, Controller, NextController](APawn*, APawn* NewPawn) {
					// A gain needs a free pawn, and a loss has to come from the holder.
					bInOrder &= Holder == (NewPawn ? nullptr : Controller);
					Holder = NewPawn ? Controller : nullptr;
					if (++NumReports < MaxReports && NewPawn && bHandOver) {
						SetReplicatedPawn(Controller, nullptr);
						SetReplicatedPawn(NextController, NewPawn);
					}
				}), false);
		};
		const TUniquePtr<FGCFDelegateHandle> FirstHandle = Follow(First, Second);
		const TUniquePtr<FGCFDelegateHandle> SecondHandle = Follow(Second, First);

		SetReplicatedPawn(First, Pawn);
		TestTrue(TEXT("The reports ended before the listeners stopped"), NumReports < MaxReports);
		TestNull(TEXT("Reported holder after the reports were stopped"), Holder);

		bHandOver = false;
		SetReplicatedPawn(First, nullptr);
		SetReplicatedPawn(Second, Pawn);
		TestTrue(TEXT("The next holder is reported"), Holder == Second);
		TestTrue(TEXT("The pawn was never reported by two controllers, and every gain followed a loss"), bInOrder);
		Second->Destroy();
	});
	return true;
}

/** Checks that the protection against endless switching does not affect a pawn that passes through many controllers in one call. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFManyControllersTest, "GCF.Possession.ManyControllers", GCFGameTestFlags)
bool FGCFManyControllersTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APawn* Pawn = Pawns.Attacker;
		UWorld* World = Pawns.PlayerController->GetWorld();

		constexpr int32 NumControllers = 40;
		TArray<APlayerController*> Controllers;
		for (int32 Index = 0; Index < NumControllers; ++Index) {
			Controllers.Add(World->SpawnActor<APlayerController>(Pawns.PlayerController->GetClass()));
		}
		if (!TestFalse(TEXT("A controller is missing"), Controllers.Contains(nullptr))) {
			return;
		}

		int32 NumGains = 0;
		TArray<TUniquePtr<FGCFDelegateHandle>> Handles;
		for (int32 Index = 0; Index < NumControllers; ++Index) {
			APlayerController* Controller = Controllers[Index];
			APlayerController* NextController = Controllers.IsValidIndex(Index + 1) ? Controllers[Index + 1] : nullptr;
			Handles.Add(UGCFStateFunctionLibrary::BindPossessionScoped(
				Controller, FOnPossessedPawnChangedNative::FDelegate::CreateLambda([&NumGains, Controller, NextController](APawn*, APawn* NewPawn) {
					NumGains += NewPawn ? 1 : 0;
					if (NewPawn && NextController) {
						SetReplicatedPawn(Controller, nullptr);
						SetReplicatedPawn(NextController, NewPawn);
					}
				}), false));
		}

		SetReplicatedPawn(Controllers[0], Pawn);
		TestEqual(TEXT("Number of controllers that reported the pawn"), NumGains, NumControllers);
		TestTrue(TEXT("The last controller reports the pawn"),
			Controllers.Last()->FindComponentByClass<UGCFControllerPossessionComponent>()->GetCurrentPawn() == Pawn);

		Handles.Reset();
		for (APlayerController* Controller : Controllers) {
			Controller->Destroy();
		}
	});
	return true;
}

/** Checks that a pawn follows the team of its controller only once if the controller possesses it again. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFPossessTwiceTest, "GCF.Possession.PossessTwice", GCFGameTestFlags)
bool FGCFPossessTwiceTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerController* Controller = Pawns.PlayerController;
		IGCFTeamAgentInterface* TeamProvider = Cast<IGCFTeamAgentInterface>(Controller);
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AGCFCharacter* Character = Controller->GetWorld()->SpawnActor<AGCFCharacter>(SpawnParameters);
		AGCFPawn* SimplePawn = Controller->GetWorld()->SpawnActor<AGCFPawn>(SpawnParameters);
		if (!TestNotNull(TEXT("Team of the controller"), TeamProvider) || !TestNotNull(TEXT("Character"), Character) || !TestNotNull(TEXT("Pawn that is not a character"), SimplePawn)) {
			return;
		}

		// An ensure is reported only once per run, so count the bindings.
		const auto CountBindings = [TeamProvider](const APawn* Pawn) {
			int32 Count = 0;
			for (const UObject* Object : TeamProvider->GetTeamChangedDelegateChecked().GetAllObjects()) {
				Count += Object == Pawn ? 1 : 0;
			}
			return Count;
		};

		for (APawn* Pawn : TArray<APawn*>{ Character, SimplePawn }) {
			Controller->Possess(Pawn);
			Controller->Possess(Pawn);
			TestEqual(FString::Printf(TEXT("Bindings of %s after it was possessed twice"), *Pawn->GetClass()->GetName()), CountBindings(Pawn), 1);

			Controller->UnPossess();
			TestEqual(FString::Printf(TEXT("Bindings of %s after it was left"), *Pawn->GetClass()->GetName()), CountBindings(Pawn), 0);

			// The listener possesses the new pawn as soon as the old one is lost. The engine then finishes the original switch.
			Controller->Possess(Pawns.Other);
			const TUniquePtr<FGCFDelegateHandle> Handle = UGCFStateFunctionLibrary::BindPossessionScoped(
				Controller, FOnPossessedPawnChangedNative::FDelegate::CreateLambda([&Pawns, Controller, Pawn](APawn* OldPawn, APawn* NewPawn) {
					if (OldPawn == Pawns.Other && !NewPawn) {
						Controller->Possess(Pawn);
					}
				}), false);
			Controller->Possess(Pawn);
			TestTrue(TEXT("The controller has the pawn"), Controller->GetPawn() == Pawn);
			TestEqual(FString::Printf(TEXT("Bindings of %s after a listener possessed it first"), *Pawn->GetClass()->GetName()), CountBindings(Pawn), 1);
		}
		Character->Destroy();
		SimplePawn->Destroy();
	});
	return true;
}

/** Checks that the binders of a controller warn if it cannot report its pawn. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFControllerWithoutTrackerTest, "GCF.Possession.ControllerWithoutTracker", GCFGameTestFlags)
bool FGCFControllerWithoutTrackerTest::RunTest(const FString& Parameters)
{
	AddExpectedMessagePlain(TEXT("has no UGCFControllerPossessionComponent"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);

	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		AAIController* AI = Pawns.Other->GetWorld()->SpawnActor<AAIController>();
		AI->Possess(Pawns.Other);

		UGameFrameworkComponentManager* Manager = UGameFrameworkComponentManager::GetForActor(AI);
		FGCFControllerPossessionBinder::CreateBinder(Manager, AI, FGCFBooleanStateSignature());
		FGCFPossessedPawnReadyStateBinder::CreateBinder(Manager, AI, FGCFOnPawnReadyStateChangedNative::FDelegate());
		AI->Destroy();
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
