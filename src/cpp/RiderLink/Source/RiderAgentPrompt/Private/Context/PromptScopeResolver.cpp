#include "PromptScopeResolver.h"

#include "Editor.h"
#include "LevelEditor.h"
#include "Modules/ModuleManager.h"
#include "Widgets/SWidget.h"

namespace
{
    /** The engine names that the scopes are recognized by. */
    namespace EngineNames
    {
        /** The module of FLevelEditorModule. */
        const FName LevelEditorModule = TEXT("LevelEditor");

        // Widget types

        /** Editor/ContentBrowser/Private/SContentBrowser.h */
        const FName ContentBrowserWidget = TEXT("SContentBrowser");
    }

    /**
     * The panels that are a scope on their own, wherever they are: in a tab, docked anywhere, or in a status bar drawer.
     * A drawer is in an overlay of its window, out of every tab, so look for the panel widget, not for its tab.
     */
    TOptional<EPromptContextScope> GetPanelScope(const FPromptFocusContext& Focus)
    {
        static const TMap<FName, EPromptContextScope> Scopes = {
            { EngineNames::ContentBrowserWidget, EPromptContextScope::ContentBrowser },
        };
        // The panel nearest to the focused widget wins.
        for (TSharedPtr<SWidget> Widget = Focus.FocusedWidget; Widget.IsValid(); Widget = Widget->GetParentWidget())
        {
            if (const EPromptContextScope* Scope = Scopes.Find(Widget->GetType()))
            {
                return *Scope;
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

    if (const TOptional<EPromptContextScope> PanelScope = GetPanelScope(Focus))
    {
        return MakeTarget(PanelScope.GetValue(), Focus);
    }

    if (IsLevelEditorFocused(Focus))
    {
        return MakeTarget(EPromptContextScope::LevelEditor, Focus);
    }
    return {};
}
