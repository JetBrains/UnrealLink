using JetBrains.Application.BuildScript.Application.Zones;
using JetBrains.ReSharper.Feature.Services.Daemon;
using JetBrains.ReSharper.Psi;
using JetBrains.Rider.Backend.Env;
using JetBrains.Rider.Backend.Product;
using RiderPlugin.UnrealLinkActivator;

namespace RiderPlugin.UnrealLink
{
    [ZoneMarker]
    public class ZoneMarker :
        IRequire<ILanguageCppZone>,
        IRequire<IUnrealEngineZone>,
        IRequire<DaemonZone>,
        IRequire<IRiderFeatureZone>,
        IRequire<IRiderProductEnvironmentZone>,
        IRequire<IUnrealLinkPluginZone>
    {
    }
}