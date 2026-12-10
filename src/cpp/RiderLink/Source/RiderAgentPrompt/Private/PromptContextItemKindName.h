#pragma once

#include "CoreMinimal.h"
#include "UE4Library/PromptContextItemKind.Pregenerated.h"

/** Name of the kind for logs. */
inline FString GetPromptContextItemKindName(JetBrains::EditorPlugin::PromptContextItemKind Kind)
{
    using JetBrains::EditorPlugin::PromptContextItemKind;
    switch (Kind)
    {
    case PromptContextItemKind::Actor: return TEXT("Actor");
    case PromptContextItemKind::Asset: return TEXT("Asset");
    case PromptContextItemKind::Class: return TEXT("Class");
    case PromptContextItemKind::Component: return TEXT("Component");
    case PromptContextItemKind::ContentFolder: return TEXT("ContentFolder");
    case PromptContextItemKind::Level: return TEXT("Level");
    case PromptContextItemKind::SourceFolder: return TEXT("SourceFolder");
    default: return FString::FromInt(static_cast<int32>(Kind));
    }
}
