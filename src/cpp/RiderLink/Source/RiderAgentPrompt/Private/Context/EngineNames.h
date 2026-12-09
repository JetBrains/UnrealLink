#pragma once

#include "Runtime/Launch/Resources/Version.h"
#include "UObject/NameTypes.h"

/** LevelEditorTabIds (LevelEditor.h) is exported since UE 5.2. */
#define RIDER_LEVEL_EDITOR_TAB_IDS_EXPORTED (ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 2))

/**
 * The names of engine modules the prompt context relies on.
 * Most of them mirror private engine classes, so the compiler does not check them.
 * Check them against the engine sources (see the comments) after an engine upgrade.
 */
namespace EngineNames
{
    // Modules

    /** The module of FLevelEditorModule. */
    const FName LevelEditorModule = TEXT("LevelEditor");
    /** The module of FContentBrowserModule. */
    const FName ContentBrowserModule = TEXT("ContentBrowser");
    /** The module of FPropertyEditorModule. */
    const FName PropertyEditorModule = TEXT("PropertyEditor");

#if !RIDER_LEVEL_EDITOR_TAB_IDS_EXPORTED
    // Tabs

    /** Mirror LevelEditorTabIds::LevelEditorSelectionDetails..4 in LevelEditor.cpp. */
    const FName LevelEditorSelectionDetails[] = {
        TEXT("LevelEditorSelectionDetails"),
        TEXT("LevelEditorSelectionDetails2"),
        TEXT("LevelEditorSelectionDetails3"),
        TEXT("LevelEditorSelectionDetails4"),
    };
#endif
}
