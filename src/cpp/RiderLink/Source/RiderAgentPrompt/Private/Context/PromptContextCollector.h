#pragma once

#include "CoreMinimal.h"
#include "Templates/UniquePtr.h"
#include "PromptContextBuilder.h"
#include "Providers/IPromptContextProvider.h"

/**
 * Collects the context of the prompt from the focused part of the editor.
 * The providers are asked in the order they were registered, and the first one whose scope has the focus gives the context.
 */
class FPromptContextCollector
{
public:
    /** @return a collector with the providers of all supported scopes. */
    static FPromptContextCollector CreateDefault();

    /**
     * Adds a provider after the ones already registered: the earlier provider wins when both scopes have the focus.
     * A scope has at most one provider.
     */
    void RegisterProvider(TUniquePtr<IPromptContextProvider> Provider);

    /** Call on the game thread. @return the context of the focused scope, empty if no scope has the focus. */
    FPromptContextBuilder Capture() const;

private:
    /** In the order of precedence. */
    TArray<TUniquePtr<IPromptContextProvider>> Providers;
};
