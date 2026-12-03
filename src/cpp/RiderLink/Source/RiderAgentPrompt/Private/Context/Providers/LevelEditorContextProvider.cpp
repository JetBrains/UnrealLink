#include "LevelEditorContextProvider.h"

#include "UE4Library/PromptContextItem.Pregenerated.h"

#include "Editor.h"
#include "Engine/World.h"
#include "UObject/Package.h"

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
}
