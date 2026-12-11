#include "AssetLookup.h"

#if ENGINE_MAJOR_VERSION < 5
#include "AssetRegistryModule.h"
#include "IAssetRegistry.h"
#else
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#endif
#include "Modules/ModuleManager.h"
#include "Runtime/Launch/Resources/Version.h"

#define RIDER_UE_5_1_OR_LATER (ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 1))

FAssetData AssetLookup::FindAsset(const FString& Path)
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

#undef RIDER_UE_5_1_OR_LATER
