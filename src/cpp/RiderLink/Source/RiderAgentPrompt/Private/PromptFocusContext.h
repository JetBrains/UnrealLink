#pragma once

#include "CoreMinimal.h"

class FTabManager;
class SDockTab;
class SWidget;

/** A snapshot of where the keyboard focus is in the editor UI. */
struct FPromptFocusContext
{
    /** Call on the game thread. */
    static FPromptFocusContext Capture();

    /** The widget with the keyboard focus. Null if no widget has the focus. */
    TSharedPtr<SWidget> FocusedWidget;

    /** The tab whose content has the focused widget. Null if the focus is not in a tab. */
    TSharedPtr<SDockTab> ActiveTab;

    TSharedPtr<FTabManager> ActiveTabManager;

    /** The major tab that owns ActiveTabManager, for example the level editor tab. Null for tabs of the global tab manager. */
    TSharedPtr<SDockTab> MajorTab;

    /** @return true if the focused widget is Container or is in it. */
    bool IsFocusWithin(const TSharedPtr<SWidget>& Container) const;

    /** @return true if the focus is in Tab: in its own content or in one of its tabs, also in a floating window. */
    bool IsFocusInMajorTab(const TSharedPtr<SDockTab>& Tab) const;
};
