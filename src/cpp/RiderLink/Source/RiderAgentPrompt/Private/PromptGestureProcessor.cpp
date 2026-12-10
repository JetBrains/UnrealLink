#include "PromptGestureProcessor.hpp"

#include "RiderAgentPrompt.h"
#include "RiderLogMacros.h"
#include "IRiderLink.hpp"
#include "RdEditorModel/RdEditorModel.Pregenerated.h"
#include "UE4Library/PromptContext.Pregenerated.h"

#include "Framework/Application/SlateApplication.h"
#include "Framework/Notifications/NotificationManager.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/SViewport.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

#define LOCTEXT_NAMESPACE "RiderPromptGesture"

namespace
{
    /** The maximum time from the first Ctrl press to the second one. */
    constexpr double DoubleCtrlMaxSeconds = 0.5;

    bool IsBareCtrlPress(const FKeyEvent& KeyEvent)
    {
        const FKey Key = KeyEvent.GetKey();
        return (Key == EKeys::LeftControl || Key == EKeys::RightControl)
            && !KeyEvent.IsShiftDown()
            && !KeyEvent.IsAltDown()
            && !KeyEvent.IsCommandDown();
    }

    bool IsGameViewportFocused(const FSlateApplication& SlateApp)
    {
        const TSharedPtr<SViewport> GameViewport = SlateApp.GetGameViewport();
        return GameViewport.IsValid() && GameViewport->HasAnyUserFocusOrFocusedDescendants();
    }

    void ShowNotConnectedNotification()
    {
#if ENGINE_MAJOR_VERSION >= 5
        FNotificationInfo Info(LOCTEXT("NotConnectedText", "The project is not open in Rider"));
        Info.SubText = LOCTEXT("NotConnectedSubText", "Open the project in Rider to use Ctrl+Ctrl for Air prompt overlay.");
#else
        FNotificationInfo Info(LOCTEXT("NotConnectedText", "The project is not open in Rider\nOpen the project in Rider to use Ctrl+Ctrl for Air prompt overlay."));
#endif
        Info.bFireAndForget = true;
        Info.ExpireDuration = 4.0f;
        Info.bUseThrobber = false;
        FSlateNotificationManager::Get().AddNotification(Info);
    }

    /** Call on the game thread. */
    void RequestPrompt(FPromptContextBuilder ContextBuilder)
    {
        check(IsInGameThread());
        RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "Ctrl+Ctrl: requesting the prompt overlay with %d context items", ContextBuilder.NumItems());
        JetBrains::EditorPlugin::PromptContext Context =
            MoveTemp(ContextBuilder).Build(JetBrains::EditorPlugin::PromptRequestKind::Overlay);
        const bool bQueued = IRiderLinkModule::Get().TryQueueModelAction([Context = MoveTemp(Context)](JetBrains::EditorPlugin::RdEditorModel const& Model)
        {
#if PLATFORM_WINDOWS
            rd::IProperty<int64_t> const& RiderProcessId = Model.get_riderProcessId();
            if (RiderProcessId.has_value())
            {
                // The editor holds the foreground after the key press. Rider must get it to focus the prompt.
                ::AllowSetForegroundWindow(static_cast<DWORD>(RiderProcessId.get()));
            }
            else
            {
                RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose,
                    "Rider process id is not received yet, skipping foreground window permission");
                return;
            }
#endif
            Model.get_requestPrompt().fire(Context);
        });

        if (!bQueued)
        {
            RIDERLINK_LOG(FLogRiderAgentPromptModule, Verbose, "Ctrl+Ctrl: Rider is not connected, showing a notification");
            ShowNotConnectedNotification();
        }
    }
}

TSharedPtr<FPromptGestureProcessor> FPromptGestureProcessor::Register(TSharedRef<const FPromptScopes> ContextCollector)
{
    if (!FSlateApplication::IsInitialized())
    {
        RIDERLINK_LOG(FLogRiderAgentPromptModule, Warning, "Slate is not initialized. The Ctrl+Ctrl prompt gesture is not available.");
        return nullptr;
    }
    TSharedPtr<FPromptGestureProcessor> Processor = MakeShared<FPromptGestureProcessor>(MoveTemp(ContextCollector));
    FSlateApplication::Get().RegisterInputPreProcessor(Processor);
    return Processor;
}

void FPromptGestureProcessor::Unregister(TSharedPtr<FPromptGestureProcessor>& Processor)
{
    if (Processor.IsValid() && FSlateApplication::IsInitialized())
    {
        FSlateApplication::Get().UnregisterInputPreProcessor(Processor);
    }
    Processor.Reset();
}

bool FPromptGestureProcessor::HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.IsRepeat())
    {
        return false;
    }

    if (!IsBareCtrlPress(InKeyEvent) || IsGameViewportFocused(SlateApp))
    {
        LastCtrlTapTime = 0.0;
        return false;
    }

    const double Now = FPlatformTime::Seconds();
    if (Now - LastCtrlTapTime <= DoubleCtrlMaxSeconds)
    {
        LastCtrlTapTime = 0.0;
        // Take the context now: the focus is still where the user pressed Ctrl+Ctrl.
        RequestPrompt(ContextCollector->Capture());
    }
    else
    {
        LastCtrlTapTime = Now;
    }
    return false;
}

bool FPromptGestureProcessor::HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent&)
{
    LastCtrlTapTime = 0.0;
    return false;
}

bool FPromptGestureProcessor::HandleMouseWheelOrGestureEvent(FSlateApplication&, const FPointerEvent&, const FPointerEvent*)
{
    LastCtrlTapTime = 0.0;
    return false;
}

#undef LOCTEXT_NAMESPACE
