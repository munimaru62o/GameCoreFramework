// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFInheritanceLinkTest.h"
#include "Modules/ModuleManager.h"
#include "System/Binder/GCFControllerPossessionBinder.h"
#include "System/Binder/GCFPawnControllerAssignedBinder.h"
#include "System/Binder/GCFPawnPossessionBinder.h"
#include "System/Binder/GCFPawnReadyStateBinder.h"
#include "System/Binder/GCFPlayerReadyStateBinder.h"
#include "System/Binder/GCFPossessedPawnReadyStateBinder.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFInheritanceLinkTest)

IMPLEMENT_MODULE(FDefaultModuleImpl, GCF_InheritanceLinkTest);

/** Binders are not UObjects and most are final, so they are linked by creating them instead of subclassing. Never called. */
void GCFLinkTest_CreateBinders(UGameFrameworkComponentManager* GFCM, AController* Controller, APawn* Pawn)
{
	FGCFControllerPossessionBinder::CreateBinder(GFCM, Controller, FGCFBooleanStateSignature());
	FGCFPawnControllerAssignedBinder::CreateBinder(GFCM, Pawn, FGCFBooleanStateSignature());
	FGCFPawnPossessionBinder::CreateBinder(GFCM, Pawn, FGCFBooleanStateSignature());
	FGCFPawnReadyStateBinder::CreateBinder(GFCM, Pawn, FGCFOnPawnReadyStateChangedNative::FDelegate());
	FGCFPlayerReadyStateBinder::CreateBinder(GFCM, Controller, FGCFOnPlayerReadyStateChangedNative::FDelegate());
	FGCFPossessedPawnReadyStateBinder::CreateBinder(GFCM, Controller, FGCFOnPawnReadyStateChangedNative::FDelegate());
}
