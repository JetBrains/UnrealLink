#pragma once

#include "IPromptContextProvider.h"

class IDetailsView;

/** Where the level editor scope takes the selected objects from. */
enum class ELevelEditorSelectionSource : uint8
{
    /** The focus is in another part of the level editor. */
    None,
    /** A viewport or a scene outliner: the selection of the editor. */
    Editor,
    /** A details panel: the objects it shows. */
    DetailsView,
};

/** What FLevelEditorContextProvider found in the focus. */
struct FLevelEditorMatch
{
    ELevelEditorSelectionSource Source = ELevelEditorSelectionSource::None;

    /** The focused details view for Source == DetailsView. */
    TWeakPtr<IDetailsView> DetailsView;
};

/**
 * Gives the context from the level editor when the focus is anywhere in its tab.
 * Add selection only in the viewports, the scene outliners and the Details tabs.
 */
class FLevelEditorContextProvider final : public TPromptContextProvider<FLevelEditorMatch>
{
public:
    virtual FString GetDebugName() const override { return TEXT("LevelEditor"); }
protected:
    virtual TOptional<FLevelEditorMatch> MatchFocus(const FPromptFocusContext& Focus) const override;
    virtual void Collect(const FLevelEditorMatch& Match, FPromptContextBuilder& Context) const override;
};
