#include "LevelEditorContextProvider.h"

#include "Context/PromptContextBuilder.h"

#include "Components/ActorComponent.h"
#include "Editor.h"
#include "Engine/Selection.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "UObject/Package.h"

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
}

void FLevelEditorContextProvider::Collect(const FPromptScopeTarget&, FPromptContextBuilder& Context) const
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
