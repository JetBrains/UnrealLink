#pragma once

#include "IPromptContextProvider.h"
#include "Context/PromptContextScope.h"

/** Gives the context from the focused level editor. */
class FLevelEditorContextProvider final : public IPromptContextProvider
{
public:
    virtual EPromptContextScope GetScope() const override { return EPromptContextScope::LevelEditor; }
    virtual void Collect(const FPromptScopeTarget& Target, TArray<rd::Wrapper<PromptContextItem>>& OutItems) const override;
};
