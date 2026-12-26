// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "GCFActorFunctionLibrary.generated.h"

class APlayerState;
class AController;
class APawn;
class AActor;
class IGCFPawnDataProvider;
class UGCFPawnData;

/**
 * @brief Static function library dedicated to Actor utilities.
 */
UCLASS(Abstract)
class GAMECOREFRAMEWORK_API UGCFActorFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Resolves the APlayerState associated with the given context.
	 * * Search Order:
	 * 1. Context is PlayerState -> Return it.
	 * 2. Context is Pawn -> Return Pawn->GetPlayerState().
	 * 3. Context is Controller -> Return Controller->PlayerState.
	 * 4. Context is Component -> Recursive search on Owner.
	 */
	UFUNCTION(BlueprintCallable, Category = "GCF|Actor", meta = (DefaultToSelf = "Context"))
	static APlayerState* ResolvePlayerState(UObject* Context);

	/**
	 * Resolves the AController associated with the given context.
	 */
	UFUNCTION(BlueprintCallable, Category = "GCF|Actor", meta = (DefaultToSelf = "Context"))
	static const AController* ResolveController(const UObject* Context);

	/**
	 * Resolves the APawn associated with the given context.
	 */
	UFUNCTION(BlueprintCallable, Category = "GCF|Actor", meta = (DefaultToSelf = "Context"))
	static const APawn* ResolvePawn(const UObject* Context);

	/**
	 * Resolves the Pawn Data Provider interface.
	 */
	UFUNCTION(BlueprintCallable, Category = "GCF|Actor", meta = (DefaultToSelf = "Context"))
	static TScriptInterface<IGCFPawnDataProvider> ResolvePawnDataProvider(const UObject* Context);

	/**
	 * Retrieves the Pawn Data associated with the given Actor.
	 * Safely extracts the UGCFPawnData by querying the actor's PawnExtensionComponent.
	 */
	UFUNCTION(BlueprintCallable, Category = "GCF|Actor", meta = (DefaultToSelf = "InActor"))
	static const UGCFPawnData* GetPawnDataFromActor(const AActor* InActor);
};