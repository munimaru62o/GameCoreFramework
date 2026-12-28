// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.

#include "Camera/GCFCameraComponent.h"
#include "Camera/Mode/GCFCameraMode.h"
#include "Camera/GCFCameraModeStack.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Actor/Pawn/GCFPawn.h"
#include "Actor/Data/GCFPawnData.h"
#include "Actor/Data/GCFPawnDataProvider.h"
#include "Actor/GCFActorFunctionLibrary.h"
#include "Components/GameFrameworkComponentManager.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Messages/GCFGameplayMessages.h"
#include "Common/GCFNames.h"
#include "Common/GCFGameplayTags.h"
#include "System/Binder/GCFPawnReadyStateBinder.h"
#include "System/Binder/GCFPawnPossessionBinder.h"
#include "Common/GCFBitmaskUtils.h"

#include "Misc/EnumClassFlags.h"
#include "Camera/PlayerCameraManager.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFCameraComponent)


UGCFCameraComponent::UGCFCameraComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	CameraModeStack = nullptr;
	FieldOfViewOffset = 0.0f;
	CachedPawnReadyState = EGCFPawnReadyState::None;
}


void UGCFCameraComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UGameFrameworkComponentManager* GFCM = UGameFrameworkComponentManager::GetForActor(GetOwner())) {
		if (APawn* Pawn = GetPawn<APawn>()) {
			BinderList.Emplace(FGCFPawnReadyStateBinder::CreateBinder(GFCM, Pawn, FGCFOnPawnReadyStateChangedNative::FDelegate::CreateUObject(this, &ThisClass::HandlePawnReadyStateChanged)));
		}
	}
}


void UGCFCameraComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (CameraModeStack) {
		CameraModeStack->DeactivateStack();
	}
	BinderList.Empty();
	Requests.Empty();
	Super::EndPlay(EndPlayReason);
}


void UGCFCameraComponent::OnRegister()
{
	Super::OnRegister();

	if (!CameraModeStack) {
		CameraModeStack = NewObject<UGCFCameraModeStack>(this);
		check(CameraModeStack);
	}
}


void UGCFCameraComponent::HandlePawnReadyStateChanged(const FGCFPawnReadyStateSnapshot& Snapshot)
{
	static const EGCFPawnReadyState Required = EGCFPawnReadyState::GamePlay | EGCFPawnReadyState::Possessed;
	if (GCF::Bitmask::HasFlagsChanged(CachedPawnReadyState, Snapshot.State, Required)) {
		if (GCF::Bitmask::AreFlagsSet(Snapshot.State, Required)) {
			AttemptInitialize();
			UpdatePolicy(true);
		}
	}
	CachedPawnReadyState = Snapshot.State;
}


FGCFCameraModeHandle UGCFCameraComponent::AddCameraMode(const FGCFCameraModeRequest& Request)
{
	FGCFCameraModeHandle Handle;
	if (!Request.CameraMode || (Request.TargetActor && !IsValid(Request.TargetActor))) {
		UE_LOG(LogGCFSystem, Warning, TEXT("GCFCamera: [%s] ignored a request without a camera mode, or with a target that is being destroyed."), *GetNameSafe(GetOwner()));
		return Handle;
	}

	// Unique for all cameras, so that a handle cannot remove the mode of another one.
	static int32 LastId = 0;
	Handle.Id = ++LastId;

	FGCFActiveCameraModeRequest NewRequest;
	NewRequest.CameraMode = Request.CameraMode;
	NewRequest.TargetActor = Request.TargetActor.Get();
	NewRequest.Id = Handle.Id;
	NewRequest.Priority = Request.Priority;
	NewRequest.bApplyPolicy = Request.bApplyPolicy;

	// Highest priority first, then newest first.
	const int32 Index = Requests.IndexOfByPredicate([&NewRequest](const FGCFActiveCameraModeRequest& Other) { return Other.Priority <= NewRequest.Priority; });
	Requests.Insert(NewRequest, Index != INDEX_NONE ? Index : Requests.Num());

	RefreshCameraMode();
	return Handle;
}


void UGCFCameraComponent::RemoveCameraMode(FGCFCameraModeHandle Handle)
{
	if (Handle.IsValid()) {
		if (Requests.RemoveAll([Handle](const FGCFActiveCameraModeRequest& Request) { return Request.Id == Handle.Id; }) > 0) {
			RefreshCameraMode();
		}
	}
}


TUniquePtr<FGCFDelegateHandle> UGCFCameraComponent::AddCameraModeScoped(const FGCFCameraModeRequest& Request)
{
	const FGCFCameraModeHandle Handle = AddCameraMode(Request);
	if (!Handle.IsValid()) {
		return nullptr;
	}
	return MakeUnique<FGCFDelegateHandle>([WeakThis = TWeakObjectPtr<ThisClass>(this), Handle]() {
		if (WeakThis.IsValid()) {
			WeakThis->RemoveCameraMode(Handle);
		}
	});
}


void UGCFCameraComponent::RefreshCameraMode()
{
	if (const APawn* Pawn = GetPawn<APawn>(); !Pawn || !Pawn->IsLocallyControlled()) {
		return;
	}
	if ((!CameraModeStack || !CameraModeStack->IsStackActive())) {
		return;
	}

	RemoveLostRequests();

	// The previous mode stays below until the blend is finished. Then, the stack removes it.
	const FGCFActiveCameraModeRequest& CurrentRequest = GetCurrentRequest();
	CameraModeStack->PushCameraMode(CurrentRequest.CameraMode, CurrentRequest.TargetActor.Get());

	// The mode at the top can stay the same while the policy changes.
	UpdatePolicy();
}


bool UGCFCameraComponent::RemoveLostRequests()
{
	return Requests.RemoveAll([](const FGCFActiveCameraModeRequest& Request) { return !Request.TargetActor.IsExplicitlyNull() && !Request.TargetActor.IsValid(); }) > 0;
}


const FGCFActiveCameraModeRequest& UGCFCameraComponent::GetCurrentRequest() const
{
	return Requests.IsEmpty() ? DefaultRequest : Requests[0];
}


const FGCFActiveCameraModeRequest& UGCFCameraComponent::GetPolicyRequest() const
{
	const FGCFActiveCameraModeRequest* Request = Requests.FindByPredicate([](const FGCFActiveCameraModeRequest& Item) { return Item.bApplyPolicy; });
	return Request ? *Request : DefaultRequest;
}


const FGCFCameraPolicyData* UGCFCameraComponent::GetDesiredPolicy() const
{
	// Nothing to notify while the camera is not used, for example on a server.
	if (!CameraModeStack || !CameraModeStack->GetTopStackMode()) {
		return nullptr;
	}

	// The mode may not be in the stack, so read the defaults of its class.
	const TSubclassOf<UGCFCameraMode> PolicyMode = GetPolicyRequest().CameraMode;
	return PolicyMode ? &PolicyMode.GetDefaultObject()->GetPolicyData() : nullptr;
}


void UGCFCameraComponent::UpdatePolicy(bool bForce)
{
	bForcePolicyNotification |= bForce;
	if (bIsNotifyingPolicy) {
		return; // Notified by the outer call. Otherwise, listeners would receive the older policy last.
	}
	TGuardValue<bool> NotifyingGuard(bIsNotifyingPolicy, true);

	// Usually notifies once. Repeats only if a listener added or removed a mode during the notification.
	constexpr int32 MaxNotifications = 8;
	int32 NumNotifications = 0;
	while (const FGCFCameraPolicyData* Policy = GetDesiredPolicy()) {
		if (!bForcePolicyNotification && *Policy == LastPolicy) {
			break;
		}
		if (NumNotifications == MaxNotifications) {
			// Without this limit, the game would freeze.
			UE_LOG(LogGCFSystem, Error, TEXT("GCFCamera: [%s] stopped notifying the policy, because listeners change the camera mode on every notification."), *GetNameSafe(GetOwner()));
			break;
		}
		++NumNotifications;
		bForcePolicyNotification = false;
		LastPolicy = *Policy;
		NotifyCameraModeChanged(FGCFCameraPolicyData(LastPolicy));
	}
}


void UGCFCameraComponent::AttemptInitialize()
{
	APawn* Pawn = GetPawn<APawn>();
	if (!Pawn || !Pawn->IsLocallyControlled()) {
		return;
	}

	if (!CameraModeStack) {
		return;
	}

	if (CameraModeStack->IsStackActive()) {
		// Possessed again. The pawn may have moved far while the camera was not updated.
		CameraModeStack->ResetInterpolation();
		RefreshCameraMode();
		return;
	}

	UE_LOG(LogGCFSystem, Log,
		   TEXT("ActivateStack: CameraComp=%p World=%s Pawn=%s NetRole=%s"),
		   this,
		   *GetWorld()->GetName(),
		   *GetPawn<APawn>()->GetName(),
		   *GetClientServerContextString(this));

	// Apply Default Camera Mode from PawnData
	CameraModeStack->ActivateStack();
	if (TScriptInterface<IGCFPawnDataProvider> DataProvider = UGCFActorFunctionLibrary::ResolvePawnDataProvider(this)) {
		if (const UGCFPawnData* PawnData = DataProvider->GetPawnData<UGCFPawnData>()) {
			DefaultRequest.CameraMode = PawnData->DefaultCameraMode;
		}
	}
	RefreshCameraMode();
}


void UGCFCameraComponent::GetCameraView(float DeltaTime, FMinimalViewInfo& DesiredView)
{
	check(CameraModeStack);

	// Optimization: Skip heavy calculations on dedicated server or non-local simulated proxies if not needed.
	// (Though UCameraComponent usually handles IsLocallyControlled checks, enforcing it here is safe.)
	if (APawn* Pawn = GetPawn<APawn>()) {
		if (!Pawn->IsLocallyControlled()) {
			Super::GetCameraView(DeltaTime, DesiredView);
			return;
		}
	}

	if (RemoveLostRequests()) {
		RefreshCameraMode();
	}

	FGCFCameraModeView CameraModeView;
	CameraModeStack->EvaluateStack(DeltaTime, CameraModeView);

	// Apply final view
	CameraModeView.FieldOfView += FieldOfViewOffset;
	FieldOfViewOffset = 0.0f;
	FieldOfView = CameraModeView.FieldOfView;

	DesiredView.Location = CameraModeView.Location;
	DesiredView.Rotation = CameraModeView.Rotation;
	DesiredView.FOV = CameraModeView.FieldOfView;
	DesiredView.OrthoWidth = OrthoWidth;
	DesiredView.OrthoNearClipPlane = OrthoNearClipPlane;
	DesiredView.OrthoFarClipPlane = OrthoFarClipPlane;
	DesiredView.AspectRatio = AspectRatio;
	DesiredView.bConstrainAspectRatio = bConstrainAspectRatio;
	DesiredView.bUseFieldOfViewForLOD = bUseFieldOfViewForLOD;
	DesiredView.ProjectionMode = ProjectionMode;

	// See if the CameraActor wants to override the PostProcess settings used.
	DesiredView.PostProcessBlendWeight = PostProcessBlendWeight;
	if (PostProcessBlendWeight > 0.0f) {
		DesiredView.PostProcessSettings = PostProcessSettings;
	}

	// In XR much of the camera behavior above is irrellevant, but the post process settings are not.
	if (IsXRHeadTrackedCamera()) {
		Super::GetCameraView(DeltaTime, DesiredView);
	}
}


void UGCFCameraComponent::DrawDebug(UCanvas* Canvas) const
{
	check(Canvas);

	FDisplayDebugManager& DisplayDebugManager = Canvas->DisplayDebugManager;

	DisplayDebugManager.SetFont(GEngine->GetSmallFont());
	DisplayDebugManager.SetDrawColor(FColor::Yellow);
	DisplayDebugManager.DrawString(FString::Printf(TEXT("GCFCameraComponent: %s"), *GetNameSafe(GetTargetActor())));

	DisplayDebugManager.SetDrawColor(FColor::White);
	DisplayDebugManager.DrawString(FString::Printf(TEXT("   Location: %s"), *GetComponentLocation().ToCompactString()));
	DisplayDebugManager.DrawString(FString::Printf(TEXT("   Rotation: %s"), *GetComponentRotation().ToCompactString()));
	DisplayDebugManager.DrawString(FString::Printf(TEXT("   FOV: %f"), FieldOfView));

	check(CameraModeStack);
	CameraModeStack->DrawDebug(Canvas);
}


void UGCFCameraComponent::GetBlendInfo(float& OutWeightOfTopLayer, FGameplayTag& OutTagOfTopLayer) const
{
	check(CameraModeStack);
	CameraModeStack->GetBlendInfo(/*out*/ OutWeightOfTopLayer, /*out*/ OutTagOfTopLayer);
}


void UGCFCameraComponent::NotifyCameraModeChanged(const FGCFCameraPolicyData& NewPolicy)
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld()) {
		return;
	}

	APawn* Pawn = GetPawn<APawn>();
	if (!Pawn) {
		return;
	}

	AController* Controller = Pawn->GetController();
	if (!Controller) {
		return;
	}

	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(World);
	{
		FGCFCameraModeChangedMessage Message;
		Message.NewCameraModeTag = NewPolicy.CameraTypeTag;
		Message.Controller = Controller;
		MessageSubsystem.BroadcastMessage(GCFGameplayTags::Message_Camera_ModeChange, Message);
	}
	{
		FGCFPolicyChangedCursorMessage Message;
		Message.bShowCursor = NewPolicy.bShowCursor;
		Message.Controller = Controller;
		MessageSubsystem.BroadcastMessage(GCFGameplayTags::Message_PolicyChange_Cursor, Message);
	}
	{
		FGCFPolicyChangedMovementRotationMessage Message;
		Message.NewPolicy = NewPolicy.RotationPolicy;
		Message.Controller = Controller;
		MessageSubsystem.BroadcastMessage(GCFGameplayTags::Message_PolicyChange_MovementRotation, Message);
	}

	UE_LOG(LogTemp, Log, TEXT("GCFCamera: Mode Changed to [%s], Message Broadcasted."), *NewPolicy.CameraTypeTag.ToString());
}