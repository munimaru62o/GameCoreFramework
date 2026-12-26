// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CoreMinimal.h"
#include "Components/ControllerComponent.h"
#include "Input/GCFInputTypes.h"
#include "System/Lifecycle/GCFStateTypes.h"
#include "System/Binder/GCFContextBinder.h"
#include "GCFInputBindingManagerComponent.generated.h"

#define UE_API GAMECOREFRAMEWORK_API

class UGCFInputComponent;
class IGCFInputConfigProvider;
class FGCFDelegateHandle;
class UInputComponent;
class UInputMappingContext;

/**
 * Delegate responsible for executing the actual input binding logic.
 * Expects the callee to bind input actions to the provided InputComponent and return a list of receipts.
 */
DECLARE_DELEGATE_RetVal_TwoParams(
	TArray<FGCFBindingReceipt>,
	FGCFInputBindNativeDelegate,
	UGCFInputComponent*,
	TScriptInterface<IGCFInputConfigProvider>
);

/**
 * @brief Centralized manager for Input Binding lifecycle and execution.
 *
 * This component acts as the orchestrator for Enhanced Input bindings within the Controller.
 * It solves the "Input Dependency" problem where inputs must not be bound until specific conditions are met
 * (e.g., Pawn is possessed, AbilitySystem is ready, InputComponent is initialized).
 *
 * [Key Features]
 * - Late Binding: Keeps binding requests until the "Body" (Pawn) and "Soul" (Player) are fully ready.
 * - Context Awareness: Distinguishes between Pawn-dependent requests (dropped on unpossession, bound or not)
 * and Controller-persistent requests (survive pawn swaps).
 * - Rebinding: Requests are kept after binding, so that they can be bound again when the input configs
 * or the InputComponent change.
 */
UCLASS(MinimalAPI, ClassGroup = (GCF), Within = PlayerController, HideCategories = (Tags, Activation, Cooking, AssetUserData, Collision, Networking, Replication), meta = (BlueprintSpawnableComponent, CollapseCategories))
class UGCFInputBindingManagerComponent final : public UControllerComponent
{
	GENERATED_BODY()

public:
	UGCFInputBindingManagerComponent(const FObjectInitializer& ObjectInitializer);

	/**
	 * Static entry point to register an input binding request.
	 *
	 * [Usage Warning]
	 * If the Context belongs to a Pawn, this should be called AFTER possession (e.g., inside OnPawnReady).
	 * If the Controller cannot be resolved from the Context, the request is ignored.
	 *
	 * @param Context   The object requesting the binding. Used to determine lifecycle dependency (Pawn vs Controller).
	 * @param KeyName   A unique identifier for this binding (e.g., function name) to prevent duplication.
	 * @param Delegate  The logic to execute the binding and return receipts.
	 */
	UE_API static void RegisterInputBinding(UObject* Context, FName KeyName, FGCFInputBindNativeDelegate&& Delegate);

	/**
	 * Notifies the manager that the input configs changed (added or removed).
	 * Active bindings are bound again with the current configs.
	 */
	UE_API void NotifyBindingContextChanged();

	/** Logs all active and pending bindings for debugging. */
	UE_API void DumpInputBindings();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Unique key to identify a binding request. */
	struct FGCFBindingKey
	{
		TWeakObjectPtr<UObject> Binder;
		FName KeyName;

		bool operator==(const FGCFBindingKey& Other) const
		{
			return Binder == Other.Binder && KeyName == Other.KeyName;
		}

		// Standard UE hash implementation for structs used in TMap.
		friend uint32 GetTypeHash(const FGCFBindingKey& Key)
		{
			// Combine the hash of the Binder (WeakPtr) and the KeyName.
			return HashCombine(GetTypeHash(Key.Binder), GetTypeHash(Key.KeyName));
		}
	};

	/** A binding request, and what it is bound to if it is active. */
	struct FGCFBindingRequest
	{
		FGCFInputBindNativeDelegate Delegate;

		/** The pawn that the binder belongs to. Not set for Controller-persistent requests. */
		TWeakObjectPtr<APawn> Pawn;
		bool bIsPawnDependent = false;

		/** True after the delegate was executed, even if it bound nothing. */
		bool bIsBound = false;

		/** The InputComponent instance that has the bindings. It can differ from the current one if that was recreated. */
		TWeakObjectPtr<UInputComponent> BoundInputComponent;

		/** Handles instead of pointers, because a binding can be destroyed without our knowledge. */
		TArray<uint32> BindingHandles;

#if !UE_BUILD_SHIPPING
		TArray<FString> DebugBindingInfos;
#endif
	};

	/** Internal method to add binding requests. */
	void RegisterInputBinding_Internal(UObject* Context, FName KeyName, FGCFInputBindNativeDelegate&& Delegate);

	void HandlePawnPossessionStateChanged(AActor* Actor, bool bPossessed);
	void HandleInputComponentReady(UInputComponent* InputComp);
	void HandleInputContextStateChanged(EGCFInputContextState CurrentState, bool bIsEnable);

	/** Evaluates whether bindings can be processed based on the current state. */
	void EvaluateBindingConditions();

	/** Binds all requests that are not bound to the current InputComponent yet. */
	void BindWaitingRequests();

	/** 
	 * Reads Input Mapping Contexts (IMCs) from the target Pawn's data
	 * and adds them to the Enhanced Input Local Player Subsystem.
	 */
	void ApplyPawnMappingContexts(AActor* PawnActor);

	/** 
	 * Removes all currently applied Pawn-dependent IMCs from the Subsystem.
	 */
	void ClearPawnMappingContexts();

	/** Returns the pawn whose lifecycle the binder depends on: itself or its outer. Null for Controller-persistent binders. */
	static APawn* FindBinderPawn(UObject* Binder);

	/** Executes the delegate of the request and records its bindings. Does nothing if there is no InputComponent or no provider. */
	void Bind(FGCFBindingRequest& Request);

	/** Removes the bindings of the request. The request itself is kept. */
	static void Unbind(FGCFBindingRequest& Request);

	/**
	 * Drops the requests of the pawn, including those that are still waiting.
	 * Controller-persistent requests are preserved.
	 */
	void RemovePawnRequests(const AActor* PawnActor);

	void SendDebugInfo();

private:
	bool bInputEnabled = false;

	/** Lifecycle management handles for delegates. */
	TUniquePtr<FGCFDelegateHandle> InputContextTrackerHandle;
	TUniquePtr<FGCFDelegateHandle> InputComponentReadyHandle;
	TUniquePtr<FGCFContextBinder> PawnPossessionBinder;

	/** 
	 * List of currently applied Pawn-dependent IMCs.
	 * Tracked here to ensure clean removal upon unpossession.
	 */
	UPROPERTY(Transient)
	TArray<TObjectPtr<const UInputMappingContext>> AppliedPawnIMCs;

	/** All binding requests, both waiting and active. */
	TMap<FGCFBindingKey, FGCFBindingRequest> BindingRequests;
};


#undef UE_API