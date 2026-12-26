// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/AssetManager.h"
#include "Experience/GCFExperienceDefinition.h"
#include "Experience/GCFExperienceManagerComponent.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "System/GCFGameState.h"
#include "UObject/CoreRedirects.h"

/**
 * Checks that every Core Redirect of GameCoreFramework leads to a type that exists.
 * The engine does not follow a redirect to another redirect, so old redirects must be updated when a class moves again.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFCoreRedirectsTest, "GCF.Config.CoreRedirects", GCFGameTestFlags)
bool FGCFCoreRedirectsTest::RunTest(const FString& Parameters)
{
	TArray<FString> ConfigFiles = { FPaths::ProjectConfigDir() / TEXT("DefaultEngine.ini") };
	for (const TSharedRef<IPlugin>& Plugin : IPluginManager::Get().GetEnabledPlugins()) {
		const FString& Name = Plugin->GetName();
		if (Name == TEXT("GameCoreFramework") || Name.StartsWith(TEXT("GCF"))) {
			const FString ConfigFile = Plugin->GetBaseDir() / TEXT("Config") / FString::Printf(TEXT("Default%s.ini"), *Name);
			if (FPaths::FileExists(ConfigFile)) {
				ConfigFiles.Add(ConfigFile);
			}
		}
	}

	const TPair<const TCHAR*, ECoreRedirectFlags> RedirectTypes[] = {
		{ TEXT("+ClassRedirects="), ECoreRedirectFlags::Type_Class },
		{ TEXT("+StructRedirects="), ECoreRedirectFlags::Type_Struct },
		{ TEXT("+EnumRedirects="), ECoreRedirectFlags::Type_Enum },
	};

	int32 NumRedirects = 0;
	for (const FString& ConfigFile : ConfigFiles) {
		TArray<FString> Lines;
		if (!TestTrue(ConfigFile, FFileHelper::LoadFileToStringArray(Lines, *ConfigFile))) {
			continue;
		}
		for (const FString& Line : Lines) {
			for (const TPair<const TCHAR*, ECoreRedirectFlags>& RedirectType : RedirectTypes) {
				FString OldName;
				if (!Line.StartsWith(RedirectType.Key) || !FParse::Value(*Line, TEXT("OldName="), OldName)) {
					continue;
				}
				++NumRedirects;
				const FString NewName = FCoreRedirects::GetRedirectedName(RedirectType.Value, FCoreRedirectObjectName(OldName)).ToString();
				TestNotEqual(FString::Printf(TEXT("%s is redirected"), *OldName), NewName, OldName);
				TestNotNull(FString::Printf(TEXT("%s, the new name of %s"), *NewName, *OldName), FindObject<UField>(nullptr, *NewName));
			}
		}
	}
	TestTrue(TEXT("Redirects were found"), NumRedirects > 0);
	return true;
}

/** Checks that the default Experience and every other Experience of the project can be used. They must be Blueprint classes. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFExperienceAssetsTest, "GCF.Config.Experiences", GCFGameTestFlags)
bool FGCFExperienceAssetsTest::RunTest(const FString& Parameters)
{
	const FPrimaryAssetType ExperienceType(UGCFExperienceDefinition::StaticClass()->GetFName());

	FString DefaultExperience;
	GConfig->GetString(TEXT("/Script/GameCoreFramework.GCFGameMode"), TEXT("GCFDefaultExperience"), DefaultExperience, GGameIni);

	TArray<FPrimaryAssetId> Experiences;
	UAssetManager::Get().GetPrimaryAssetIdList(ExperienceType, Experiences);
	Experiences.AddUnique(FPrimaryAssetId(DefaultExperience));

	for (const FPrimaryAssetId& Experience : Experiences) {
		const UClass* ExperienceClass = Cast<UClass>(UAssetManager::Get().GetPrimaryAssetPath(Experience).TryLoad());
		TestTrue(FString::Printf(TEXT("%s is a Blueprint class"), *Experience.ToString()), ExperienceClass && ExperienceClass->IsChildOf<UGCFExperienceDefinition>());
	}
	return true;
}

/** Checks that an Experience that cannot be used is reported, and does not stop the game. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCFInvalidExperienceTest, "GCF.Experience.Invalid", GCFGameTestFlags)
bool FGCFInvalidExperienceTest::RunTest(const FString& Parameters)
{
	AddExpectedError(TEXT("EXPERIENCE: Cannot use"), EAutomationExpectedErrorFlags::Contains, 1);

	AGCFGameState* GameState = NewObject<AGCFGameState>();
	UGCFExperienceManagerComponent* ExperienceManager = GameState->FindComponentByClass<UGCFExperienceManagerComponent>();
	if (TestNotNull(TEXT("Experience manager"), ExperienceManager)) {
		ExperienceManager->SetCurrentExperience(FPrimaryAssetId(TEXT("GCFExperienceDefinition:DoesNotExist")));
		TestFalse(TEXT("An Experience is loaded"), ExperienceManager->IsExperienceLoaded());
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
