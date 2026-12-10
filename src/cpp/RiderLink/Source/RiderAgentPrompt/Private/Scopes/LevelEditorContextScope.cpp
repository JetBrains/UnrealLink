#include "LevelEditorContextScope.h"

#include "ContentBrowserContextScope.h"
#include "EngineNames.h"
#include "PromptContextBuilder.h"
#include "PromptContextItemKindName.h"
#include "PromptFocusContext.h"

#include "Components/ActorComponent.h"
#include "Editor.h"
#include "Engine/Selection.h"
#include "Engine/World.h"
#include "Framework/Docking/TabManager.h"
#include "GameFramework/Actor.h"
#include "IDetailsView.h"
#include "ILevelEditor.h"
#include "ISceneOutliner.h"
#include "LevelEditor.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "ScopedTransaction.h"
#include "SLevelViewport.h"
#include "UObject/Class.h"
#include "UObject/Package.h"
#include "Widgets/Docking/SDockTab.h"

#define RIDER_UE_5_1_OR_LATER (ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 1))

namespace
{
    using JetBrains::EditorPlugin::PromptContextAttribute;
    using JetBrains::EditorPlugin::PromptContextItem;
    using JetBrains::EditorPlugin::PromptContextItemKind;

    namespace LevelEditorAttributeNames
    {
        /** The short name of a native class, for example StaticMeshActor. */
        const TCHAR* const ClassName = TEXT("className");
        /** The object path of a Blueprint class. */
        const TCHAR* const ClassPath = TEXT("classPath");
    }

    using FAttributes = TArray<rd::Wrapper<PromptContextAttribute>>;

    // Focus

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
     * @return the ID of the focused Details tab of the level editor, or NAME_None.
     */
    FName GetFocusedDetailsTab(const FPromptFocusContext& Focus, const FLevelEditorModule& LevelEditorModule)
    {
        if (!Focus.ActiveTab.IsValid() || Focus.ActiveTabManager != LevelEditorModule.GetLevelEditorTabManager())
        {
            return NAME_None;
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
                return Id;
            }
        }
        return NAME_None;
    }

    /** SActorDetails gives its details view the ID of its tab. */
    TSharedPtr<IDetailsView> FindDetailsView(const FName DetailsTab)
    {
        const FPropertyEditorModule* PropertyEditor =
            FModuleManager::GetModulePtr<FPropertyEditorModule>(EngineNames::PropertyEditorModule);
        return PropertyEditor ? PropertyEditor->FindDetailView(DetailsTab) : nullptr;
    }

    // Selection

    template <typename T>
    struct TItemTraits;

    template <>
    struct TItemTraits<AActor>
    {
        static PromptContextItemKind Kind() { return PromptContextItemKind::Actor; }
        /** The name the user sees in the scene outliner. */
        static FString DisplayName(const AActor& Actor) { return Actor.GetActorLabel(); }
    };

    template <>
    struct TItemTraits<UActorComponent>
    {
        static PromptContextItemKind Kind() { return PromptContextItemKind::Component; }
        /** The name the user sees in the component tree. */
        static FString DisplayName(const UActorComponent& Component) { return Component.GetName(); }
    };

    template <typename T>
    rd::Wrapper<PromptContextItem> ContextItemFromObject(const T* Object)
    {
        const PromptContextItemKind Kind = TItemTraits<T>::Kind();
        FAttributes Attributes;
        if (const UClass* Class = Object->GetClass())
        {
            if (Class->HasAnyClassFlags(CLASS_Native))
            {
                Attributes.Add(rd::wrapper::make_wrapper<PromptContextAttribute>(LevelEditorAttributeNames::ClassName, Class->GetName()));
            }
            else
            {
                Attributes.Add(rd::wrapper::make_wrapper<PromptContextAttribute>(LevelEditorAttributeNames::ClassPath, Class->GetPathName()));
            }
        }
        return rd::wrapper::make_wrapper<PromptContextItem>(
            Kind,
            TItemTraits<T>::DisplayName(*Object),
            rd::optional<FString>(Object->GetPathName()),
            MoveTemp(Attributes));
    }

    template <typename T>
    void TryAddItemFromObject(FPromptContextBuilder& Context, const T* Object)
    {
        const PromptContextItemKind Kind = TItemTraits<T>::Kind();
        Context.TryAdd(Kind, [Object]{ return ContextItemFromObject(Object); });
    }

    template <typename T>
    void TakeFirst(FPromptContextBuilder& Context, USelection* Selection)
    {
        if (!Selection)
        {
            return;
        }
        int32 NumVisited = 0;
        const PromptContextItemKind Kind = TItemTraits<T>::Kind();
        for (FSelectionIterator It(*Selection); It && !Context.IsFull(Kind); ++It, ++NumVisited)
        {
            if (const T* Object = Cast<T>(*It))
            {
                TryAddItemFromObject(Context, Object);
            }
        }
        if (Context.IsFull(Kind))
            Context.AddOmitted(Kind, Selection->Num() - NumVisited);
    }

    /**
     * The viewports and the scene outliners share the selection of the editor. Outliner folders are not in it.
     * The editor selects components only when a single actor is selected, so these are components of that actor.
     */
    void AddEditorSelection(FPromptContextBuilder& Context)
    {
        TakeFirst<AActor>(Context, GEditor->GetSelectedActors());
        TakeFirst<UActorComponent>(Context, GEditor->GetSelectedComponents());
    }

    /**
     * A details view shows the selected actors or, when components are picked in its component tree, those components.
     */
    void AddDetailsViewSelection(FPromptContextBuilder& Context, const IDetailsView& DetailsView)
    {
        TSet<const AActor*> SeenActors;
        const TArray<TWeakObjectPtr<UObject>>& Objects = DetailsView.GetSelectedObjects();
        for (int32 Index = 0; Index < Objects.Num(); ++Index)
        {
            const UObject* Object = Objects[Index].Get();
            if (const AActor* Actor = Cast<AActor>(Object))
            {
                if (!SeenActors.Contains(Actor))
                {
                    TryAddItemFromObject(Context, Actor);
                    SeenActors.Add(Actor);
                }
            }
            else if (const UActorComponent* Component = Cast<UActorComponent>(Object))
            {
                // normally we don't expect more than 1 actor here. keeping uniqueness check as safety net
                const AActor* Owner = Component->GetOwner();
                if (Owner && !SeenActors.Contains(Owner))
                {
                    TryAddItemFromObject(Context, Owner);
                    SeenActors.Add(Owner);
                }
                TryAddItemFromObject(Context, Component);
            }
        }
    }

    void AddLevel(FPromptContextBuilder& Context, const UWorld& World)
    {
        const FString PackageName = World.GetOutermost()->GetName();
        // A new level lives in a transient package, for example /Temp/Untitled, that has no file to point to.
        const bool bIsSaved = !PackageName.StartsWith(TEXT("/Temp/"));

        Context.TryAdd(PromptContextItem(
            PromptContextItemKind::Level,
            World.GetMapName(),
            bIsSaved ? rd::optional<FString>(PackageName) : rd::optional<FString>(),
            {}));
    }

    // Navigation

    /**
     * @return the object if it is loaded and in World. Loads nothing: an object of another level or an unloaded one is not found.
     */
    template <typename T>
    T* FindInWorld(const FString& Path, const UWorld& World)
    {
        T* Object = FindObject<T>(nullptr, *Path);
        return IsValid(Object) && Object->GetWorld() == &World ? Object : nullptr;
    }

    /** Brings the level editor tab to the front. */
    void ShowLevelEditor()
    {
        const FLevelEditorModule* LevelEditorModule = FModuleManager::GetModulePtr<FLevelEditorModule>(EngineNames::LevelEditorModule);
        const TSharedPtr<SDockTab> Tab = LevelEditorModule ? LevelEditorModule->GetLevelEditorTab() : nullptr;
        if (Tab.IsValid())
        {
            FGlobalTabmanager::Get()->DrawAttention(Tab.ToSharedRef());
        }
    }

    /**
     * Sets the selection of the editor in one undoable step, moves the viewport cameras to the actors and shows the level editor.
     */
    void SelectInLevelEditor(const TArray<AActor*>& Actors, const TArray<UActorComponent*>& Components)
    {
        const FScopedTransaction Transaction(NSLOCTEXT("RiderAgentPrompt", "SelectFromRider", "Select from Rider"));

        USelection* SelectedActors = GEditor->GetSelectedActors();
        SelectedActors->Modify();
        SelectedActors->BeginBatchSelectOperation();
        GEditor->SelectNone(false, true, false);
        GEditor->GetSelectedComponents()->DeselectAll();
        for (AActor* Actor : Actors)
        {
            GEditor->SelectActor(Actor, true, false, true);
        }
        for (UActorComponent* Component : Components)
        {
            GEditor->SelectComponent(Component, true, false, true);
        }
        SelectedActors->EndBatchSelectOperation(false);
        GEditor->NoteSelectionChange();

        GEditor->MoveViewportCamerasToActor(Actors, true);
        ShowLevelEditor();
    }

    bool SelectActors(const TArray<FString>& Paths, const UWorld& World)
    {
        TArray<AActor*> Actors;
        for (const FString& Path : Paths)
        {
            if (AActor* Actor = FindInWorld<AActor>(Path, World))
            {
                Actors.AddUnique(Actor);
            }
        }
        if (Actors.Num() == 0)
        {
            return false;
        }
        SelectInLevelEditor(Actors, {});
        return true;
    }

    /** The editor selects components only when a single actor is selected. Components of several actors select those actors. */
    bool SelectComponents(const TArray<FString>& Paths, const UWorld& World)
    {
        TArray<UActorComponent*> Components;
        TSet<AActor*> Owners;
        for (const FString& Path : Paths)
        {
            UActorComponent* Component = FindInWorld<UActorComponent>(Path, World);
            if (AActor* Owner = Component ? Component->GetOwner() : nullptr)
            {
                Components.Add(Component);
                Owners.Add(Owner);
            }
        }
        if (Owners.Num() == 0)
        {
            return false;
        }
        SelectInLevelEditor(Owners.Array(), Owners.Num() == 1 ? Components : TArray<UActorComponent*>());
        return true;
    }
}

TOptional<FLevelEditorMatch> FLevelEditorContextScope::MatchFocus(const FPromptFocusContext& Focus) const
{
    // Do not load the module: if it is not loaded, the level editor is not open.
    FLevelEditorModule* LevelEditorModule = FModuleManager::GetModulePtr<FLevelEditorModule>(EngineNames::LevelEditorModule);
    const TSharedPtr<ILevelEditor> LevelEditor = LevelEditorModule ? LevelEditorModule->GetFirstLevelEditor() : nullptr;
    if (!LevelEditor.IsValid() || !Focus.IsFocusInMajorTab(LevelEditorModule->GetLevelEditorTab()))
    {
        return {};
    }

    FLevelEditorMatch Match;
    if (IsFocusInViewport(Focus, *LevelEditor) || IsFocusInSceneOutliner(Focus, *LevelEditor))
    {
        Match.Source = ELevelEditorSelectionSource::Editor;
        return Match;
    }

    const FName DetailsTab = GetFocusedDetailsTab(Focus, *LevelEditorModule);
    const TSharedPtr<IDetailsView> DetailsView = DetailsTab.IsNone() ? nullptr : FindDetailsView(DetailsTab);
    if (DetailsView.IsValid())
    {
        Match.Source = ELevelEditorSelectionSource::DetailsView;
        Match.DetailsView = DetailsView;
    }
    return Match;
}

void FLevelEditorContextScope::Collect(const FLevelEditorMatch& Match, FPromptContextBuilder& Context) const
{
    const UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    if (!World)
    {
        return;
    }
    AddLevel(Context, *World);

    switch (Match.Source)
    {
    case ELevelEditorSelectionSource::None:
        // Another part of the level editor has the focus: the level only.
        return;
    case ELevelEditorSelectionSource::Editor:
        AddEditorSelection(Context);
        break;
    case ELevelEditorSelectionSource::DetailsView:
        if (const TSharedPtr<IDetailsView> DetailsView = Match.DetailsView.Pin())
        {
            AddDetailsViewSelection(Context, *DetailsView);
        }
        break;
    }
}

bool FLevelEditorContextScope::CanNavigateToKind(PromptContextItemKind Kind) const
{
    return Kind == PromptContextItemKind::Level ||
           Kind == PromptContextItemKind::Actor ||
           Kind == PromptContextItemKind::Component;
}

bool FLevelEditorContextScope::Navigate(PromptContextItemKind Kind, const TArray<rd::Wrapper<PromptContextItem>>& Items) const
{
    TArray<FString> Paths;
    for (const rd::Wrapper<PromptContextItem>& Item : Items)
    {
        const rd::optional<FString>& Path = Item->get_path();
        if (Path.has_value() && !Path->IsEmpty())
        {
            Paths.Add(*Path);
        }
    }
    if (Paths.Num() == 0)
    {
        return false;
    }

    if (Kind == PromptContextItemKind::Level)
    {
        return FContentBrowserContextScope::SyncBrowserToAssets(Paths);
    }

    // Actors and components are selected only in the level that is open now.
    const UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    if (!World)
    {
        return false;
    }
    switch (Kind)
    {
    case PromptContextItemKind::Actor:
        return SelectActors(Paths, *World);
    case PromptContextItemKind::Component:
        return SelectComponents(Paths, *World);
    default:
        return false;
    }
}

#undef RIDER_UE_5_1_OR_LATER
