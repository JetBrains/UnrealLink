#pragma once

#include "IPromptContextScope.h"
#include "ContentBrowserTracker.h"

/** Gives the context from the content browser that has the focus: its selection. */
class FContentBrowserContextScope final : public TPromptContextScope<FTrackedContentBrowserSelection>
{
public:
    virtual FString GetDebugName() const override { return TEXT("ContentBrowser"); }
    virtual bool TryNavigate(JetBrains::EditorPlugin::PromptContextItemKind Kind,
        const TArray<rd::Wrapper<JetBrains::EditorPlugin::PromptContextItem>>& Items) const override;
protected:
    virtual TOptional<FTrackedContentBrowserSelection> MatchFocus(const FPromptFocusContext& Focus) const override;
    virtual void Collect(const FTrackedContentBrowserSelection& Selection, FPromptContextBuilder& Context) const override;
};
