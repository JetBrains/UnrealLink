#include "PromptFocusContext.h"

#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "Runtime/Launch/Resources/Version.h"
#include "Widgets/Docking/SDockTab.h"

namespace
{
    TSharedPtr<FTabManager> GetTabManagerOf(const TSharedRef<SDockTab>& Tab)
    {
#if ENGINE_MAJOR_VERSION >= 5
        return Tab->GetTabManagerPtr();
#else
        return Tab->GetTabManager();
#endif
    }
}

FPromptFocusContext FPromptFocusContext::Capture()
{
    check(IsInGameThread());
    FPromptFocusContext Context;
    if (!FSlateApplication::IsInitialized())
    {
        return Context;
    }

    Context.FocusedWidget = FSlateApplication::Get().GetKeyboardFocusedWidget();
    if (!Context.FocusedWidget.IsValid())
    {
        return Context;
    }

    // The global tab manager keeps the last minor tab that got the focus. The focus can leave it
    // without a change of the active tab, so check that the tab really has the focused widget.
    const TSharedPtr<SDockTab> ActiveTab = FGlobalTabmanager::Get()->GetActiveTab();
    if (ActiveTab.IsValid() && Context.IsFocusWithin(ActiveTab->GetContent()))
    {
        Context.ActiveTab = ActiveTab;
        Context.ActiveTabManager = GetTabManagerOf(ActiveTab.ToSharedRef());
        if (Context.ActiveTabManager.IsValid())
        {
            Context.MajorTab = Context.ActiveTabManager->GetOwnerTab();
        }
    }
    return Context;
}

bool FPromptFocusContext::IsFocusWithin(const TSharedPtr<SWidget>& Container) const
{
    if (!Container.IsValid())
    {
        return false;
    }
    for (TSharedPtr<SWidget> Widget = FocusedWidget; Widget.IsValid(); Widget = Widget->GetParentWidget())
    {
        if (Widget == Container)
        {
            return true;
        }
    }
    return false;
}

bool FPromptFocusContext::IsFocusInMajorTab(const TSharedPtr<SDockTab>& Tab) const
{
    if (!Tab.IsValid())
    {
        return false;
    }
    // A minor tab can float in its own window, out of the content of its major tab, so check the owner first.
    return MajorTab == Tab || IsFocusWithin(Tab->GetContent());
}
