// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/GCFCameraComponent.h"
#include "Camera/GCFCameraModeStack.h"
#include "Camera/Mode/GCFCameraMode.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
constexpr float ShortFrame = 0.001f;
constexpr float LongFrame = 100.0f; // Long enough to finish every interpolation and blend.
constexpr float Tolerance = 1.0f;
const FVector FarAway(0.0f, 0.0f, 1000.0f);

TSubclassOf<UGCFCameraMode> LoadThirdPerson()
{
	return LoadClass<UGCFCameraMode>(nullptr, TEXT("/Game/DataAssets/Camera/BP_CameraMode_ThirdPerson.BP_CameraMode_ThirdPerson_C"));
}

TSubclassOf<UGCFCameraMode> LoadTopDown()
{
	return LoadClass<UGCFCameraMode>(nullptr, TEXT("/Game/DataAssets/Camera/BP_CameraMode_TopDown.BP_CameraMode_TopDown_C"));
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraFirstUpdateTest, "GCF.Camera.FirstUpdate", GCFGameTestFlags)
bool FGCFCameraFirstUpdateTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		const TSubclassOf<UGCFCameraMode> ThirdPerson = LoadThirdPerson();
		const TSubclassOf<UGCFCameraMode> TopDown = LoadTopDown();
		if (!TestNotNull(TEXT("Third person mode"), ThirdPerson.Get()) || !TestNotNull(TEXT("Top down mode"), TopDown.Get())) {
			return;
		}
		UGCFCameraModeStack* Stack = NewObject<UGCFCameraModeStack>(UGCFCameraComponent::FindCameraComponent(Pawns.Attacker));
		FGCFCameraModeView View;

		// The third person mode smooths the height of the camera by default.
		auto GetErrorOfFirstUpdate = [Stack, &View]() {
			Stack->EvaluateStack(ShortFrame, View);
			const FVector First = Stack->GetTopStackMode()->GetCameraModeView().Location;
			Stack->EvaluateStack(LongFrame, View);
			return static_cast<float>(FVector::Distance(First, Stack->GetTopStackMode()->GetCameraModeView().Location));
		};

		Stack->ActivateStack();
		Stack->PushCameraMode(ThirdPerson);
		TestEqual(TEXT("A new mode starts at the target"), GetErrorOfFirstUpdate(), 0.0f, Tolerance);

		Stack->PushCameraMode(TopDown);
		Stack->EvaluateStack(LongFrame, View);
		Pawns.Attacker->SetActorLocation(Pawns.Attacker->GetActorLocation() + FarAway);
		Stack->PushCameraMode(ThirdPerson);
		TestEqual(TEXT("A mode that is used again starts at the target"), GetErrorOfFirstUpdate(), 0.0f, Tolerance);
		Stack->DeactivateStack();
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraPossessAgainTest, "GCF.Camera.PossessAgain", GCFGameTestFlags)
bool FGCFCameraPossessAgainTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerCameraManager* CameraManager = Pawns.PlayerController->PlayerCameraManager;
		CameraManager->UpdateCamera(LongFrame);

		Pawns.PlayerController->Possess(Pawns.Other);
		CameraManager->UpdateCamera(LongFrame);
		Pawns.Attacker->SetActorLocation(Pawns.Attacker->GetActorLocation() + FarAway);
		Pawns.PlayerController->Possess(Pawns.Attacker);

		CameraManager->UpdateCamera(ShortFrame);
		const FVector First = CameraManager->GetCameraLocation();
		CameraManager->UpdateCamera(LongFrame);
		TestEqual(TEXT("The camera starts at the pawn"), static_cast<float>(FVector::Distance(First, CameraManager->GetCameraLocation())), 0.0f, Tolerance);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraStackChangedTest, "GCF.Camera.StackChanged", GCFGameTestFlags)
bool FGCFCameraStackChangedTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		const TSubclassOf<UGCFCameraMode> ThirdPerson = LoadThirdPerson();
		const TSubclassOf<UGCFCameraMode> TopDown = LoadTopDown();
		if (!TestNotNull(TEXT("Third person mode"), ThirdPerson.Get()) || !TestNotNull(TEXT("Top down mode"), TopDown.Get())) {
			return;
		}
		UGCFCameraModeStack* Stack = NewObject<UGCFCameraModeStack>(UGCFCameraComponent::FindCameraComponent(Pawns.Attacker));
		int32 Count = 0;
		Stack->OnStackChanged.AddLambda([&Count]() { ++Count; });

		Stack->PushCameraMode(ThirdPerson);
		Stack->PushCameraMode(TopDown);
		TestEqual(TEXT("New modes are notified"), Count, 2);

		// Both modes are still in the stack, because the blend has not finished.
		Stack->PushCameraMode(ThirdPerson);
		TestEqual(TEXT("A mode that returns to the top is notified"), Count, 3);
		Stack->PushCameraMode(ThirdPerson);
		TestEqual(TEXT("The mode at the top is not notified again"), Count, 3);
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
