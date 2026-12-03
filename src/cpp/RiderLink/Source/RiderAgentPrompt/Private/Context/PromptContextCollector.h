#pragma once

#include "CoreMinimal.h"
#include "Templates/UniquePtr.h"
#include "Providers/IPromptContextProvider.h"

/**
 * Collects the context of the prompt from the focused part of the editor:
 * FPromptScopeResolver finds the focused scope, then the provider of that scope gives the items.
 */
class FPromptContextCollector
{
public:
    using PromptContextItem = IPromptContextProvider::PromptContextItem;

    /** @return a collector with the providers of all supported scopes. */
    static FPromptContextCollector CreateDefault();

    /** Sets the provider of Provider->GetScope(). A scope has at most one provider. */
    void RegisterProvider(TUniquePtr<IPromptContextProvider> Provider);

    /** Call on the game thread. @return the context of the focused scope, empty if no scope has the focus. */
    TArray<rd::Wrapper<PromptContextItem>> Capture() const;

private:
    TMap<EPromptContextScope, TUniquePtr<IPromptContextProvider>> Providers;
};
