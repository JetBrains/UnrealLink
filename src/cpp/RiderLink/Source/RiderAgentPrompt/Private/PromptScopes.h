#pragma once

#include "CoreMinimal.h"
#include "Templates/UniquePtr.h"
#include "PromptContextBuilder.h"
#include "Scopes/IPromptContextScope.h"

/**
 * Manages the context of the prompt from the focused part of the editor, and shows the items of a context in the editor.
 * The scopes are asked in the order they were registered: the first one whose scope has the focus gives the context,
 * and the first one that knows the kind of the items shows them.
 */
class FPromptScopes
{
public:
    using PromptContextItemKind = JetBrains::EditorPlugin::PromptContextItemKind;
    using PromptContextItem = JetBrains::EditorPlugin::PromptContextItem;

    /** @return a collector with the scopes of all supported scopes. */
    static FPromptScopes CreateDefault();

    /** Adds a scope after the ones already registered: the earlier scope wins when both scopes have the focus. */
    void RegisterScope(TUniquePtr<IPromptContextScope> Scope);

    /** Call on the game thread. @return the context of the focused scope, empty if no scope has the focus. */
    FPromptContextBuilder Capture() const;

    /** Call on the game thread. Shows the items in the editor: the items of each kind go to the scope of that kind. */
    void Navigate(PromptContextItemKind Kind, const TArray<rd::Wrapper<PromptContextItem>>& Items) const;

private:
    /** In the order of precedence. */
    TArray<TUniquePtr<IPromptContextScope>> Scopes;
};
