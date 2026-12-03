#include "PromptContextCollector.h"

#include "PromptFocusContext.h"
#include "PromptScopeResolver.h"
#include "Providers/LevelEditorContextProvider.h"
#include "RiderAgentPrompt.h"
#include "RiderLogMacros.h"
#include "UE4Library/PromptContextItem.Pregenerated.h"

FPromptContextCollector FPromptContextCollector::CreateDefault()
{
    FPromptContextCollector Collector;
    Collector.RegisterProvider(MakeUnique<FLevelEditorContextProvider>());
    return Collector;
}

void FPromptContextCollector::RegisterProvider(TUniquePtr<IPromptContextProvider> Provider)
{
    check(Provider.IsValid());
    const EPromptContextScope Scope = Provider->GetScope();
    ensureMsgf(!Providers.Contains(Scope), TEXT("The scope %s already has a provider"), LexToString(Scope));
    Providers.Add(Scope, MoveTemp(Provider));
}

TArray<rd::Wrapper<FPromptContextCollector::PromptContextItem>> FPromptContextCollector::Capture() const
{
    check(IsInGameThread());
    TArray<rd::Wrapper<PromptContextItem>> Items;
    const TOptional<FPromptScopeTarget> Target = FPromptScopeResolver::Resolve(FPromptFocusContext::Capture());
    if (!Target.IsSet())
    {
        RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "No known scope has the focus, the prompt gets no editor context");
        return Items;
    }

    const EPromptContextScope Scope = Target->Scope;
    const TUniquePtr<IPromptContextProvider>* Provider = Providers.Find(Scope);
    if (!Provider)
    {
        RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "The focused scope is %ls, it has no context provider yet",
            LexToString(Scope));
        return Items;
    }

    (*Provider)->Collect(Target.GetValue(), Items);
    RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "The focused scope is %ls, collected %d context items",
        LexToString(Scope), Items.Num());
    return Items;
}
