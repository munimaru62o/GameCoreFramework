// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFTestPawns.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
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

#endif // WITH_DEV_AUTOMATION_TESTS
