#pragma once

#include "CoreMinimal.h"
#include "types/wrapper.h"
#include "UE4Library/PromptContext.Pregenerated.h"

/** Collects the context items of a prompt and how many objects of each kind were left out of them. */
class FPromptContextBuilder
{
public:
    using PromptContextItem = JetBrains::EditorPlugin::PromptContextItem;
    using PromptContextItemKind = JetBrains::EditorPlugin::PromptContextItemKind;

    void AddItem(rd::Wrapper<PromptContextItem> Item) { Items.Add(MoveTemp(Item)); }

    /** Notes that Count objects of Kind are in the scope but not in the items. */
    void AddOmitted(PromptContextItemKind Kind, int32 Count)
    {
        if (Count > 0)
        {
            Omitted.FindOrAdd(Kind, 0) += Count;
        }
    }

    int32 NumItems() const { return Items.Num(); }

    /** Moves the collected context into the model type. */
    JetBrains::EditorPlugin::PromptContext Build(JetBrains::EditorPlugin::PromptRequestKind RequestKind) &&;

private:
    TArray<rd::Wrapper<PromptContextItem>> Items;
    TMap<PromptContextItemKind, int32> Omitted;
};
