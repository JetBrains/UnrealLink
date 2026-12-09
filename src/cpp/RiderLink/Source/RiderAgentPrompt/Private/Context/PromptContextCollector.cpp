#include "PromptContextCollector.h"

#include "PromptFocusContext.h"
#include "Providers/ContentBrowserContextProvider.h"
#include "Providers/LevelEditorContextProvider.h"
#include "RiderAgentPrompt.h"
#include "RiderLogMacros.h"

FPromptContextCollector FPromptContextCollector::CreateDefault()
{
    FPromptContextCollector Collector;
    // The order is the precedence. The first one matching the focus wins.
    Collector.RegisterProvider(MakeUnique<FContentBrowserContextProvider>());
    Collector.RegisterProvider(MakeUnique<FLevelEditorContextProvider>());
    return Collector;
}

void FPromptContextCollector::RegisterProvider(TUniquePtr<IPromptContextProvider> Provider)
{
    check(Provider.IsValid());
    Providers.Add(MoveTemp(Provider));
}

FPromptContextBuilder FPromptContextCollector::Capture() const
{
    check(IsInGameThread());
    FPromptContextBuilder Context;
    const FPromptFocusContext Focus = FPromptFocusContext::Capture();
    if (Focus.FocusedWidget.IsValid())
    {
        for (const TUniquePtr<IPromptContextProvider>& Provider : Providers)
        {
            if (Provider->TryCollect(Focus, Context))
            {
                RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "Provider %ls collected %d context items",
                    *Provider->GetDebugName(), Context.NumItems());
                return Context;
            }
        }
    }
    RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "No known scope has the focus, the prompt gets no editor context");
    return Context;
}
