#pragma once

#include "IPromptContextProvider.h"

/** What FLevelEditorContextProvider found in the focus. */
struct FLevelEditorMatch
{
};

/** Gives the context from the level editor when the focus is in its viewports, scene outliners or Details tabs. */
class FLevelEditorContextProvider final : public TPromptContextProvider<FLevelEditorMatch>
{
public:
    virtual FString GetDebugName() const override { return TEXT("LevelEditor"); }
protected:
    virtual TOptional<FLevelEditorMatch> MatchFocus(const FPromptFocusContext& Focus) const override;
    virtual void Collect(const FLevelEditorMatch& Match, FPromptContextBuilder& Context) const override;
};
