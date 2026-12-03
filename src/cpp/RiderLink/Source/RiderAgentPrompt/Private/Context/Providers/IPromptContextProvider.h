#pragma once

#include "CoreMinimal.h"
#include "Context/PromptContextScope.h"
#include "types/wrapper.h"

struct FPromptScopeTarget;

namespace JetBrains
{
namespace EditorPlugin
{
    class PromptContextItem;
}
}

/**
 * Gives the prompt context of one EPromptContextScope.
 * All implementations should be registered in FPromptContextCollector::CreateDefault.
 */
class IPromptContextProvider
{
public:
    using PromptContextItem = JetBrains::EditorPlugin::PromptContextItem;

    virtual ~IPromptContextProvider() = default;

    virtual EPromptContextScope GetScope() const = 0;

    /** Adds the context items of the focused scope. Target.Scope is always GetScope(). */
    virtual void Collect(const FPromptScopeTarget& Target, TArray<rd::Wrapper<PromptContextItem>>& OutItems) const = 0;
};
