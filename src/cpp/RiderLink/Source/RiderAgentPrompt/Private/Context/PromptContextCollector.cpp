#include "PromptContextCollector.h"

#include "PromptFocusContext.h"
#include "PromptScopeResolver.h"
#include "Providers/ContentBrowserContextProvider.h"
#include "Providers/LevelEditorContextProvider.h"
#include "RiderAgentPrompt.h"
#include "RiderLogMacros.h"

FPromptContextCollector FPromptContextCollector::CreateDefault()
{
    FPromptContextCollector Collector;
    Collector.RegisterProvider(MakeUnique<FLevelEditorContextProvider>());
    Collector.RegisterProvider(MakeUnique<FContentBrowserContextProvider>());
    return Collector;
}

void FPromptContextCollector::RegisterProvider(TUniquePtr<IPromptContextProvider> Provider)
{
    check(Provider.IsValid());
    const EPromptContextScope Scope = Provider->GetScope();
    ensureMsgf(!Providers.Contains(Scope), TEXT("The scope %s already has a provider"), LexToString(Scope));
    Providers.Add(Scope, MoveTemp(Provider));
}

FPromptContextBuilder FPromptContextCollector::Capture() const
{
    check(IsInGameThread());
    FPromptContextBuilder Context;
    const TOptional<FPromptScopeTarget> Target = FPromptScopeResolver::Resolve(FPromptFocusContext::Capture());
    if (!Target.IsSet())
    {
        RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "No known scope has the focus, the prompt gets no editor context");
        return Context;
    }

    const EPromptContextScope Scope = Target->Scope;
    const TUniquePtr<IPromptContextProvider>* Provider = Providers.Find(Scope);
    if (!Provider)
    {
        RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "The focused scope is %ls, it has no context provider yet",
            LexToString(Scope));
        return Context;
    }

    (*Provider)->Collect(Target.GetValue(), Context);
    RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "The focused scope is %ls, collected %d context items",
        LexToString(Scope), Context.NumItems());
    return Context;
}
