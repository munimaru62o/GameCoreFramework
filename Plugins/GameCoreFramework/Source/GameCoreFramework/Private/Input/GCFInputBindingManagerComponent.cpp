// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input/GCFInputBindingManagerComponent.h"

#include "GCFShared.h"
#include "Actor/Data/GCFPawnData.h"
#include "Actor/Data/GCFPawnDataProvider.h"
#include "Actor/GCFActorFunctionLibrary.h"
#include "Player/GCFPlayerController.h"
#include "Input/GCFInputComponent.h"
#include "Input/GCFInputFunctionLibrary.h"
#include "Input/GCFInputConfigProvider.h"
#include "EnhancedInputSubsystems.h"
#include "Components/GameFrameworkComponentManager.h"
#include "System/Binder/GCFControllerPossessionBinder.h"
#include "System/Lifecycle/GCFPawnReadyStateComponent.h"
#include "System/Lifecycle/GCFPlayerReadyStateComponent.h"

// for debugging
#include "Common/GCFDebugTypes.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "System/GCFDebugFunctionLibrary.h"


UGCFInputBindingManagerComponent::UGCFInputBindingManagerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	bWantsInitializeComponent = true;
}


void UGCFInputBindingManagerComponent::RegisterInputBinding(UObject* Context, FName KeyName, FGCFInputBindNativeDelegate&& Delegate)
{
	if (!Context || !Delegate.IsBound()) {
		return;
	}

	if (KeyName.IsNone()) {
		UE_LOG(LogGCFSystem, Warning, TEXT("RegisterInputBinding: Key is None for Context [%s]. Please provide a unique Key."), *Context->GetName());
	}

	if (const AController* Controller = UGCFActorFunctionLibrary::ResolveController(Context)) {
		if (UGCFInputBindingManagerComponent* Manager = Controller->FindComponentByClass<UGCFInputBindingManagerComponent>()) {
			Manager->RegisterInputBinding_Internal(Context, KeyName, MoveTemp(Delegate));
		}
	} else {
		UE_LOG(LogGCFSystem, Warning, TEXT("GCFInputBindingManager: Failed to resolve Controller for context [%s]. Input binding will be ignored. (Pawn might not be possessed yet)"), *Context->GetName());
	}
}


void UGCFInputBindingManagerComponent::RegisterInputBinding_Internal(UObject* Context, FName KeyName, FGCFInputBindNativeDelegate&& Delegate)
{
	FGCFBindingRequest& Request = BindingRequests.FindOrAdd(FGCFBindingKey{ Context, KeyName });

	// Always replace an existing request, to ensure we have the latest delegate logic.
	Unbind(Request);
	Request.Delegate = MoveTemp(Delegate);
	Request.Pawn = FindBinderPawn(Context);
	Request.bIsPawnDependent = Request.Pawn.IsValid();

	EvaluateBindingConditions();
}


void UGCFInputBindingManagerComponent::NotifyBindingContextChanged()
{
	// Active requests are bound again right away. Controller-persistent ones can be active while input is not enabled
	// (e.g., between two pawns), and must neither keep removed configs nor lose the remaining ones.
	for (TPair<FGCFBindingKey, FGCFBindingRequest>& Pair : BindingRequests) {
		if (Pair.Value.bIsBound) {
			Unbind(Pair.Value);
			Bind(Pair.Value);
		}
	}
	EvaluateBindingConditions();
}


void UGCFInputBindingManagerComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AGCFPlayerController* Controller = GetController<AGCFPlayerController>()) {
		// Only manage input for local players (Human Input).
		if (!Controller->IsLocalController()) {
			Deactivate();
			return;
		}

		// Subscribe to Input Context availability (Gatekeeper)
		InputContextTrackerHandle = UGCFInputFunctionLibrary::BindInputContextScoped(
			Controller, FOnInputContextEvaluatedNative::FDelegate::CreateUObject(this, &ThisClass::HandleInputContextStateChanged));

		// Subscribe to Input Component availability
		InputComponentReadyHandle = UGCFInputFunctionLibrary::BindInputComponentReadyScoped(
			Controller, FOnInputComponentReady::FDelegate::CreateUObject(this, &ThisClass::HandleInputComponentReady));

		// Monitor Possession changes to clean up pawn-dependent bindings
		if (UGameFrameworkComponentManager* GFCM = UGameFrameworkComponentManager::GetForActor(GetOwner())) {
			PawnPossessionBinder = FGCFControllerPossessionBinder::CreateBinder(GFCM, Controller, FGCFBooleanStateSignature::CreateUObject(this, &ThisClass::HandlePawnPossessionStateChanged));
		}
	}
}


void UGCFInputBindingManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	InputContextTrackerHandle.Reset();
	InputComponentReadyHandle.Reset();
	PawnPossessionBinder.Reset();

	Super::EndPlay(EndPlayReason);
}



void UGCFInputBindingManagerComponent::HandlePawnPossessionStateChanged(AActor* Actor, bool bPossessed)
{
	if (!bPossessed) {
		ClearPawnMappingContexts();
		RemovePawnRequests(Actor);
	} else {
		ApplyPawnMappingContexts(Actor);
	}
	EvaluateBindingConditions();
}


void UGCFInputBindingManagerComponent::HandleInputComponentReady(UInputComponent* InputComp)
{
	if (InputComp) {
		EvaluateBindingConditions();
	}
}


void UGCFInputBindingManagerComponent::HandleInputContextStateChanged(EGCFInputContextState CurrentState, bool bIsEnable)
{
	if (bInputEnabled != bIsEnable) {
		bInputEnabled = bIsEnable;
		EvaluateBindingConditions();
	}
}


void UGCFInputBindingManagerComponent::BindWaitingRequests()
{
	const APlayerController* PC = GetController<APlayerController>();
	if (!PC || !PC->InputComponent) {
		return;
	}

	for (auto It = BindingRequests.CreateIterator(); It; ++It) {
		FGCFBindingRequest& Request = It.Value();

		if (!It.Key().Binder.IsValid()) {
			// Clean up requests from destroyed objects
			Unbind(Request);
			It.RemoveCurrent();
			continue;
		}

		if (Request.bIsBound && Request.BoundInputComponent == PC->InputComponent) {
			continue;
		}

		// A pawn's handlers must only be bound with the configs of the same pawn.
		if (Request.bIsPawnDependent && Request.Pawn != PC->GetPawn()) {
			continue;
		}

		// Still set if the InputComponent was recreated.
		Unbind(Request);
		Bind(Request);
	}
}


void UGCFInputBindingManagerComponent::ApplyPawnMappingContexts(AActor* PawnActor)
{
	if (!PawnActor) {
		return;
	}

	APlayerController* PC = GetController<APlayerController>();
	UEnhancedInputLocalPlayerSubsystem* Subsystem = PC && PC->GetLocalPlayer() ?
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()) : nullptr;

	if (!Subsystem) {
		return;
	}

	if (TScriptInterface<IGCFPawnDataProvider> DataProvider = UGCFActorFunctionLibrary::ResolvePawnDataProvider(PawnActor)) {
		if (const UGCFPawnData* PawnData = DataProvider->GetPawnData<UGCFPawnData>()) {

			int32 AddedCount = 0;

			// Add all IMCs defined in the PawnData
			for (const FGCFInputMappingContextInfo& BindInfo : PawnData->DefaultMappingContexts) {
				if (BindInfo.InputMapping) {
					// Add the IMC with the specified priority
					Subsystem->AddMappingContext(BindInfo.InputMapping, BindInfo.Priority);

					// Record the IMC for future cleanup
					AppliedPawnIMCs.Add(BindInfo.InputMapping);
					AddedCount++;
				}
			}

			if (AddedCount > 0) {
				UE_LOG(LogGCFSystem, Log, TEXT("GCFInputBindingManager: Applied %d new Mapping Contexts for Pawn [%s]. Total active Pawn IMCs: %d."),
					   AddedCount, *PawnActor->GetName(), AppliedPawnIMCs.Num());
			}
		}
	}
}


void UGCFInputBindingManagerComponent::ClearPawnMappingContexts()
{
	if (AppliedPawnIMCs.IsEmpty()) {
		return;
	}

	APlayerController* PC = GetController<APlayerController>();
	UEnhancedInputLocalPlayerSubsystem* Subsystem = PC && PC->GetLocalPlayer() ?
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()) : nullptr;

	if (Subsystem) {
		// Remove all previously recorded IMCs from the subsystem
		for (const UInputMappingContext* IMC : AppliedPawnIMCs) {
			if (IMC) {
				Subsystem->RemoveMappingContext(IMC);
			}
		}
	}

	const int32 ClearedCount = AppliedPawnIMCs.Num();

	// Reset the tracking array
	AppliedPawnIMCs.Empty();

	UE_LOG(LogGCFSystem, Log, TEXT("GCFInputBindingManager: Cleared %d Pawn-dependent Mapping Contexts."), ClearedCount);
}


APawn* UGCFInputBindingManagerComponent::FindBinderPawn(UObject* Binder)
{
	APawn* Pawn = Cast<APawn>(Binder);
	return (Pawn || !Binder) ? Pawn : Binder->GetTypedOuter<APawn>();
}


void UGCFInputBindingManagerComponent::EvaluateBindingConditions()
{
	if (bInputEnabled) {
		BindWaitingRequests();
		SendDebugInfo();
	}
}


void UGCFInputBindingManagerComponent::Bind(FGCFBindingRequest& Request)
{
	const APlayerController* PC = GetController<APlayerController>();
	UGCFInputComponent* InputComp = PC ? Cast<UGCFInputComponent>(PC->InputComponent) : nullptr;
	const TScriptInterface<IGCFInputConfigProvider> Provider = UGCFInputFunctionLibrary::ResolveInputConfigProvider(
		this, Request.bIsPawnDependent ? EGCFInputSourceType::Pawn : EGCFInputSourceType::Player);

	if (!InputComp || !Provider || !Request.Delegate.IsBound()) {
		return;
	}

	Request.bIsBound = true;
	Request.BoundInputComponent = InputComp;

	for (const FGCFBindingReceipt& Receipt : Request.Delegate.Execute(InputComp, Provider)) {
		if (!Receipt.BindingPtr) {
			continue;
		}
		Request.BindingHandles.Add(Receipt.BindingPtr->GetHandle());

#if !UE_BUILD_SHIPPING
		Request.DebugBindingInfos.Add(FString::Printf(TEXT("%s : %s (%s)"),
									  *Receipt.AssociatedTag.ToString(),
									  *GetNameSafe(Receipt.BindingPtr->GetAction()),
									  *UGCFDebugFunctionLibrary::GetEnumName(Receipt.TriggerEvent)));
#endif
	}
}


void UGCFInputBindingManagerComponent::Unbind(FGCFBindingRequest& Request)
{
	// If the InputComponent is gone, its bindings are gone too.
	if (UEnhancedInputComponent* InputComp = Cast<UEnhancedInputComponent>(Request.BoundInputComponent.Get())) {
		for (const uint32 Handle : Request.BindingHandles) {
			InputComp->RemoveBindingByHandle(Handle);
		}
	}

	Request.bIsBound = false;
	Request.BoundInputComponent.Reset();
	Request.BindingHandles.Reset();
#if !UE_BUILD_SHIPPING
	Request.DebugBindingInfos.Reset();
#endif
}


void UGCFInputBindingManagerComponent::RemovePawnRequests(const AActor* PawnActor)
{
	for (auto It = BindingRequests.CreateIterator(); It; ++It) {
		FGCFBindingRequest& Request = It.Value();
		if (Request.bIsPawnDependent && (!Request.Pawn.IsValid() || Request.Pawn == PawnActor)) {
			Unbind(Request);
			It.RemoveCurrent();
		}
	}

	UE_LOG(LogGCFSystem, Log, TEXT("GCFInputBindingManager: Removed the bindings of [%s]."), *GetNameSafe(PawnActor));
}


void UGCFInputBindingManagerComponent::SendDebugInfo()
{
#if !UE_BUILD_SHIPPING
	FGCFDebugInputSnapshot Payload;

	for (const TPair<FGCFBindingKey, FGCFBindingRequest>& Pair : BindingRequests) {
		// Requests that are waiting, or that bound nothing, have no infos.
		if (Pair.Value.DebugBindingInfos.IsEmpty()) {
			continue;
		}
		FGCFDebugInputGroup GroupInfo;
		const FString Dependency = Pair.Value.bIsPawnDependent ? TEXT("[Pawn Dependent]") : TEXT("[Controller Persistent]");
		GroupInfo.GroupName = FString::Printf(TEXT("Binder: %s %s"), *GetNameSafe(Pair.Key.Binder.Get()), *Dependency);
		GroupInfo.ActiveBindings = Pair.Value.DebugBindingInfos;
		Payload.Groups.Add(GroupInfo);
	}

	UGCFDebugFunctionLibrary::BroadcastDebugMessage(this, GCFGameplayTags::Message_Debug_Input, Payload);
#endif
}


void UGCFInputBindingManagerComponent::DumpInputBindings()
{
#if !UE_BUILD_SHIPPING
	UE_LOG(LogGCFSystem, Display, TEXT("=== GCF Input Binding Manager Dump (%d requests) ==="), BindingRequests.Num());

	for (const TPair<FGCFBindingKey, FGCFBindingRequest>& Pair : BindingRequests) {
		// Log: > [Status] [Scope] BinderName :: KeyName. The name of a destroyed binder is "None".
		UE_LOG(LogGCFSystem, Display, TEXT(" > %s %s %s :: %s"),
			   Pair.Value.bIsBound ? TEXT("[Active]") : TEXT("[Waiting]"),
			   Pair.Value.bIsPawnDependent ? TEXT("[Pawn-Dependent]") : TEXT("[Controller-Persistent]"),
			   *GetNameSafe(Pair.Key.Binder.Get()),
			   *Pair.Key.KeyName.ToString());

		for (const FString& Info : Pair.Value.DebugBindingInfos) {
			UE_LOG(LogGCFSystem, Display, TEXT("    - %s"), *Info);
		}
	}

	UE_LOG(LogGCFSystem, Display, TEXT("======================================="));
#endif
}
