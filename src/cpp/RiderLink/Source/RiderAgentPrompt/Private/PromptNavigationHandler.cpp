#include "PromptNavigationHandler.h"

#include "PromptScopes.h"
#include "IRiderLink.hpp"
#include "RdEditorModel/RdEditorModel.Pregenerated.h"
#include "RiderAgentPrompt.h"
#include "RiderLogMacros.h"
#include "Runtime/Launch/Resources/Version.h"

#include "Containers/Ticker.h"
#include "Framework/Docking/TabManager.h"
#include "HAL/PlatformProcess.h"
#include "Widgets/SWindow.h"

#if RIDEAGENTPROMPT_USES_MPSC_QUEUE
#include "Containers/MpscQueue.h"
#else
#include "Containers/Queue.h"
#endif

namespace
{
    using JetBrains::EditorPlugin::RdEditorModel;

    /** Call on the RiderLink scheduler thread. */
    void AllowSetForegroundForEditor(const RdEditorModel& Model)
    {
#if PLATFORM_WINDOWS
        static const int32 CurrentProcessId = FPlatformProcess::GetCurrentProcessId();
        try
        {
            const rd::WiredRdTask<bool> Task = Model.get_allowSetForegroundWindow().sync(CurrentProcessId);
            if (!Task.is_succeeded() || !Task.value_or_throw().unwrap())
            {
                RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "Rider did not allow the editor to take the foreground");
            }
        }
        catch (const std::exception& Exception)
        {
            RIDERLINK_LOG(FLogRiderAgentPromptModule, Warning, "Rider did not allow the editor to take the foreground: %hs",
                Exception.what());
        }
#endif
    }
}

FPromptNavigationHandler::FPendingRequests::FPendingRequests(TSharedRef<const FPromptScopes> InContextCollector)
    : ContextCollector(MoveTemp(InContextCollector))
{
}

/** Call on any thread. */
void FPromptNavigationHandler::FPendingRequests::Enqueue(const JetBrains::EditorPlugin::PromptContextItemNavigationRequest& Request)
{
    Queue.Enqueue(MakeShared<const JetBrains::EditorPlugin::PromptContextItemNavigationRequest>(Request));
}

/** Call on the game thread. */
bool FPromptNavigationHandler::FPendingRequests::Drain(float /*DeltaTime*/)
{
    if (Queue.IsEmpty())
        return true;

    const TSharedPtr<SWindow> Window = FGlobalTabmanager::Get()->GetRootWindow();
    if (!Window.IsValid())
        return true;

    if (Window->IsWindowMinimized())
    {
        Window->Restore();
    }
    else
    {
        Window->HACK_ForceToFront();
    }

    TSharedPtr<const JetBrains::EditorPlugin::PromptContextItemNavigationRequest> Request;
    while (Queue.Dequeue(Request))
    {
        if (Request)
            ContextCollector->Navigate(Request->get_kind(), Request->get_items());
    }
    return true;
}

FPromptNavigationHandler::FPromptNavigationHandler(TSharedRef<const FPromptScopes> ContextCollector)
    : PendingRequests(MakeShared<FPendingRequests, ESPMode::ThreadSafe>(MoveTemp(ContextCollector)))
    , LifetimeDefinition(IRiderLinkModule::Get().CreateNestedLifetimeDefinition())
{
    check(IsInGameThread());

    // Subscribe first: if it throws, the members undo it, while the ticker would stay registered.
    IRiderLinkModule::Get().ViewModel(LifetimeDefinition.lifetime,
        [PendingRequests = PendingRequests](rd::Lifetime ModelLifetime, const RdEditorModel& Model)
        {
            Model.get_navigateToContextItems().advise(ModelLifetime,
                [PendingRequests, &Model](const JetBrains::EditorPlugin::PromptContextItemNavigationRequest& Request)
                {
                    AllowSetForegroundForEditor(Model);
                    PendingRequests->Enqueue(Request);
                });
        });

#if ENGINE_MAJOR_VERSION >= 5
    DrainTicker = FTSTicker::GetCoreTicker().AddTicker(
        FTickerDelegate::CreateSP(PendingRequests, &FPendingRequests::Drain));
#else
    DrainTicker = FTicker::GetCoreTicker().AddTicker(
        FTickerDelegate::CreateLambda(
            [WeakPendingRequests = TWeakPtr<FPendingRequests, ESPMode::ThreadSafe>(PendingRequests)](float DeltaTime)
            {
                const TSharedPtr<FPendingRequests, ESPMode::ThreadSafe> Pinned = WeakPendingRequests.Pin();
                return Pinned.IsValid() ? Pinned->Drain(DeltaTime) : false;
            }));
#endif
}

FPromptNavigationHandler::~FPromptNavigationHandler()
{
    check(IsInGameThread());
    LifetimeDefinition.terminate();
#if ENGINE_MAJOR_VERSION >= 5
    FTSTicker::GetCoreTicker().RemoveTicker(DrainTicker);
#else
    FTicker::GetCoreTicker().RemoveTicker(DrainTicker);
#endif
}
