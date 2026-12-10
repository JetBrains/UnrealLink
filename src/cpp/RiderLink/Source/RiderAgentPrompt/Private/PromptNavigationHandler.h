#pragma once

#include "CoreMinimal.h"
#include "Containers/Queue.h"
#include "Containers/Ticker.h"
#include "lifetime/LifetimeDefinition.h"
#include "Runtime/Launch/Resources/Version.h"

#define RIDEAGENTPROMPT_USES_MPSC_QUEUE (ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 1))

namespace JetBrains
{
    namespace EditorPlugin
    { 
        class PromptContextItemNavigationRequest;
    }
}

class FPromptScopes;

/**
 * Handles RdEditorModel::navigateToContextItems: when the user opens a chip of the editor context in Rider,
 * brings the editor to the front and lets the scopes show the items of the chip.
 *
 * Subscribes on construction and unsubscribes on destruction. Construct and destroy on the game thread.
 */
class FPromptNavigationHandler
{
public:
    explicit FPromptNavigationHandler(TSharedRef<const FPromptScopes> ContextCollector);
    ~FPromptNavigationHandler();

    FPromptNavigationHandler(const FPromptNavigationHandler&) = delete; 
    FPromptNavigationHandler& operator=(const FPromptNavigationHandler&) = delete;

private:
    
    class FPendingRequests
    {
    public:
        explicit FPendingRequests(TSharedRef<const FPromptScopes> InContextCollector);

        /** Call on any thread. */
        void Enqueue(const JetBrains::EditorPlugin::PromptContextItemNavigationRequest& Request);

        /** Call on the game thread. */
        bool Drain(float /*DeltaTime*/);

    private:
        TSharedRef<const FPromptScopes> ContextCollector;

#if RIDEAGENTPROMPT_USES_MPSC_QUEUE
        TMpscQueue<TSharedPtr<const JetBrains::EditorPlugin::PromptContextItemNavigationRequest>> Queue;
#else
        TQueue<TSharedPtr<const JetBrains::EditorPlugin::PromptContextItemNavigationRequest>, EQueueMode::Mpsc> Queue;
#endif
    };

    TSharedRef<FPendingRequests, ESPMode::ThreadSafe> PendingRequests;

    rd::LifetimeDefinition LifetimeDefinition;

#if ENGINE_MAJOR_VERSION >= 5
    FTSTicker::FDelegateHandle DrainTicker;
#else
    FDelegateHandle DrainTicker;
#endif
};
