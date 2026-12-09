#include "RiderAgentPrompt.h"

#include "Context/ContentBrowserTracker.h"
#include "PromptGestureProcessor.hpp"

#define LOCTEXT_NAMESPACE "FRiderAgentPromptModule"
DEFINE_LOG_CATEGORY(FLogRiderAgentPromptModule);
IMPLEMENT_MODULE(FRiderAgentPromptModule, RiderAgentPrompt);

void FRiderAgentPromptModule::StartupModule()
{
    FContentBrowserTracker::Register();
    PromptGestureProcessor = FPromptGestureProcessor::Register();
}

void FRiderAgentPromptModule::ShutdownModule()
{
    FPromptGestureProcessor::Unregister(PromptGestureProcessor);
    FContentBrowserTracker::Unregister();
}

#undef LOCTEXT_NAMESPACE
