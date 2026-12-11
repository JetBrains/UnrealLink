#pragma once

#include "CoreMinimal.h"
#include "Runtime/Launch/Resources/Version.h"

#if ENGINE_MAJOR_VERSION < 5
#include "AssetData.h"
#else
#include "AssetRegistry/AssetData.h"
#endif

namespace AssetLookup
{
    /**
     * Finds an asset by its object path or by its package name (/Game/Maps/Foo).
     * @return an invalid FAssetData if there is no such asset.
     */
    FAssetData FindAsset(const FString& Path);
};
