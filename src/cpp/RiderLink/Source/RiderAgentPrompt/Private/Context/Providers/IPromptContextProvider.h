#pragma once

#include "CoreMinimal.h"
#include "Misc/Optional.h"

struct FPromptFocusContext;
class FPromptContextBuilder;

/**
 * Gives the prompt context when the focus is in that part of the editor.
 * NOTE: Implement TPromptContextProvider, not this interface. Register the implementation in FPromptContextCollector::CreateDefault.
 */
class IPromptContextProvider
{
public:
    virtual ~IPromptContextProvider() = default;

    virtual FString GetDebugName() const = 0;

    /**
     * Call on the game thread.
     * @return true if the focus is in this scope: then the context of the scope is added to Context. Otherwise Context is not changed.
     */
    virtual bool TryCollect(const FPromptFocusContext& Focus, FPromptContextBuilder& Context) const = 0;
};

/**
 * Splits TryCollect in two steps: MatchFocus finds out if the focus is in the scope, Collect gives the context.
 * @tparam TMatch what MatchFocus found in the focus and Collect needs, so that Collect does not look for it again.
 */
template <typename TMatch>
class TPromptContextProvider : public IPromptContextProvider
{
public:
    virtual bool TryCollect(const FPromptFocusContext& Focus, FPromptContextBuilder& Context) const override final
    {
        const TOptional<TMatch> Match = MatchFocus(Focus);
        if (!Match.IsSet())
        {
            return false;
        }
        Collect(Match.GetValue(), Context);
        return true;
    }

protected:
    /** Only looks at the focus, gives no context. @return unset if the focus is not in this scope. */
    virtual TOptional<TMatch> MatchFocus(const FPromptFocusContext& Focus) const = 0;

    /** Adds the context of the scope to Context. */
    virtual void Collect(const TMatch& Match, FPromptContextBuilder& Context) const = 0;
};
