// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "GCFPossessableComponent.generated.h"

/**
 * @class UGCFPossessableComponent
 *
 *	Attach to any Pawn that should be possessable via interaction.
 *	Does not perform the possession itself; only decides eligibility and forwards
 *	a GameplayEvent to the interactor's ASC so UGCFGameplayAbility_Possession (granted on the interactor) can perform the actual takeover.
 */
UCLASS(ClassGroup = (GCF), meta = (BlueprintSpawnableComponent))
class GAMECOREFRAMEWORK_API UGCFPossessableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGCFPossessableComponent(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Possession")
	void HandleInteracted(AActor* Interactor);

protected:
	UPROPERTY(EditAnywhere, Category = "Possession")
	bool bCanBePossessed = true;

	UPROPERTY(EditAnywhere, Category = "Possession")
	FGameplayTagContainer RequiredInstigatorTags;
};