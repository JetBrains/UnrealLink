#include "IPromptContextScope.h"

#include "PromptContextItemKindName.h"
#include "RiderAgentPrompt.h"
#include "RiderLogMacros.h"
#include "UE4Library/PromptContextItem.Pregenerated.h"

bool IPromptContextScope::TryNavigate(JetBrains::EditorPlugin::PromptContextItemKind Kind, const TArray<rd::Wrapper<JetBrains::EditorPlugin::PromptContextItem>>& Items) const
{
    if (!CanNavigateToKind(Kind))
    {
        return false;
    }
    TArray<rd::Wrapper<JetBrains::EditorPlugin::PromptContextItem>> Filtered;
    for (const rd::Wrapper<JetBrains::EditorPlugin::PromptContextItem>& Item : Items)
    {
        if (Item->get_kind() != Kind)
        {
            RIDERLINK_LOG(FLogRiderAgentPromptModule, Warning, "Expected kind %ls, got item of kind %ls",
                          *GetPromptContextItemKindName(Kind), *GetPromptContextItemKindName(Item->get_kind()));
            continue;
        }
        Filtered.Add(Item);
    }
    return Navigate(Kind, Filtered);
}
