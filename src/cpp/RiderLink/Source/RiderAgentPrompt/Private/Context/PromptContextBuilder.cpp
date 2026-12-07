#include "PromptContextBuilder.h"

JetBrains::EditorPlugin::PromptContext FPromptContextBuilder::Build(
    JetBrains::EditorPlugin::PromptRequestKind RequestKind) &&
{
    TArray<rd::Wrapper<JetBrains::EditorPlugin::PromptContextOmission>> Omissions;
    Omissions.Reserve(Omitted.Num());
    for (const TPair<PromptContextItemKind, int32>& Pair : Omitted)
    {
        Omissions.Add(JetBrains::EditorPlugin::PromptContextOmission(Pair.Key, Pair.Value));
    }
    Omitted.Reset();
    return JetBrains::EditorPlugin::PromptContext(RequestKind, MoveTemp(Items), MoveTemp(Omissions));
}
