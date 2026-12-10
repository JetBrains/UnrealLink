#include "RiderAgentPrompt.h"

#include "ContentBrowserTracker.h"
#include "PromptScopes.h"
#include "PromptGestureProcessor.hpp"
#include "PromptNavigationHandler.h"

#define LOCTEXT_NAMESPACE "FRiderAgentPromptModule"
DEFINE_LOG_CATEGORY(FLogRiderAgentPromptModule);
IMPLEMENT_MODULE(FRiderAgentPromptModule, RiderAgentPrompt);

void FRiderAgentPromptModule::StartupModule()
{
    FContentBrowserTracker::Register();
    // Ctrl+Ctrl collects the context and a click on its chip in Rider navigates back to it, through the same scopes.
    const TSharedRef<const FPromptScopes> ContextCollector =
        MakeShared<FPromptScopes>(FPromptScopes::CreateDefault());
    PromptGestureProcessor = FPromptGestureProcessor::Register(ContextCollector);
    PromptNavigationHandler = MakeUnique<FPromptNavigationHandler>(ContextCollector);
}

void FRiderAgentPromptModule::ShutdownModule()
{
    PromptNavigationHandler.Reset();
    FPromptGestureProcessor::Unregister(PromptGestureProcessor);
    FContentBrowserTracker::Unregister();
}

#undef LOCTEXT_NAMESPACE
