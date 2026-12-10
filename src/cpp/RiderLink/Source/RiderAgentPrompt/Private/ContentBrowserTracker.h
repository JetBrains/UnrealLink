#pragma once

#include "CoreMinimal.h"
#include "ContentBrowserDelegates.h"

class SWidget;

/** The selection of one content browser, readable only while the browser shows the Project content source. */
class FTrackedContentBrowserSelection
{
public:
    FTrackedContentBrowserSelection() = default;

    /**
     * Gives the selection of the focused part of the browser: its asset view or its folder tree.
     * @return false if the browser cannot give its selection now.
     */
    bool Read(TArray<FAssetData>& OutAssets, TArray<FString>& OutFolders) const;

private:
    friend class FContentBrowserTracker;

    FTrackedContentBrowserSelection(TWeakPtr<FUICommandList> InCommands, FOnContentBrowserGetSelection InGetSelection);

    /**
     * In UE 5.6+ the browser drops its command list when it stops showing the Project content source
     * (SContentBrowser::UnbindCommands) and binds a new one when it shows again, so this pointer expires.
     */
    TWeakPtr<FUICommandList> Commands;

    /** Bound to the browser widget, unbound when the widget is destroyed. */
    FOnContentBrowserGetSelection GetSelection;
};

/**
 * Subscribes to Content Browser Widgets command bindings.
 * Register before the editor creates its UI: a browser that binds its commands before Register is not known.
 */
class FContentBrowserTracker
{
public:
    /** Loads the content browser module and adds the command extender. */
    static void Register();
    static void Unregister();

    /**
     * @param Widget a widget, for example a parent of the focused widget.
     * @param OutSelection set to the selection of the browser if Widget is a content browser.
     * @return true if Widget is a content browser.
     */
    static bool FindBrowser(const SWidget& Widget, FTrackedContentBrowserSelection& OutSelection);

private:
    /** The command extender: a browser calls it each time it binds its commands. */
    static void OnBindCommands(TSharedRef<FUICommandList> CommandList, FOnContentBrowserGetSelection GetSelection);/** In the order the browsers bound their commands, so the last binding of a browser is its newest one. */

    static TArray<FTrackedContentBrowserSelection> ContentBrowserBindings;
    static FDelegateHandle ExtenderHandle;
};
