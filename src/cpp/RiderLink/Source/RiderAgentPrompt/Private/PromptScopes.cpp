#include "PromptScopes.h"

#include "PromptContextItemKindName.h"
#include "PromptFocusContext.h"
#include "Scopes/ContentBrowserContextScope.h"
#include "Scopes/LevelEditorContextScope.h"
#include "RiderAgentPrompt.h"
#include "RiderLogMacros.h"

FPromptScopes FPromptScopes::CreateDefault()
{
    FPromptScopes Collector;
    // The order is the precedence. The first one matching the focus wins.
    Collector.RegisterScope(MakeUnique<FContentBrowserContextScope>());
    Collector.RegisterScope(MakeUnique<FLevelEditorContextScope>());
    return Collector;
}

void FPromptScopes::RegisterScope(TUniquePtr<IPromptContextScope> Scope)
{
    check(Scope.IsValid());
    Scopes.Add(MoveTemp(Scope));
}

FPromptContextBuilder FPromptScopes::Capture() const
{
    check(IsInGameThread());
    FPromptContextBuilder Context;
    const FPromptFocusContext Focus = FPromptFocusContext::Capture();
    if (Focus.FocusedWidget.IsValid())
    {
        for (const TUniquePtr<IPromptContextScope>& Scope : Scopes)
        {
            if (Scope->TryCollect(Focus, Context))
            {
                RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "Scope %ls collected %d context items",
                    *Scope->GetDebugName(), Context.NumItems());
                return Context;
            }
        }
    }
    RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "No known scope has the focus, the prompt gets no editor context");
    return Context;
}

void FPromptScopes::Navigate(PromptContextItemKind Kind, const TArray<rd::Wrapper<PromptContextItem>>& Items) const
{
    check(IsInGameThread());

    const TUniquePtr<IPromptContextScope>* Scope = Scopes.FindByPredicate(
        [&Kind, &Items](const TUniquePtr<IPromptContextScope>& Candidate) { return Candidate->TryNavigate(Kind, Items); });
    if (Scope)
    {
        RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "Scope %ls navigated to %d items of kind %ls",
            *(*Scope)->GetDebugName(), Items.Num(), *GetPromptContextItemKindName(Kind));
    }
    else
    {
        RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "No scope navigates to items of kind %ls",
            *GetPromptContextItemKindName(Kind));
    }
}
