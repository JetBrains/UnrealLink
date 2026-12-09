#include "LevelEditorContextProvider.h"

#include "Context/EngineNames.h"
#include "Context/PromptContextBuilder.h"
#include "Context/PromptFocusContext.h"

#include "Components/ActorComponent.h"
#include "Editor.h"
#include "Engine/Selection.h"
#include "Engine/World.h"
#include "Framework/Docking/TabManager.h"
#include "GameFramework/Actor.h"
#include "ILevelEditor.h"
#include "ISceneOutliner.h"
#include "LevelEditor.h"
#include "Modules/ModuleManager.h"
#include "SLevelViewport.h"
#include "UObject/Package.h"
#include "Widgets/Docking/SDockTab.h"

#define RIDER_UE_5_1_OR_LATER (ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 1))

namespace
{
    using JetBrains::EditorPlugin::PromptContextItem;
    using JetBrains::EditorPlugin::PromptContextItemKind;

    /** The prompt gets at most this many selected actors or components, so that a big selection does not flood it. */
    constexpr int32 MaxSelectedObjects = 20;

    rd::Wrapper<PromptContextItem> MakeItem(const PromptContextItemKind Kind, const FString& DisplayName, const UObject& Object)
    {
        return PromptContextItem(Kind, DisplayName, rd::optional<FString>(Object.GetPathName()), {});
    }

    /**
     * Adds up to MaxSelectedObjects objects of type T in Selection that belong to World, and counts the rest of the selection as omitted.
     * The viewport and the outliner share the selection. Outliner folders are not in it.
     */
    template <typename T, typename FGetDisplayName>
    void AddSelected(FPromptContextBuilder& Out, USelection* Selection, const UWorld& World,
        const PromptContextItemKind Kind, FGetDisplayName GetDisplayName)
    {
        if (!Selection)
        {
            return;
        }
        int32 Added = 0;
        for (FSelectionIterator It(*Selection); It && Added < MaxSelectedObjects; ++It)
        {
            const T* Object = Cast<T>(*It);
            if (Object && Object->GetWorld() == &World)
            {
                Out.AddItem(MakeItem(Kind, GetDisplayName(*Object), *Object));
                ++Added;
            }
        }
        if (Added == MaxSelectedObjects)
        {
            Out.AddOmitted(Kind, Selection->Num() - Added);
        }
    }

    bool IsFocusInViewport(const FPromptFocusContext& Focus, const ILevelEditor& LevelEditor)
    {
        // UE 4.27 gives IAssetViewport, UE 5 gives SLevelViewport, which is an IAssetViewport too.
        for (const auto& Viewport : LevelEditor.GetViewports())
        {
            if (Viewport.IsValid() && Focus.IsFocusWithin(Viewport->AsWidget()))
            {
                return true;
            }
        }
        return false;
    }

    bool IsFocusInSceneOutliner(const FPromptFocusContext& Focus, const ILevelEditor& LevelEditor)
    {
#if RIDER_UE_5_1_OR_LATER
        // Outliners 1 to 4.
        for (const TWeakPtr<ISceneOutliner>& Outliner : LevelEditor.GetAllSceneOutliners())
        {
            if (Focus.IsFocusWithin(Outliner.Pin()))
            {
                return true;
            }
        }
        return false;
#else
        return Focus.IsFocusWithin(LevelEditor.GetSceneOutliner());
#endif
    }

    /**
     * Matches the whole Details tab, not only its details view: the actor name, the search box and the component tree
     * are next to the details view in SActorDetails, not in it.
     */
    bool IsFocusInDetails(const FPromptFocusContext& Focus, const FLevelEditorModule& LevelEditorModule)
    {
        if (!Focus.ActiveTab.IsValid() || Focus.ActiveTabManager != LevelEditorModule.GetLevelEditorTabManager())
        {
            return false;
        }
#if RIDER_LEVEL_EDITOR_TAB_IDS_EXPORTED
        const FName DetailsTabIds[] = {
            LevelEditorTabIds::LevelEditorSelectionDetails,
            LevelEditorTabIds::LevelEditorSelectionDetails2,
            LevelEditorTabIds::LevelEditorSelectionDetails3,
            LevelEditorTabIds::LevelEditorSelectionDetails4,
        };
#else
        const auto& DetailsTabIds = EngineNames::LevelEditorSelectionDetails;
#endif
        const FName TabType = Focus.ActiveTab->GetLayoutIdentifier().TabType;
        for (const FName& Id : DetailsTabIds)
        {
            if (TabType == Id)
            {
                return true;
            }
        }
        return false;
    }
}

TOptional<FLevelEditorMatch> FLevelEditorContextProvider::MatchFocus(const FPromptFocusContext& Focus) const
{
    // Do not load the module: if it is not loaded, the level editor is not open.
    FLevelEditorModule* LevelEditorModule = FModuleManager::GetModulePtr<FLevelEditorModule>(EngineNames::LevelEditorModule);
    const TSharedPtr<ILevelEditor> LevelEditor = LevelEditorModule ? LevelEditorModule->GetFirstLevelEditor() : nullptr;
    if (!LevelEditor.IsValid())
    {
        return {};
    }
    if (IsFocusInViewport(Focus, *LevelEditor)
        || IsFocusInSceneOutliner(Focus, *LevelEditor)
        || IsFocusInDetails(Focus, *LevelEditorModule))
    {
        return FLevelEditorMatch();
    }

    return {};
}

void FLevelEditorContextProvider::Collect(const FLevelEditorMatch&, FPromptContextBuilder& Context) const
{
    const UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    if (!World)
    {
        return;
    }

    const FString PackageName = World->GetOutermost()->GetName();
    // A new level lives in a transient package, for example /Temp/Untitled, that has no file to point to.
    const bool bIsSaved = !PackageName.StartsWith(TEXT("/Temp/"));

    Context.AddItem(PromptContextItem(
        PromptContextItemKind::Level,
        World->GetMapName(),
        bIsSaved ? rd::optional<FString>(PackageName) : rd::optional<FString>(),
        {}));

    AddSelected<AActor>(Context, GEditor->GetSelectedActors(), *World, PromptContextItemKind::Actor,
        [](const AActor& Actor) { return Actor.GetActorLabel(); });

    // The editor selects components (in the viewport or in the component tree of the details panel) only when
    // a single actor is selected, so these are components of that actor.
    AddSelected<UActorComponent>(Context, GEditor->GetSelectedComponents(), *World, PromptContextItemKind::Component,
        [](const UActorComponent& Component) { return Component.GetName(); });
}

#undef RIDER_UE_5_1_OR_LATER
