#pragma once

#include "IPromptContextScope.h"
#include "ContentBrowserTracker.h"

class IContentBrowserSingleton;

/** Gives the context from the content browser that has the focus: its selection. */
class FContentBrowserContextScope final : public TPromptContextScope<FTrackedContentBrowserSelection>
{
public:
    virtual FString GetDebugName() const override { return TEXT("ContentBrowser"); }

    /**
     * Selects the assets in a content browser. Other scopes use it too, for example to show a level.
     * @param Paths object paths (/Game/Maps/Foo.Foo) or package names (/Game/Maps/Foo).
     * @return false if none of the assets is found.
     */
    static bool SyncBrowserToAssets(const TArray<FString>& Paths);

protected:
    virtual TOptional<FTrackedContentBrowserSelection> MatchFocus(const FPromptFocusContext& Focus) const override;
    virtual void Collect(const FTrackedContentBrowserSelection& Selection, FPromptContextBuilder& Context) const override;

    virtual bool CanNavigateToKind(JetBrains::EditorPlugin::PromptContextItemKind Kind) const override;
    virtual bool Navigate(JetBrains::EditorPlugin::PromptContextItemKind Kind,
        const TArray<rd::Wrapper<JetBrains::EditorPlugin::PromptContextItem>>& Items) const override;
private:
    static bool SyncBrowserToAssets(IContentBrowserSingleton& ContentBrowser, const TArray<FString>& Paths);
};
