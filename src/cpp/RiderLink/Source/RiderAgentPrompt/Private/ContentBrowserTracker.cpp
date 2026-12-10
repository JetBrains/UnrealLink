#include "ContentBrowserTracker.h"

#include "ContentBrowserModule.h"
#include "EngineNames.h"
#include "Framework/Commands/UICommandList.h"
#include "Modules/ModuleManager.h"
#include "Widgets/SWidget.h"

bool FTrackedContentBrowserSelection::Read(TArray<FAssetData>& OutAssets, TArray<FString>& OutFolders) const
{
    // HACK: in UE 5.6+ SContentBrowser::OnLegacyContentSourceDisabled resets the command list before it
    // destroys the widgets GetSelectionState reads, so an expired list means calling GetSelection would crash.
    if (!Commands.IsValid())
    {
        return false;
    }
    return GetSelection.ExecuteIfBound(OutAssets, OutFolders);
}

FTrackedContentBrowserSelection::FTrackedContentBrowserSelection(TWeakPtr<FUICommandList> InCommands, FOnContentBrowserGetSelection InGetSelection)
    : Commands(MoveTemp(InCommands))
    , GetSelection(MoveTemp(InGetSelection))
{
}
TArray<FTrackedContentBrowserSelection> FContentBrowserTracker::ContentBrowserBindings;
FDelegateHandle FContentBrowserTracker::ExtenderHandle;

void FContentBrowserTracker::Register()
{
    FContentBrowserModule* Module = FModuleManager::LoadModulePtr<FContentBrowserModule>(EngineNames::ContentBrowserModule);
    if (!Module)
    {
        return;
    }
    TArray<FContentBrowserCommandExtender>& Extenders = Module->GetAllContentBrowserCommandExtenders();
    Extenders.Add(FContentBrowserCommandExtender::CreateStatic(&OnBindCommands));
    ExtenderHandle = Extenders.Last().GetHandle();
}

void FContentBrowserTracker::Unregister()
{
    ContentBrowserBindings.Empty();
    if (!ExtenderHandle.IsValid())
    {
        return;
    }
    if (FContentBrowserModule* Module = FModuleManager::GetModulePtr<FContentBrowserModule>(EngineNames::ContentBrowserModule))
    {
        Module->GetAllContentBrowserCommandExtenders().RemoveAll(
            [](const FContentBrowserCommandExtender& Extender) { return Extender.GetHandle() == ExtenderHandle; });
    }
    ExtenderHandle.Reset();
}

bool FContentBrowserTracker::FindBrowser(const SWidget& Widget, FTrackedContentBrowserSelection& OutSelection)
{
    // A browser can have several bindings in UE 5.6+, one for each time it showed Project. Only the newest one can be alive.
    // IsBoundToObject only compares the object, it does not call the getter, so it is safe on an expired binding.
    for (int32 Index = ContentBrowserBindings.Num() - 1; Index >= 0; --Index)
    {
        if (ContentBrowserBindings[Index].GetSelection.IsBoundToObject(&Widget))
        {
            OutSelection = ContentBrowserBindings[Index];
            return true;
        }
    }
    return false;
}

void FContentBrowserTracker::OnBindCommands(const TSharedRef<FUICommandList> CommandList, const FOnContentBrowserGetSelection GetSelection)
{
    // Keep the expired bindings of live browsers: the newest one of a browser that is not on Project still finds it.
    ContentBrowserBindings.RemoveAll([](const FTrackedContentBrowserSelection& Binding) { return !Binding.GetSelection.IsBound(); });
    ContentBrowserBindings.Add(FTrackedContentBrowserSelection(CommandList, GetSelection));
}
