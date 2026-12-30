// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/GCFAbilitySystemComponent.h"
#include "Camera/GCFCameraComponent.h"
#include "Camera/GCFCameraModeStack.h"
#include "Camera/Mode/GCFCameraMode.h"
#include "Camera/PlayerCameraManager.h"
#include "GCFTestAbilities.h"
#include "GCFTestCameraModes.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Messages/GCFGameplayMessages.h"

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

namespace
{
/** Gives the tests access to the mode that the camera uses. */
struct FGCFCameraAccess : UGCFCameraComponent
{
	static UGCFCameraMode* GetTopMode(UGCFCameraComponent& Camera) { return (Camera.*(&FGCFCameraAccess::CameraModeStack))->GetTopStackMode(); }
};

bool Uses(UGCFCameraComponent* Camera, TSubclassOf<UGCFCameraMode> Mode, const AActor* Target = nullptr)
{
	const UGCFCameraMode* TopMode = FGCFCameraAccess::GetTopMode(*Camera);
	return TopMode && TopMode->GetClass() == Mode && TopMode->HasTargetActor(Target);
}

FVector UpdateView(UGCFCameraComponent* Camera, float DeltaTime)
{
	FMinimalViewInfo View;
	static_cast<UCameraComponent*>(Camera)->GetCameraView(DeltaTime, View);
	return View.Location;
}

FGCFCameraModeRequest MakeRequest(TSubclassOf<UGCFCameraMode> Mode, AActor* Target = nullptr, int32 Priority = 0, bool bApplyPolicy = true)
{
	FGCFCameraModeRequest Request;
	Request.CameraMode = Mode;
	Request.TargetActor = Target;
	Request.Priority = Priority;
	Request.bApplyPolicy = bApplyPolicy;
	return Request;
}
} // namespace

/** Checks that a mode that is added while another one is removed blends from the mode that was visible. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraAddOnDeactivationTest, "GCF.Camera.AddOnDeactivation", GCFGameTestFlags)
bool FGCFCameraAddOnDeactivationTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Attacker);
		const TSubclassOf<UGCFCameraMode> Mode = UGCFTestCameraMode::StaticClass();
		const FVector Own = Pawns.Attacker->GetPawnViewLocation();
		const FVector Visible = Pawns.Other->GetPawnViewLocation();

		const TUniquePtr<FGCFDelegateHandle> Hidden = Camera->AddCameraModeScoped(MakeRequest(UGCFTestCameraMode_Callback::StaticClass(), Pawns.Target));
		UpdateView(Camera, LongFrame);
		TUniquePtr<FGCFDelegateHandle> Added;
		UGCFTestCameraMode_Callback* HiddenMode = CastChecked<UGCFTestCameraMode_Callback>(FGCFCameraAccess::GetTopMode(*Camera));
		HiddenMode->OnDeactivated = [&]() {
			Added = Camera->AddCameraModeScoped(MakeRequest(Mode));
		};

		const TUniquePtr<FGCFDelegateHandle> Next = Camera->AddCameraModeScoped(MakeRequest(Mode, Pawns.Other));
		UpdateView(Camera, LongFrame);
		TestTrue(TEXT("The mode was added"), Added.IsValid() && Uses(Camera, Mode));
		const FVector View = UpdateView(Camera, 0.25f);
		TestEqual(TEXT("Distance to a quarter of the way"), static_cast<float>(FVector::Distance(View, FMath::Lerp(Visible, Own, 0.25f))), 0.0f, Tolerance);
		HiddenMode->OnDeactivated = nullptr;
	});
	return true;
}

/** Checks that modes that add themselves again when they are removed do not freeze the game. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraDeactivationLoopTest, "GCF.Camera.DeactivationLoop", GCFGameTestFlags)
bool FGCFCameraDeactivationLoopTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraModeStack* Stack = NewObject<UGCFCameraModeStack>(UGCFCameraComponent::FindCameraComponent(Pawns.Attacker));
		const TSubclassOf<UGCFCameraMode> Mode = UGCFTestCameraMode_Callback::StaticClass();
		constexpr int32 TooManyRemovals = 100;
		int32 Count = 0;

		Stack->ActivateStack();
		for (AActor* Target : { Pawns.Target, Pawns.Other }) {
			Stack->PushCameraMode(Mode, Target);
			CastChecked<UGCFTestCameraMode_Callback>(Stack->GetTopStackMode())->OnDeactivated = [&Count, Stack, Mode, Target]() {
				// Stops at some point, so that the test fails instead of freezing.
				if (++Count < TooManyRemovals) {
					Stack->PushCameraMode(Mode, Target);
				}
			};
		}

		FGCFCameraModeView View;
		Stack->EvaluateStack(ShortFrame, View);
		TestEqual(TEXT("Modes removed in one update"), Count, 1);
	});
	return true;
}

/** Checks which mode is used when several are added, and removed in another order. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraRequestOrderTest, "GCF.Camera.RequestOrder", GCFGameTestFlags)
bool FGCFCameraRequestOrderTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Attacker);
		const TSubclassOf<UGCFCameraMode> Mode = UGCFTestCameraMode::StaticClass();
		const TSubclassOf<UGCFCameraMode> Default = FGCFCameraAccess::GetTopMode(*Camera)->GetClass();

		TUniquePtr<FGCFDelegateHandle> Low = Camera->AddCameraModeScoped(MakeRequest(Mode, Pawns.Target));
		TestTrue(TEXT("The added mode is used"), Uses(Camera, Mode, Pawns.Target));
		TUniquePtr<FGCFDelegateHandle> High = Camera->AddCameraModeScoped(MakeRequest(Mode, Pawns.Other, 10));
		TestTrue(TEXT("The higher priority is used"), Uses(Camera, Mode, Pawns.Other));
		const FGCFCameraModeHandle Newer = Camera->AddCameraMode(MakeRequest(Mode));
		TestTrue(TEXT("A lower priority does not replace it"), Uses(Camera, Mode, Pawns.Other));

		High.Reset();
		TestTrue(TEXT("The newer one of the same priority is used"), Uses(Camera, Mode));
		Low.Reset();
		TestTrue(TEXT("Removing an unused mode changes nothing"), Uses(Camera, Mode));

		// The default mode is no longer in the stack after the blend.
		UpdateView(Camera, LongFrame);
		Camera->RemoveCameraMode(Newer);
		TestTrue(TEXT("The default mode is used again"), Uses(Camera, Default));
		Camera->RemoveCameraMode(Newer);
		TestTrue(TEXT("Removing a mode twice changes nothing"), Uses(Camera, Default));

		AddExpectedMessagePlain(TEXT("ignored a request"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
		TestFalse(TEXT("A request without a mode is valid"), Camera->AddCameraMode(FGCFCameraModeRequest()).IsValid());
	});
	return true;
}

/** Checks the view while the camera blends between two targets with the same mode, and back again before the blend has finished. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraTargetBlendTest, "GCF.Camera.TargetBlend", GCFGameTestFlags)
bool FGCFCameraTargetBlendTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Attacker);
		const TSubclassOf<UGCFCameraMode> Mode = UGCFTestCameraMode::StaticClass();
		const FVector A = Pawns.Target->GetPawnViewLocation();
		const FVector B = Pawns.Other->GetPawnViewLocation();
		const auto TestLocation = [this](const TCHAR* What, const FVector& Actual, const FVector& Expected) {
			TestEqual(What, static_cast<float>(FVector::Distance(Actual, Expected)), 0.0f, Tolerance);
		};

		const TUniquePtr<FGCFDelegateHandle> First = Camera->AddCameraModeScoped(MakeRequest(Mode, Pawns.Target));
		TestLocation(TEXT("Distance to the first target"), UpdateView(Camera, LongFrame), A);

		TUniquePtr<FGCFDelegateHandle> Second = Camera->AddCameraModeScoped(MakeRequest(Mode, Pawns.Other));
		TestLocation(TEXT("Distance to a quarter of the way"), UpdateView(Camera, 0.25f), FMath::Lerp(A, B, 0.25f));

		// Going back continues from the current view: 75% of the first target is left, so 85% after 0.1 seconds.
		Second.Reset();
		TestLocation(TEXT("Distance after going back"), UpdateView(Camera, 0.1f), FMath::Lerp(A, B, 0.15f));
		TestLocation(TEXT("Distance to the first target at the end"), UpdateView(Camera, LongFrame), A);
	});
	return true;
}

/** Checks that the view does not jump if a mode returns to the top while it, and the mode above it, are still blending. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraReturnWhileBlendingTest, "GCF.Camera.ReturnWhileBlending", GCFGameTestFlags)
bool FGCFCameraReturnWhileBlendingTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Attacker);
		const TSubclassOf<UGCFCameraMode> Mode = UGCFTestCameraMode::StaticClass();

		const TUniquePtr<FGCFDelegateHandle> Bottom = Camera->AddCameraModeScoped(MakeRequest(Mode));
		UpdateView(Camera, LongFrame);
		const TUniquePtr<FGCFDelegateHandle> Middle = Camera->AddCameraModeScoped(MakeRequest(Mode, Pawns.Target));
		UpdateView(Camera, 0.5f);
		TUniquePtr<FGCFDelegateHandle> Top = Camera->AddCameraModeScoped(MakeRequest(Mode, Pawns.Other));
		const FVector Before = UpdateView(Camera, 0.25f);

		Top.Reset();
		TestTrue(TEXT("The mode in the middle is used"), Uses(Camera, Mode, Pawns.Target));
		TestEqual(TEXT("Distance that the view jumps"), static_cast<float>(FVector::Distance(UpdateView(Camera, 0.0f), Before)), 0.0f, Tolerance);
		const FVector End = Pawns.Target->GetPawnViewLocation();
		TestEqual(TEXT("Distance to the target at the end"), static_cast<float>(FVector::Distance(UpdateView(Camera, LongFrame), End)), 0.0f, Tolerance);
	});
	return true;
}

/** Checks that the camera blends back from the last view if its target is destroyed. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraTargetDestroyedTest, "GCF.Camera.TargetDestroyed", GCFGameTestFlags)
bool FGCFCameraTargetDestroyedTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Attacker);
		const TSubclassOf<UGCFCameraMode> Mode = UGCFTestCameraMode::StaticClass();
		const FVector Own = Pawns.Attacker->GetPawnViewLocation();
		const FVector Lost = Pawns.Other->GetPawnViewLocation();

		const TUniquePtr<FGCFDelegateHandle> Base = Camera->AddCameraModeScoped(MakeRequest(Mode));
		TUniquePtr<FGCFDelegateHandle> Focus = Camera->AddCameraModeScoped(MakeRequest(Mode, Pawns.Other));
		UpdateView(Camera, LongFrame);

		Pawns.Other->Destroy();
		const FVector View = UpdateView(Camera, 0.25f);
		TestEqual(TEXT("Distance to a quarter of the way back"), static_cast<float>(FVector::Distance(View, FMath::Lerp(Lost, Own, 0.25f))), 0.0f, Tolerance);
		TestTrue(TEXT("The mode below is used"), Uses(Camera, Mode));
		Focus.Reset();
		TestTrue(TEXT("The late removal changes nothing"), Uses(Camera, Mode));
	});
	return true;
}

/** Checks when the policy is notified, and that the last notification is right if a listener changes the mode. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraRequestPolicyTest, "GCF.Camera.RequestPolicy", GCFGameTestFlags)
bool FGCFCameraRequestPolicyTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Attacker);
		UGameplayMessageSubsystem& Messages = UGameplayMessageSubsystem::Get(Camera->GetWorld());
		const TUniquePtr<FGCFDelegateHandle> Base = Camera->AddCameraModeScoped(MakeRequest(UGCFTestCameraMode::StaticClass()));
		const TSubclassOf<UGCFCameraMode> CursorMode = UGCFTestCameraMode_Cursor::StaticClass();

		FString Events;
		FGameplayMessageListenerHandle Listener = Messages.RegisterListener<FGCFPolicyChangedCursorMessage>(GCFGameplayTags::Message_PolicyChange_Cursor,
			[&Events](FGameplayTag, const FGCFPolicyChangedCursorMessage& Message) { Events += Message.bShowCursor ? TEXT("+") : TEXT("-"); });

		TUniquePtr<FGCFDelegateHandle> Handle = Camera->AddCameraModeScoped(MakeRequest(CursorMode, Pawns.Other, 0, false));
		TestTrue(TEXT("The view changes"), Uses(Camera, CursorMode, Pawns.Other));
		Handle.Reset();
		TestEqual(TEXT("Notifications for a mode that only changes the view"), Events, TEXT(""));

		Handle = Camera->AddCameraModeScoped(MakeRequest(CursorMode));
		TestEqual(TEXT("Notifications for a mode with the same tag and another policy"), Events, TEXT("+"));
		const TUniquePtr<FGCFDelegateHandle> ViewOnly = Camera->AddCameraModeScoped(MakeRequest(UGCFTestCameraMode::StaticClass(), Pawns.Other, 10, false));
		TestEqual(TEXT("The policy of the mode below stays"), Events, TEXT("+"));
		Handle.Reset();
		TestEqual(TEXT("The policy changes although the view stays"), Events, TEXT("+-"));

		// The message about the mode is sent before the one about the cursor.
		Events.Reset();
		FGCFCameraModeHandle Nested;
		bool bSwitch = true;
		FGameplayMessageListenerHandle Switcher = Messages.RegisterListener<FGCFCameraModeChangedMessage>(GCFGameplayTags::Message_Camera_ModeChange,
			[&](FGameplayTag, const FGCFCameraModeChangedMessage&) {
				if (bSwitch) {
					bSwitch = false;
					Nested = Camera->AddCameraMode(MakeRequest(UGCFTestCameraMode::StaticClass(), nullptr, 30));
				}
			});
		Handle = Camera->AddCameraModeScoped(MakeRequest(CursorMode, nullptr, 20));
		TestEqual(TEXT("The last notification belongs to the last mode"), Events, TEXT("+-"));

		Switcher.Unregister();
		Listener.Unregister();
		Camera->RemoveCameraMode(Nested);
	});
	return true;
}

/** Checks that a listener that changes the mode on every notification does not freeze the game. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraPolicyLoopTest, "GCF.Camera.PolicyLoop", GCFGameTestFlags)
bool FGCFCameraPolicyLoopTest::RunTest(const FString& Parameters)
{
	AddExpectedError(TEXT("stopped notifying the policy"), EAutomationExpectedErrorFlags::Contains, 1);

	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Attacker);
		UGameplayMessageSubsystem& Messages = UGameplayMessageSubsystem::Get(Camera->GetWorld());
		const TSubclassOf<UGCFCameraMode> CursorMode = UGCFTestCameraMode_Cursor::StaticClass();
		const TSubclassOf<UGCFCameraMode> NoCursorMode = UGCFTestCameraMode::StaticClass();
		const TUniquePtr<FGCFDelegateHandle> Base = Camera->AddCameraModeScoped(MakeRequest(NoCursorMode));

		constexpr int32 TooManyNotifications = 100;
		int32 Count = 0;
		TUniquePtr<FGCFDelegateHandle> Toggled;
		FGameplayMessageListenerHandle Toggler = Messages.RegisterListener<FGCFCameraModeChangedMessage>(GCFGameplayTags::Message_Camera_ModeChange,
			[&](FGameplayTag, const FGCFCameraModeChangedMessage&) {
				// Stops at some point, so that the test fails instead of freezing.
				if (++Count >= TooManyNotifications) {
					return;
				}
				if (Toggled) {
					Toggled.Reset();
				} else {
					Toggled = Camera->AddCameraModeScoped(MakeRequest(NoCursorMode));
				}
			});
		TUniquePtr<FGCFDelegateHandle> Handle = Camera->AddCameraModeScoped(MakeRequest(CursorMode));
		TestTrue(TEXT("The notifications stop"), Count < TooManyNotifications);
		Toggler.Unregister();
		Toggled.Reset();
		Handle.Reset();

		// The camera still works afterwards.
		bool bShowsCursor = false;
		FGameplayMessageListenerHandle Listener = Messages.RegisterListener<FGCFPolicyChangedCursorMessage>(GCFGameplayTags::Message_PolicyChange_Cursor,
			[&bShowsCursor](FGameplayTag, const FGCFPolicyChangedCursorMessage& Message) { bShowsCursor = Message.bShowCursor; });
		Handle = Camera->AddCameraModeScoped(MakeRequest(CursorMode));
		TestTrue(TEXT("The policy of a mode that is added later"), bShowsCursor);
		Handle.Reset();
		TestFalse(TEXT("The policy after the mode is removed"), bShowsCursor);
		Listener.Unregister();
	});
	return true;
}

/** Checks modes that are added while the player does not control the pawn, and handles that outlive the camera. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraRequestLifetimeTest, "GCF.Camera.RequestLifetime", GCFGameTestFlags)
bool FGCFCameraRequestLifetimeTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		const TSubclassOf<UGCFCameraMode> Mode = UGCFTestCameraMode::StaticClass();

		// The camera of this pawn has never been used.
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Other);
		TUniquePtr<FGCFDelegateHandle> Handle = Camera->AddCameraModeScoped(MakeRequest(Mode, Pawns.Target));
		TestNull(TEXT("Mode of a pawn that is not controlled"), FGCFCameraAccess::GetTopMode(*Camera));

		Pawns.PlayerController->Possess(Pawns.Other);
		TestTrue(TEXT("The mode is used when the player gets the pawn"), Uses(Camera, Mode, Pawns.Target));

		Pawns.PlayerController->Possess(Pawns.Attacker);
		Handle.Reset();
		Pawns.PlayerController->Possess(Pawns.Other);
		TestFalse(TEXT("The mode is used after it was removed in the meantime"), Uses(Camera, Mode, Pawns.Target));

		Handle = Camera->AddCameraModeScoped(MakeRequest(Mode));
		Pawns.PlayerController->Possess(Pawns.Attacker);
		Pawns.Other->Destroy();
		Handle.Reset();
	});
	return true;
}

namespace
{
/** Gives the pawn a new test ability and activates it. Returns null if this fails. */
UGCFTestAbility* ActivateTestAbility(APawn* Pawn)
{
	UAbilitySystemComponent* ASC = FGCFTestPawns::GetASC(Pawn);
	const FGameplayAbilitySpecHandle Handle = ASC->GiveAbility(FGameplayAbilitySpec(UGCFTestAbility::StaticClass(), 1));
	if (!ASC->TryActivateAbility(Handle)) {
		return nullptr;
	}
	return Cast<UGCFTestAbility>(ASC->FindAbilitySpecFromHandle(Handle)->GetPrimaryInstance());
}
} // namespace

/** Checks that the camera mode of an ability is removed when the ability ends, in every way it can end. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraAbilityEndTest, "GCF.Camera.AbilityEnd", GCFGameTestFlags)
bool FGCFCameraAbilityEndTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Attacker);
		UAbilitySystemComponent* ASC = FGCFTestPawns::GetASC(Pawns.Attacker);
		const TSubclassOf<UGCFCameraMode> Mode = UGCFTestCameraMode::StaticClass();
		const TSubclassOf<UGCFCameraMode> Default = FGCFCameraAccess::GetTopMode(*Camera)->GetClass();

		const TPair<const TCHAR*, TFunction<void(UGCFTestAbility&)>> WaysToEnd[] = {
			{ TEXT("The mode is cleared"), [](UGCFTestAbility& Ability) { Ability.ClearCameraMode(); } },
			{ TEXT("The ability ends"), [](UGCFTestAbility& Ability) { Ability.Finish(); } },
			{ TEXT("The ability is canceled"), [ASC](UGCFTestAbility& Ability) { ASC->CancelAbilityHandle(Ability.GetCurrentAbilitySpecHandle()); } },
			{ TEXT("The ability is removed"), [ASC](UGCFTestAbility& Ability) { ASC->ClearAbility(Ability.GetCurrentAbilitySpecHandle()); } },
		};
		for (const auto& [What, End] : WaysToEnd) {
			UGCFTestAbility* Ability = ActivateTestAbility(Pawns.Attacker);
			if (!TestNotNull(TEXT("Ability"), Ability)) {
				return;
			}
			// The ability may use its own end event for something else.
			Ability->OnGameplayAbilityEnded.AddWeakLambda(Ability, [](UGameplayAbility*) {});
			Ability->SetCameraMode(MakeRequest(Mode, Pawns.Target));
			TestTrue(FString::Printf(TEXT("%s: the mode is used before"), What), Uses(Camera, Mode, Pawns.Target));
			End(*Ability);
			TestTrue(FString::Printf(TEXT("%s: the default mode is used after"), What), Uses(Camera, Default));
		}
	});
	return true;
}

/** Checks an ability that changes its mode, and two abilities that use the camera at the same time. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraAbilityReplaceTest, "GCF.Camera.AbilityReplace", GCFGameTestFlags)
bool FGCFCameraAbilityReplaceTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Attacker);
		const TSubclassOf<UGCFCameraMode> Mode = UGCFTestCameraMode::StaticClass();
		const TSubclassOf<UGCFCameraMode> Default = FGCFCameraAccess::GetTopMode(*Camera)->GetClass();
		const FVector A = Pawns.Target->GetPawnViewLocation();
		const FVector B = Pawns.Other->GetPawnViewLocation();

		UGCFTestAbility* First = ActivateTestAbility(Pawns.Attacker);
		UGCFTestAbility* Second = ActivateTestAbility(Pawns.Attacker);
		if (!TestNotNull(TEXT("First ability"), First) || !TestNotNull(TEXT("Second ability"), Second)) {
			return;
		}

		First->SetCameraMode(MakeRequest(Mode, Pawns.Target));
		UpdateView(Camera, LongFrame);
		First->SetCameraMode(MakeRequest(Mode, Pawns.Other));
		const FVector View = UpdateView(Camera, 0.25f);
		TestEqual(TEXT("Distance to a quarter of the way to the new target"), static_cast<float>(FVector::Distance(View, FMath::Lerp(A, B, 0.25f))), 0.0f, Tolerance);

		Second->SetCameraMode(MakeRequest(Mode));
		TestTrue(TEXT("The newer ability is used"), Uses(Camera, Mode));
		Second->Finish();
		TestTrue(TEXT("The mode of the older ability is used again"), Uses(Camera, Mode, Pawns.Other));
		First->Finish();
		TestTrue(TEXT("The replaced mode is not used again"), Uses(Camera, Default));
	});
	return true;
}

/** Checks that the mode is removed from the pawn that got it, although the player has another pawn by then. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraAbilitySwitchPawnTest, "GCF.Camera.AbilitySwitchPawn", GCFGameTestFlags)
bool FGCFCameraAbilitySwitchPawnTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Attacker);
		UGCFCameraComponent* OtherCamera = UGCFCameraComponent::FindCameraComponent(Pawns.Other);
		const TSubclassOf<UGCFCameraMode> Mode = UGCFTestCameraMode::StaticClass();
		const TSubclassOf<UGCFCameraMode> Default = FGCFCameraAccess::GetTopMode(*Camera)->GetClass();

		UGCFTestAbility* Ability = ActivateTestAbility(Pawns.Attacker);
		if (!TestNotNull(TEXT("Ability"), Ability)) {
			return;
		}
		Ability->SetCameraMode(MakeRequest(Mode, Pawns.Target));

		Pawns.PlayerController->Possess(Pawns.Other);
		TestTrue(TEXT("The new pawn uses its own mode"), Uses(OtherCamera, Default));
		Ability->Finish();
		Pawns.PlayerController->Possess(Pawns.Attacker);
		TestTrue(TEXT("The first pawn uses its default mode again"), Uses(Camera, Default));
	});
	return true;
}

/** Checks that no mode is left if it is set while the ability is ending, or if a listener ends the ability at that moment. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraAbilitySetWhileEndingTest, "GCF.Camera.AbilitySetWhileEnding", GCFGameTestFlags)
bool FGCFCameraAbilitySetWhileEndingTest::RunTest(const FString& Parameters)
{
	AddExpectedMessagePlain(TEXT("ignored a camera mode"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);

	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Attacker);
		const FGCFCameraModeRequest Request = MakeRequest(UGCFTestCameraMode_Cursor::StaticClass());
		const TSubclassOf<UGCFCameraMode> Default = FGCFCameraAccess::GetTopMode(*Camera)->GetClass();

		UGCFTestAbility* Ability = ActivateTestAbility(Pawns.Attacker);
		if (!TestNotNull(TEXT("Ability"), Ability)) {
			return;
		}
		Ability->OnGameplayAbilityEnded.AddLambda([&Request, Ability](UGameplayAbility*) { Ability->SetCameraMode(Request); });
		Ability->Finish();
		TestTrue(TEXT("A mode that is set while the ability ends is ignored"), Uses(Camera, Default));
		Ability->SetCameraMode(Request);
		TestTrue(TEXT("A mode that is set after the ability ended is ignored"), Uses(Camera, Default));

		Ability = ActivateTestAbility(Pawns.Attacker);
		if (!TestNotNull(TEXT("Ability that a listener ends"), Ability)) {
			return;
		}
		bool bEnded = false;
		FGameplayMessageListenerHandle Listener = UGameplayMessageSubsystem::Get(Camera->GetWorld()).RegisterListener<FGCFCameraModeChangedMessage>(GCFGameplayTags::Message_Camera_ModeChange,
			[&bEnded, Ability](FGameplayTag, const FGCFCameraModeChangedMessage&) {
				if (!bEnded) {
					bEnded = true;
					Ability->Finish();
				}
			});
		Ability->SetCameraMode(Request);
		Listener.Unregister();
		TestTrue(TEXT("The listener ended the ability"), bEnded && !Ability->IsActive());
		TestTrue(TEXT("The mode is removed if a listener ends the ability"), Uses(Camera, Default));
	});
	return true;
}

/** Checks that the last call wins if a listener changes the mode of the ability while another change is notified. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraAbilityListenerTest, "GCF.Camera.AbilityListener", GCFGameTestFlags)
bool FGCFCameraAbilityListenerTest::RunTest(const FString& Parameters)
{
	AddExpectedMessagePlain(TEXT("ignored a camera mode"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);

	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Attacker);
		const TSubclassOf<UGCFCameraMode> Mode = UGCFTestCameraMode::StaticClass();
		const FGCFCameraModeRequest CursorRequest = MakeRequest(UGCFTestCameraMode_Cursor::StaticClass());
		const FGCFCameraModeRequest OtherRequest = MakeRequest(Mode, Pawns.Other);
		const TSubclassOf<UGCFCameraMode> Default = FGCFCameraAccess::GetTopMode(*Camera)->GetClass();

		TFunction<void()> OnNextChange;
		FGameplayMessageListenerHandle Listener = UGameplayMessageSubsystem::Get(Camera->GetWorld()).RegisterListener<FGCFCameraModeChangedMessage>(GCFGameplayTags::Message_Camera_ModeChange,
			[&OnNextChange](FGameplayTag, const FGCFCameraModeChangedMessage&) {
				if (const TFunction<void()> Callback = MoveTemp(OnNextChange)) {
					OnNextChange = nullptr;
					Callback();
				}
			});

		UGCFTestAbility* Ability = ActivateTestAbility(Pawns.Attacker);
		if (TestNotNull(TEXT("Ability"), Ability)) {
			OnNextChange = [&]() { Ability->SetCameraMode(OtherRequest); };
			Ability->SetCameraMode(CursorRequest);
			TestTrue(TEXT("The mode that the listener sets is used"), Uses(Camera, Mode, Pawns.Other));

			OnNextChange = [&]() { Ability->ClearCameraMode(); };
			Ability->SetCameraMode(CursorRequest);
			TestTrue(TEXT("No mode is used if the listener clears it"), Uses(Camera, Default));

			Ability->SetCameraMode(CursorRequest);
			OnNextChange = [&]() { Ability->SetCameraMode(OtherRequest); };
			Ability->Finish();
			TestTrue(TEXT("A mode that the listener sets while the ability ends is ignored"), Uses(Camera, Default));
		}
		Listener.Unregister();
	});
	return true;
}

/** Checks which input ends the ability that only uses a camera mode. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCameraAbilityInputTest, "GCF.Camera.AbilityInput", GCFGameTestFlags)
bool FGCFCameraAbilityInputTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFCameraComponent* Camera = UGCFCameraComponent::FindCameraComponent(Pawns.Attacker);
		UGCFAbilitySystemComponent* ASC = CastChecked<UGCFAbilitySystemComponent>(FGCFTestPawns::GetASC(Pawns.Attacker));
		const TSubclassOf<UGCFCameraMode> Mode = UGCFTestCameraMode::StaticClass();
		const FGameplayTag InputTag = GCFGameplayTags::InputTag_Ability_Pawn;

		const auto Press = [ASC, InputTag]() {
			ASC->AbilityInputTagPressed(InputTag);
			ASC->ProcessAbilityInput(ShortFrame, false);
		};
		const auto Release = [ASC, InputTag]() {
			ASC->AbilityInputTagReleased(InputTag);
			ASC->ProcessAbilityInput(ShortFrame, false);
		};
		const auto Give = [ASC, InputTag](TSubclassOf<UGameplayAbility> Ability) {
			FGameplayAbilitySpec Spec(Ability, 1);
			Spec.GetDynamicSpecSourceTags().AddTag(InputTag);
			return ASC->GiveAbility(Spec);
		};

		const FGameplayAbilitySpecHandle Toggle = Give(UGCFTestAbility_CameraToggle::StaticClass());
		Press();
		TestTrue(TEXT("Toggle: the first press adds the mode"), Uses(Camera, Mode));
		Release();
		TestTrue(TEXT("Toggle: the mode stays after the release"), Uses(Camera, Mode));
		Press();
		TestFalse(TEXT("Toggle: the second press removes the mode"), Uses(Camera, Mode));
		Release();
		Press();
		TestTrue(TEXT("Toggle: the third press adds the mode again"), Uses(Camera, Mode));
		Release();
		ASC->ClearAbility(Toggle);
		TestFalse(TEXT("Toggle: the mode is removed with the ability"), Uses(Camera, Mode));

		Give(UGCFTestAbility_CameraHold::StaticClass());
		Press();
		TestTrue(TEXT("Hold: the press adds the mode"), Uses(Camera, Mode));
		Release();
		TestFalse(TEXT("Hold: the release removes the mode"), Uses(Camera, Mode));

		// Both arrive in the same frame if the key is only tapped.
		ASC->AbilityInputTagPressed(InputTag);
		Release();
		TestFalse(TEXT("Hold: no mode is left after a short tap"), Uses(Camera, Mode));
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
