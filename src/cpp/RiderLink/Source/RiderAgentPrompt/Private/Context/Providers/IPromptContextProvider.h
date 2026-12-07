#pragma once

#include "CoreMinimal.h"
#include "Context/PromptContextScope.h"

class FPromptContextBuilder;
struct FPromptScopeTarget;

/**
 * Gives the prompt context of one EPromptContextScope.
 * All implementations should be registered in FPromptContextCollector::CreateDefault.
 */
class IPromptContextProvider
{
public:
    virtual ~IPromptContextProvider() = default;

    virtual EPromptContextScope GetScope() const = 0;

    /** Adds the context of the focused scope to Context. Target.Scope is always GetScope(). */
    virtual void Collect(const FPromptScopeTarget& Target, FPromptContextBuilder& Context) const = 0;
};
