#include "LevelEditorContextProvider.h"

#include "UE4Library/PromptContextItem.Pregenerated.h"

#include "Components/ActorComponent.h"
#include "Editor.h"
#include "Engine/Selection.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "UObject/Package.h"

namespace
{
    /** The prompt gets at most this many selected actors or components, so that a big selection does not flood it. */
    constexpr int32 MaxSelectedObjects = 20;

    /**
     * The objects of type T in Selection that belong to World. The viewport and the outliner share the selection.
     * Outliner folders are not in it.
     */
    template <typename T>
    TArray<const T*> GetSelected(USelection* Selection, const UWorld& World)
    {
        TArray<const T*> Objects;
        if (!Selection)
        {
            return Objects;
        }
        for (FSelectionIterator It(*Selection); It && Objects.Num() < MaxSelectedObjects; ++It)
        {
            const T* Object = Cast<T>(*It);
            if (Object && Object->GetWorld() == &World)
            {
                Objects.Add(Object);
            }
        }
        return Objects;
    }

    rd::Wrapper<IPromptContextProvider::PromptContextItem> MakeItem(
        const JetBrains::EditorPlugin::PromptContextItemKind Kind, const FString& DisplayName, const UObject& Object)
    {
        return IPromptContextProvider::PromptContextItem(Kind, DisplayName, rd::optional<FString>(Object.GetPathName()));
    }
}

void FLevelEditorContextProvider::Collect(const FPromptScopeTarget&, TArray<rd::Wrapper<PromptContextItem>>& OutItems) const
{
    const UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    if (!World)
    {
        return;
    }

    const FString PackageName = World->GetOutermost()->GetName();
    // A new level lives in a transient package, for example /Temp/Untitled, that has no file to point to.
    const bool bIsSaved = !PackageName.StartsWith(TEXT("/Temp/"));

    OutItems.Add(PromptContextItem(
        JetBrains::EditorPlugin::PromptContextItemKind::Level,
        World->GetMapName(),
        bIsSaved ? rd::optional<FString>(PackageName) : rd::optional<FString>()));

    for (const AActor* Actor : GetSelected<AActor>(GEditor->GetSelectedActors(), *World))
    {
        OutItems.Add(MakeItem(JetBrains::EditorPlugin::PromptContextItemKind::Actor, Actor->GetActorLabel(), *Actor));
    }

    // The editor selects components (in the viewport or in the component tree of the details panel) only when
    // a single actor is selected, so these are components of that actor.
    for (const UActorComponent* Component : GetSelected<UActorComponent>(GEditor->GetSelectedComponents(), *World))
    {
        OutItems.Add(MakeItem(JetBrains::EditorPlugin::PromptContextItemKind::Component, Component->GetName(), *Component));
    }
}
