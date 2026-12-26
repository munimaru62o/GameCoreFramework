// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Abilities/GameplayAbility.h"
#include "AbilitySystem/GCFAbilitySystemComponent.h"
#include "Common/GCFGameplayTags.h"
#include "EnhancedInputComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Input/GCFAbilityInputRouterComponent.h"
#include "Input/GCFInputBindingManagerComponent.h"
#include "Input/GCFInputComponent.h"
#include "Input/GCFInputConfig.h"
#include "Input/GCFInputConfigProvider.h"
#include "Input/GCFInputFunctionLibrary.h"
#include "InputAction.h"

namespace
{

/** A config with one ability action, like one that a Game Feature adds. */
struct FTestInputConfig
{
	TStrongObjectPtr<UInputAction> Action{ NewObject<UInputAction>() };
	TStrongObjectPtr<UGCFInputConfig> Config{ NewObject<UGCFInputConfig>() };

	explicit FTestInputConfig(const FGameplayTag& Tag)
	{
		FGCFInputAction& Entry = Config->AbilityInputActions.AddDefaulted_GetRef();
		Entry.InputAction = Action.Get();
		Entry.InputTag = Tag;
	}
};

int32 CountBindings(const APlayerController* PlayerController, const UInputAction* Action = nullptr)
{
	int32 Count = 0;
	if (const UEnhancedInputComponent* InputComponent = Cast<UEnhancedInputComponent>(PlayerController->InputComponent)) {
		for (const TUniquePtr<FEnhancedInputActionEventBinding>& Binding : InputComponent->GetActionEventBindings()) {
			Count += (!Action || Binding->GetAction() == Action) ? 1 : 0;
		}
	}
	return Count;
}

} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFInputConfigChangeTest, "GCF.Input.ConfigChange", GCFGameTestFlags)
bool FGCFInputConfigChangeTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		const TPair<EGCFInputSourceType, FGameplayTag> Sources[] = {
			{ EGCFInputSourceType::Player, GCFGameplayTags::InputTag_Ability_Player },
			{ EGCFInputSourceType::Pawn, GCFGameplayTags::InputTag_Ability_Pawn },
		};
		for (const TPair<EGCFInputSourceType, FGameplayTag>& Source : Sources) {
			const TScriptInterface<IGCFInputConfigProvider> Provider = UGCFInputFunctionLibrary::ResolveInputConfigProvider(Pawns.PlayerController, Source.Key);
			if (!TestTrue(TEXT("Input config provider"), static_cast<bool>(Provider))) {
				continue;
			}
			const FTestInputConfig Input(Source.Value);
			const int32 OldCount = CountBindings(Pawns.PlayerController);
			TestTrue(TEXT("The sample already has bindings"), OldCount > 0);

			// Pressed and released.
			Provider->AddInputConfig(Input.Config.Get());
			TestEqual(TEXT("A config added later is bound"), CountBindings(Pawns.PlayerController, Input.Action.Get()), 2);
			TestEqual(TEXT("Adding a config keeps the other bindings"), CountBindings(Pawns.PlayerController), OldCount + 2);

			Provider->RemoveInputConfig(Input.Config.Get());
			TestEqual(TEXT("A removed config is not bound"), CountBindings(Pawns.PlayerController, Input.Action.Get()), 0);
			TestEqual(TEXT("Removing a config keeps the other bindings"), CountBindings(Pawns.PlayerController), OldCount);
		}
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFInputHeldConfigRemovedTest, "GCF.Input.HeldConfigRemoved", GCFGameTestFlags)
bool FGCFInputHeldConfigRemovedTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		UGCFAbilitySystemComponent* ASC = Cast<UGCFAbilitySystemComponent>(Pawns.GetASC(Pawns.Attacker));
		UGCFAbilityInputRouterComponent* Router = Pawns.PlayerController->FindComponentByClass<UGCFAbilityInputRouterComponent>();
		const TScriptInterface<IGCFInputConfigProvider> Provider = UGCFInputFunctionLibrary::ResolveInputConfigProvider(Pawns.PlayerController, EGCFInputSourceType::Pawn);
		if (!TestNotNull(TEXT("ASC"), ASC) || !TestNotNull(TEXT("Input router"), Router) || !TestTrue(TEXT("Input config provider"), static_cast<bool>(Provider))) {
			return;
		}

		const FGameplayTag Tag = GCFGameplayTags::InputTag_Ability_Pawn;
		const FTestInputConfig Input(Tag);
		Provider->AddInputConfig(Input.Config.Get());

		FGameplayAbilitySpec Spec(UGameplayAbility::StaticClass());
		Spec.GetDynamicSpecSourceTags().AddTag(Tag);
		const FGameplayAbilitySpecHandle Handle = ASC->GiveAbility(Spec);

		Router->RouteInputTag(Tag, /*bPressed=*/true);
		ASC->ProcessAbilityInput(0.0f, false);
		TestTrue(TEXT("The input is held"), ASC->FindAbilitySpecFromHandle(Handle)->InputPressed);

		Provider->RemoveInputConfig(Input.Config.Get());
		ASC->ProcessAbilityInput(0.0f, false);
		TestFalse(TEXT("Removing the config releases the input"), ASC->FindAbilitySpecFromHandle(Handle)->InputPressed);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFInputPawnSwitchTest, "GCF.Input.PawnSwitch", GCFGameTestFlags)
bool FGCFInputPawnSwitchTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerController* PlayerController = Pawns.PlayerController;
		const int32 OldCount = CountBindings(PlayerController);

		// This pawn has no pawn data, so it never becomes ready and its bindings have to wait.
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		APawn* UnreadyPawn = PlayerController->GetWorld()->SpawnActor<APawn>(Pawns.Attacker->GetClass(), Pawns.Attacker->GetActorLocation(), FRotator::ZeroRotator, SpawnParameters);
		if (!TestNotNull(TEXT("Pawn that is not ready"), UnreadyPawn)) {
			return;
		}
		PlayerController->Possess(UnreadyPawn);

		int32 BindCount = 0;
		UGCFInputBindingManagerComponent::RegisterInputBinding(UnreadyPawn, TEXT("Test"), FGCFInputBindNativeDelegate::CreateLambda(
			[&BindCount](UGCFInputComponent*, TScriptInterface<IGCFInputConfigProvider>) {
				++BindCount;
				return TArray<FGCFBindingReceipt>();
			}));
		TestEqual(TEXT("The binding waits until the pawn is ready"), BindCount, 0);

		PlayerController->Possess(Pawns.Other);
		TestEqual(TEXT("The binding of the old pawn is not used for the new pawn"), BindCount, 0);
		TestEqual(TEXT("The new pawn has its own bindings"), CountBindings(PlayerController), OldCount);

		PlayerController->Possess(Pawns.Attacker);
		TestEqual(TEXT("Switching pawns does not leave bindings behind"), CountBindings(PlayerController), OldCount);
		UnreadyPawn->Destroy();

		// The test ends here, so nothing may call the lambda later.
		TestEqual(TEXT("The binding was never used"), BindCount, 0);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFInputComponentRecreatedTest, "GCF.Input.InputComponentRecreated", GCFGameTestFlags)
bool FGCFInputComponentRecreatedTest::RunTest(const FString& Parameters)
{
	FGCFTestPawns::Run(*this, [this](FGCFTestPawns& Pawns) {
		APlayerController* PlayerController = Pawns.PlayerController;
		const int32 OldCount = CountBindings(PlayerController);

		// The old component stays alive, so that the bindings the test looks at are never freed memory.
		const TStrongObjectPtr<UInputComponent> OldComponent(PlayerController->InputComponent);
		OldComponent->Rename(nullptr, nullptr, REN_DontCreateRedirectors);
		PlayerController->InputComponent = nullptr;
		PlayerController->InitInputSystem();

		TestTrue(TEXT("The input component was replaced"), PlayerController->InputComponent && PlayerController->InputComponent != OldComponent.Get());
		TestEqual(TEXT("The new input component has all the bindings"), CountBindings(PlayerController), OldCount);

		PlayerController->Possess(Pawns.Other);
		TestEqual(TEXT("The bindings are correct after switching pawns"), CountBindings(PlayerController), OldCount);
		OldComponent->DestroyComponent();
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
