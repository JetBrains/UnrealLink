#include "PromptScopeResolver.h"

#include "ContentBrowserTracker.h"
#include "Editor.h"
#include "EngineNames.h"
#include "LevelEditor.h"
#include "Modules/ModuleManager.h"
#include "Widgets/SWidget.h"

namespace
{
    TOptional<EPromptContextScope> GetContentBrowserScope(const FPromptFocusContext& Focus, FContentBrowserSelection& OutContentBrowserSelection)
    {
        // The panel nearest to the focused widget wins.
        for (TSharedPtr<SWidget> Widget = Focus.FocusedWidget; Widget.IsValid(); Widget = Widget->GetParentWidget())
        {
            if (FContentBrowserTracker::FindBrowser(*Widget, OutContentBrowserSelection))
            {
                return EPromptContextScope::ContentBrowser;
            }
        }
        return {};
    }

    bool IsLevelEditorFocused(const FPromptFocusContext& Focus)
    {
        // Do not load the module: if it is not loaded, the level editor is not open.
        FLevelEditorModule* LevelEditor = FModuleManager::GetModulePtr<FLevelEditorModule>(EngineNames::LevelEditorModule);
        return LevelEditor && Focus.IsFocusInMajorTab(LevelEditor->GetLevelEditorTab());
    }

    FPromptScopeTarget MakeTarget(const EPromptContextScope Scope, const FPromptFocusContext& Focus)
    {
        FPromptScopeTarget Target;
        Target.Scope = Scope;
        Target.Focus = Focus;
        return Target;
    }
}

TOptional<FPromptScopeTarget> FPromptScopeResolver::Resolve(const FPromptFocusContext& Focus)
{
    check(IsInGameThread());

    if (!Focus.FocusedWidget.IsValid())
    {
        return {};
    }

    FContentBrowserSelection ContentBrowserSelection;
    if (const TOptional<EPromptContextScope> ContentBrowserScope = GetContentBrowserScope(Focus, ContentBrowserSelection))
    {
        FPromptScopeTarget Target = MakeTarget(ContentBrowserScope.GetValue(), Focus);
        Target.ContentBrowserSelection = MoveTemp(ContentBrowserSelection);
        return Target;
    }

    if (IsLevelEditorFocused(Focus))
    {
        return MakeTarget(EPromptContextScope::LevelEditor, Focus);
    }
    return {};
}
