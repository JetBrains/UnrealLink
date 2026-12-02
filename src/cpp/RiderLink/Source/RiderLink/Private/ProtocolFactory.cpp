#include "ProtocolFactory.h"

#include "scheduler/base/IScheduler.h"
#include "wire/SocketWire.h"

#include "Runtime/Launch/Resources/Version.h"

#if ENGINE_MAJOR_VERSION >= 5
#include "HAL/PlatformFileManager.h"
#else
#include "HAL/PlatformFilemanager.h"
#endif
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"

#if PLATFORM_WINDOWS
// ReSharper disable once CppUnusedIncludeDirective
#include "Windows/AllowWindowsPlatformTypes.h"

#if ENGINE_MAJOR_VERSION <5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION < 4)
#include "Windows/PreWindowsApi.h"
#endif

#include "Windows/WindowsPlatformMisc.h"

#if ENGINE_MAJOR_VERSION <5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION < 4)
#include "Windows/PostWindowsApi.h"
#endif

// ReSharper disable once CppUnusedIncludeDirective
#include "Windows/HideWindowsPlatformTypes.h"
#endif

#include "spdlog/sinks/daily_file_sink.h"

#include <stdexcept>

static FString GetLocalAppdataFolder()
{
    const FString EnvironmentVarName =
#if PLATFORM_WINDOWS
TEXT("LOCALAPPDATA");
#else
    TEXT("HOME");
#endif
#if ENGINE_MAJOR_VERSION == 4 && ENGINE_MINOR_VERSION <= 20
    TCHAR CAppDataLocalPath[4096];
    FPlatformMisc::GetEnvironmentVariable(*EnvironmentVarName, CAppDataLocalPath, ARRAY_COUNT(CAppDataLocalPath));
    return CAppDataLocalPath;
#else
    return FPlatformMisc::GetEnvironmentVariable(*EnvironmentVarName);
#endif
}

static FString GetMiscFilesFolder()
{    
    FString FAppDataLocalPath = GetLocalAppdataFolder();
    FPaths::NormalizeFilename(FAppDataLocalPath);
    return FPaths::Combine(*FAppDataLocalPath,
#if PLATFORM_WINDOWS
        TEXT("Jetbrains"), TEXT("Rider"), TEXT("Unreal")
#elif PLATFORM_MAC
        TEXT("Library"), TEXT("Logs"), TEXT("Unreal Engine")
#else
        TEXT(".config"), TEXT("unrealEngine")
#endif
    );
}

static FString GetPathToPortsFolder()
{
    const FString MiscFilesFolder = GetMiscFilesFolder();
    return FPaths::Combine(*MiscFilesFolder, TEXT("Ports"));
}

static FString GetProjectPathHash(const FString& ProjectPath)
{
    FString Normalized = FPaths::ConvertRelativePathToFull(ProjectPath);
    FPaths::NormalizeFilename(Normalized);
#if PLATFORM_WINDOWS
    Normalized.ToLowerInline();
#endif
    const FTCHARToUTF8 Utf8(*Normalized);
    return FMD5::HashBytes(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
}

static FString GetLogFile(const FString& ProjectName, const FString& ProjectPath)
{
    const FString MiscFilesFolder = GetMiscFilesFolder();
    const FString ProjectPathHash = GetProjectPathHash(ProjectPath);
    return FPaths::Combine(*MiscFilesFolder, TEXT("Logs"), ProjectName + TEXT("-") + ProjectPathHash + TEXT(".uproject"));
}

static FString GetPortFileName(const FString& ProjectName, const FString& ProjectPath)
{
    const FString ProjectPathHash = GetProjectPathHash(ProjectPath);
    return ProjectName + TEXT("-") + ProjectPathHash + TEXT(".uproject");
}

// Only deletes the file if it still points to our port
static void DeletePortFileIfOwned(const FString& PortFileFullPath, const FString& ExpectedContent)
{
    FString CurrentContent;
    if (FFileHelper::LoadFileToString(CurrentContent, *PortFileFullPath) && CurrentContent == ExpectedContent)
    {
        IFileManager::Get().Delete(*PortFileFullPath, false, false, true);
    }
}

ProtocolFactory::ProtocolFactory(const FString& ProjectName, const FString& ProjectPath):
    ProjectName(ProjectName), ProjectPath(ProjectPath)
{
    InitRdLogging();
}

void ProtocolFactory::InitRdLogging()
{
    spdlog::set_level(spdlog::level::err);
#if defined(ENABLE_LOG_FILE) && ENABLE_LOG_FILE == 1
    const FString LogFile = GetLogFile(ProjectName, ProjectPath);
    const FString Msg = TEXT("[RiderLink] Path to log file: ") + LogFile;
    auto FileLogger = std::make_shared<spdlog::sinks::daily_file_sink_mt>(*LogFile, 23, 59);
    FileLogger->set_level(spdlog::level::trace);
    spdlog::apply_all([FileLogger](std::shared_ptr<spdlog::logger> Logger)
    {
        Logger->sinks().push_back(FileLogger);
    });
#endif
}

std::shared_ptr<rd::SocketWire::Server> ProtocolFactory::CreateWire(rd::IScheduler* Scheduler, rd::Lifetime SocketLifetime)
{
    return std::make_shared<rd::SocketWire::Server>(SocketLifetime, Scheduler, 0,
                                                         TCHAR_TO_UTF8(*FString::Printf(TEXT("UnrealEditorServer-%s"),
                                                             *ProjectName)));
}


TUniquePtr<rd::Protocol> ProtocolFactory::CreateProtocol(rd::IScheduler* Scheduler, rd::Lifetime SocketLifetime, std::shared_ptr<rd::SocketWire::Server> wire)
{
    auto protocol = MakeUnique<rd::Protocol>(rd::Identities::SERVER, Scheduler, wire, SocketLifetime);

    auto& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
    const FString PortFullDirectoryPath = GetPathToPortsFolder();
    if (!SocketLifetime->is_terminated() && PlatformFile.CreateDirectoryTree(*PortFullDirectoryPath) && !IsRunningCommandlet())
    {
        const FString ProjectFileName = GetPortFileName(ProjectName, ProjectPath);
        const FString TmpPortFile = TEXT("~") + ProjectFileName;
        const FString TmpPortFileFullPath = FPaths::Combine(*PortFullDirectoryPath, *TmpPortFile);
        const FString PortFileContent = ProjectPath + TEXT("\n") + FString::FromInt(wire->port);
        FFileHelper::SaveStringToFile(PortFileContent, *TmpPortFileFullPath);
        const FString PortFileFullPath = FPaths::Combine(*PortFullDirectoryPath, *ProjectFileName);
        if (IFileManager::Get().Move(*PortFileFullPath, *TmpPortFileFullPath, true, true))
        {
            // The port file lives exactly as long as the socket it advertises.
            try
            {
                SocketLifetime->add_action([PortFileFullPath, PortFileContent]
                {
                    DeletePortFileIfOwned(PortFileFullPath, PortFileContent);
                });
            }
            catch (const std::invalid_argument&)
            {
                DeletePortFileIfOwned(PortFileFullPath, PortFileContent);
            }
        }
    }
    return protocol;
}
