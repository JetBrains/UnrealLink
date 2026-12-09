#pragma once

#include "CoreMinimal.h"
#include "ContentBrowserTracker.h"
#include "Misc/Optional.h"
#include "PromptContextScope.h"
#include "PromptFocusContext.h"

class IAssetEditorInstance;

struct FPromptScopeTarget
{
    EPromptContextScope Scope;

    FPromptFocusContext Focus;

    /** The focused asset editor for the asset editor scopes (Blueprint, Material, UMG), null for other scopes. */
    IAssetEditorInstance* AssetEditor = nullptr;

    /** The assets that AssetEditor edits. */
    TArray<UObject*> Assets;

    /** For the content browser scope: the selection of the focused content browser. */
    FContentBrowserSelection ContentBrowserSelection;
};

/**
 * Finds the scope that has the focus. The rules of which scope wins in this order:
 * 1. Panel tabs (content browser, output log).
 * 2. Asset editors, by the name of the editor.
 * 3. The level editor.
 */
class FPromptScopeResolver
{
public:
    /** Call on the game thread. @return the focused scope, unset if the focus is not in a known scope. */
    static TOptional<FPromptScopeTarget> Resolve(const FPromptFocusContext& Focus);
};
