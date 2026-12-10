#include "ContentBrowserContextScope.h"

#include "PromptContextBuilder.h"
#include "PromptContextItemKindName.h"

#if ENGINE_MAJOR_VERSION < 5
#include "AssetData.h"
#include "AssetRegistryModule.h"
#else
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#endif
#include "Modules/ModuleManager.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Runtime/Launch/Resources/Version.h"
#include "SourceCodeNavigation.h"
#include "UObject/Class.h"

#include "ContentBrowserDataSubsystem.h"
#include "ContentBrowserModule.h"
#include "EngineNames.h"
#include "IContentBrowserSingleton.h"
#include "ContentBrowserItem.h"
#include "IContentBrowserDataModule.h"
#include "ContentBrowserTracker.h"
#include "PromptFocusContext.h"
#include "RiderAgentPrompt.h"
#include "RiderLogMacros.h"
#include "Widgets/SWidget.h"

#define RIDER_UE_5_1_OR_LATER (ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 1))

namespace
{
    using JetBrains::EditorPlugin::PromptContextAttribute;
    using JetBrains::EditorPlugin::PromptContextItem;
    using JetBrains::EditorPlugin::PromptContextItemKind;

    /** The prompt gets at most this many selected entries of all kinds together, so that a big selection does not flood it. */
    constexpr int32 MaxSelectedEntries = 20;

    namespace ContentBrowserAttributeNames
    {
        /** The short name of the class of an asset, for example Blueprint or StaticMesh. */
        const TCHAR* const ClassName = TEXT("className");
        const TCHAR* const SourcePath = TEXT("sourcePath");
    }

    using FAttributes = TArray<rd::Wrapper<PromptContextAttribute>>;

    void AddAttribute(FAttributes& Attributes, const TCHAR* Name, const FString& Value)
    {
        if (!Value.IsEmpty())
        {
            Attributes.Add(PromptContextAttribute(Name, Value));
        }
    }

    FString GetObjectPath(const FAssetData& Asset)
    {
#if RIDER_UE_5_1_OR_LATER
        return Asset.GetObjectPathString();
#else
        return Asset.ObjectPath.ToString();
#endif
    }

    FString GetClassName(const FAssetData& Asset)
    {
#if RIDER_UE_5_1_OR_LATER
        return Asset.AssetClassPath.GetAssetName().ToString();
#else
        return Asset.AssetClass.ToString();
#endif
    }

    /**
     * The content browser gives a C++ class as an asset of the class Class. @return the C++ class, or null for a real asset.
     * UNRELIABLE (minor): this representation comes from the class data source of the content browser and is not documented.
     * If it changes, a C++ class is given as an asset of its class name: less exact, but not wrong. No strings are compared.
     */
    const UClass* AsNativeClass(const FAssetData& Asset)
    {
#if RIDER_UE_5_1_OR_LATER
        const bool bIsClass = Asset.AssetClassPath == UClass::StaticClass()->GetClassPathName();
#else
        const bool bIsClass = Asset.AssetClass == NAME_Class;
#endif
        // A native class is always loaded, so this loads nothing.
        return bIsClass ? Cast<UClass>(Asset.FastGetAsset(false)) : nullptr;
    }

    /** The path of a class is its header file, so Rider can show it as a file. A class without a known header has no path. */
    rd::Wrapper<PromptContextItem> MakeClassItem(const UClass& Class)
    {
        FString HeaderPath;
        const bool bHasHeader = FSourceCodeNavigation::FindClassHeaderPath(&Class, HeaderPath);
        FAttributes Attributes;
        FString SourcePath;
        if (FSourceCodeNavigation::FindClassSourcePath(&Class, SourcePath))
        {
            AddAttribute(Attributes, ContentBrowserAttributeNames::SourcePath, FPaths::ConvertRelativePathToFull(SourcePath));
        }
        return rd::wrapper::make_wrapper<PromptContextItem>(
            PromptContextItemKind::Class,
            Class.GetName(),
            bHasHeader ? rd::optional<FString>(FPaths::ConvertRelativePathToFull(HeaderPath)) : rd::optional<FString>(),
            MoveTemp(Attributes));
    }

    rd::Wrapper<PromptContextItem> MakeAssetItem(const FAssetData& Asset)
    {
        FAttributes Attributes;
        AddAttribute(Attributes, ContentBrowserAttributeNames::ClassName, GetClassName(Asset));
        return PromptContextItem(
            PromptContextItemKind::Asset,
            Asset.AssetName.ToString(),
            rd::optional<FString>(GetObjectPath(Asset)),
            MoveTemp(Attributes));
    }

    /**
     * Converts a folder path of the content browser to its content path, for example /All/Game/Maps to /Game/Maps.
     * @return false for a folder that holds no content: /All, the C++ class folders and other virtual folders.
     */
    bool TryGetContentFolderPath(const FString& BrowserPath, FString& OutPath)
    {
#if ENGINE_MAJOR_VERSION >= 5
        // UE5 gives the virtual paths of the folders.
        const UContentBrowserDataSubsystem* Data = IContentBrowserDataModule::Get().GetSubsystem();
        if (!Data || Data->TryConvertVirtualPath(BrowserPath, OutPath) != EContentBrowserPathType::Internal)
        {
            return false;
        }
#else
        OutPath = BrowserPath;
#endif
        // A content root is registered with a trailing slash, for example /Game/, so /Game matches only with it.
        return FPackageName::IsValidPath(OutPath + TEXT("/"));
    }

    /**
     * Converts a folder path of the content browser to the absolute path of its folder on disk,
     * for example /All/C++ Classes/MyGame/Public to C:/Projects/MyGame/Source/MyGame/Public.
     * @return false for a folder that has no existing folder on disk, for example the C++ Classes root.
     */
    bool TryGetSourceFolderPath(const FString& BrowserPath, FString& OutPath)
    {
        const UContentBrowserDataSubsystem* Data = IContentBrowserDataModule::Get().GetSubsystem();
        if (!Data)
        {
            return false;
        }

        const FContentBrowserItem Item = Data->GetItemAtPath(FName(*BrowserPath), EContentBrowserItemTypeFilter::IncludeFolders);
        FString DiskPath;
        if (!Item.IsValid() || !Item.GetItemPhysicalPath(DiskPath) || !FPaths::DirectoryExists(DiskPath))
        {
            return false;
        }

        OutPath = FPaths::ConvertRelativePathToFull(DiskPath);
        return true;
    }

    rd::Wrapper<PromptContextItem> MakeFolderItem(const PromptContextItemKind Kind, const FString& Path)
    {
        return PromptContextItem(Kind, FPaths::GetPathLeaf(Path), rd::optional<FString>(Path), FAttributes());
    }

    /** Adds the selected entries up to MaxSelectedEntries of all kinds together, and counts the rest of each kind as omitted. */
    class FSelectedEntries
    {
    public:
        explicit FSelectedEntries(FPromptContextBuilder& InContext) : Context(InContext) {}

        void AddFolders(const TArray<FString>& BrowserPaths)
        {
            for (const FString& BrowserPath : BrowserPaths)
            {
                FString Path;
                if (TryGetContentFolderPath(BrowserPath, Path))
                {
                    Add(PromptContextItemKind::ContentFolder, [&Path] { return MakeFolderItem(PromptContextItemKind::ContentFolder, Path); });
                }
                else if (TryGetSourceFolderPath(BrowserPath, Path))
                {
                    Add(PromptContextItemKind::SourceFolder, [&Path] { return MakeFolderItem(PromptContextItemKind::SourceFolder, Path); });
                }
            }
        }

        void AddAssets(const TArray<FAssetData>& Assets)
        {
            for (const FAssetData& Asset : Assets)
            {
                if (const UClass* Class = AsNativeClass(Asset))
                {
                    Add(PromptContextItemKind::Class, [Class] { return MakeClassItem(*Class); });
                }
                else
                {
                    Add(PromptContextItemKind::Asset, [&Asset] { return MakeAssetItem(Asset); });
                }
            }
        }

    private:
        /** MakeItem is called only for an entry that goes into the prompt. */
        template <typename FMakeItem>
        void Add(const PromptContextItemKind Kind, FMakeItem MakeItem)
        {
            if (Added < MaxSelectedEntries)
            {
                Context.AddItem(MakeItem());
                ++Added;
            }
            else
            {
                Context.AddOmitted(Kind, 1);
            }
        }

        FPromptContextBuilder& Context;
        int32 Added = 0;
    };

    FAssetData FindAsset(const FString& Path)
    {
        const IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
        if (Path.Contains(TEXT(".")))
        {
#if RIDER_UE_5_1_OR_LATER
            return Registry.GetAssetByObjectPath(FSoftObjectPath(Path));
#else
            return Registry.GetAssetByObjectPath(FName(*Path));
#endif
        }

        TArray<FAssetData> Assets;
        Registry.GetAssetsByPackageName(FName(*Path), Assets);
        for (const FAssetData& Asset : Assets)
        {
            if (Asset.IsUAsset())
                return Asset;
        }
        return FAssetData();
    }
}

bool FContentBrowserContextScope::TryNavigate(PromptContextItemKind Kind, const TArray<rd::Wrapper<PromptContextItem>>& Items) const
{
    if (Kind != PromptContextItemKind::ContentFolder && Kind != PromptContextItemKind::Asset)
        return false;

    TArray<FString> Paths;
    for (const rd::Wrapper<PromptContextItem>& Item : Items)
    {
        if (Item->get_kind() != Kind)
        {
            RIDERLINK_LOG(FLogRiderAgentPromptModule, Warning, "Expected kind %ls, got item of kind %ls",
                *GetPromptContextItemKindName(Kind), *GetPromptContextItemKindName(Item->get_kind()));
            continue;
        }
        const rd::optional<FString>& Path = Item->get_path();
        if (Path.has_value() && !Path->IsEmpty())
        {
            Paths.Add(*Path);
        }
    }
    if (Paths.Num() == 0)
        return false;

    IContentBrowserSingleton& ContentBrowser =
        FModuleManager::LoadModuleChecked<FContentBrowserModule>(EngineNames::ContentBrowserModule).Get();

    if (Kind == PromptContextItemKind::ContentFolder)
    {
        ContentBrowser.SyncBrowserToFolders(Paths);
        return true;
    }

    TArray<FAssetData> Assets;
    for (const FString& Path : Paths)
    {
        const FAssetData Asset = FindAsset(Path);
        if (Asset.IsValid())
        {
            Assets.Add(Asset);
        }
    }
    if (Assets.Num() == 0)
    {
        return false;
    }
    ContentBrowser.SyncBrowserToAssets(Assets);
    return true;
}

TOptional<FTrackedContentBrowserSelection> FContentBrowserContextScope::MatchFocus(const FPromptFocusContext& Focus) const
{
    FTrackedContentBrowserSelection Selection;
    for (TSharedPtr<SWidget> Widget = Focus.FocusedWidget; Widget.IsValid(); Widget = Widget->GetParentWidget())
    {
        if (FContentBrowserTracker::FindBrowser(*Widget, Selection))
        {
            return Selection;
        }
    }
    return {};
}

void FContentBrowserContextScope::Collect(const FTrackedContentBrowserSelection& Selection, FPromptContextBuilder& Context) const
{
    TArray<FAssetData> Assets;
    TArray<FString> Folders;
    if (!Selection.Read(Assets, Folders))
    {
        return;
    }

    FSelectedEntries Entries(Context);
    Entries.AddFolders(Folders);
    Entries.AddAssets(Assets);
}

#undef RIDER_UE_5_1_OR_LATER
