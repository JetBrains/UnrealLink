#pragma once

#include "CoreMinimal.h"

/**
 * A part of the editor that can give context to the prompt.
 * Every scope has its own IPromptContextProvider. Add a value here when you add a provider.
 */
enum class EPromptContextScope : uint8
{
    LevelEditor,
    ContentBrowser,
};

inline const TCHAR* LexToString(const EPromptContextScope Scope)
{
    switch (Scope)
    {
    case EPromptContextScope::LevelEditor:     return TEXT("LevelEditor");
    case EPromptContextScope::ContentBrowser:  return TEXT("ContentBrowser");
    }
    return TEXT("Unknown");
}
