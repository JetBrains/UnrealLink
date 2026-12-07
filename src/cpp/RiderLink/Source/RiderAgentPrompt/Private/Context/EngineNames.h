#pragma once

#include "UObject/NameTypes.h"

/**
 * The names of engine modules and widget types the prompt context relies on.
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

    // Widget types

    /** Editor/ContentBrowser/Private/SContentBrowser.h */
    const FName ContentBrowserWidget = TEXT("SContentBrowser");
}
