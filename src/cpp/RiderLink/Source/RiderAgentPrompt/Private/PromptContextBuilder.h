#pragma once

#include "CoreMinimal.h"
#include "types/wrapper.h"
#include "UE4Library/PromptContext.Pregenerated.h"

/** Collects the context items of a prompt and how many objects of each kind were left out of them. */
class FPromptContextBuilder
{
    static constexpr int32 MaxItemsPerKind = 20;

public:
    using PromptContextItem = JetBrains::EditorPlugin::PromptContextItem;
    using PromptContextItemKind = JetBrains::EditorPlugin::PromptContextItemKind;

    /** @return true if no more items of Kind can be added. */
    bool IsFull(PromptContextItemKind Kind) const
    {
        const int32* AddedCount = Added.Find(Kind);
        return AddedCount && *AddedCount >= MaxItemsPerKind;
    }

    /** Adds the item, or counts it as omitted when its kind is full. Ignores a null item */
    void TryAdd(rd::Wrapper<PromptContextItem> Item)
    {
        if (!Item)
            return;

        if (!TryReserve(Item->get_kind()))
            return;

        Items.Add(MoveTemp(Item));
    }

    /**
     * Same as TryAdd(rd::Wrapper<PromptContextItem>), but runs MakeItem only when there is space for the item.
     * Use for expensive item creation.
     */
    template<typename FMakeItem>
    void TryAdd(PromptContextItemKind Kind, const FMakeItem& MakeItem)
    {
        if (!TryReserve(Kind))
            return;

        Items.Add(MakeItem());
    }

    /** Notes that Count objects of Kind are in the scope but TryAdd was not invoked for them. */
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
    /** Counts one more item of Kind: as added if there is space for it, otherwise as omitted. @return true if there was space. */
    bool TryReserve(PromptContextItemKind Kind)
    {
        int32& AddedCount = Added.FindOrAdd(Kind, 0);
        if (AddedCount < MaxItemsPerKind)
        {
            ++AddedCount;
            return true;
        }

        Omitted.FindOrAdd(Kind, 0) += 1;
        return false;
    }

    TArray<rd::Wrapper<PromptContextItem>> Items;
    TMap<PromptContextItemKind, int32> Added;
    TMap<PromptContextItemKind, int32> Omitted;
};
