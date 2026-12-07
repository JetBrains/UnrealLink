#pragma once

#include "IPromptContextProvider.h"
#include "Context/PromptContextScope.h"

/** Gives the context from the focused content browser. */
class FContentBrowserContextProvider : public IPromptContextProvider
{
public:
	virtual EPromptContextScope GetScope() const override { return EPromptContextScope::ContentBrowser; }
	virtual void Collect(const FPromptScopeTarget& Target, FPromptContextBuilder& Context) const override;
};
