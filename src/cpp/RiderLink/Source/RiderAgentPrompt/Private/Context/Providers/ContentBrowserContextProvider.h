#pragma once

#include "IPromptContextProvider.h"
#include "Context/ContentBrowserTracker.h"

/** Gives the context from the content browser that has the focus: its selection. */
class FContentBrowserContextProvider final : public TPromptContextProvider<FContentBrowserSelection>
{
public:
    virtual FString GetDebugName() const override { return TEXT("ContentBrowser"); }
protected:
    virtual TOptional<FContentBrowserSelection> MatchFocus(const FPromptFocusContext& Focus) const override;
    virtual void Collect(const FContentBrowserSelection& Selection, FPromptContextBuilder& Context) const override;
};
