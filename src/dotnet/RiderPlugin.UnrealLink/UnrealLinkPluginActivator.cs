using JetBrains.Application.BuildScript.Application.Zones;
using JetBrains.Application.Environment;
using JetBrains.Rider.Backend.Env;
using RiderPlugin.UnrealLink.BuildScript;

// The namespace is outside RiderPlugin.UnrealLink: a zone definition must not get the requirements of a namespace ZoneMarker
// ReSharper disable once CheckNamespace
namespace RiderPlugin.UnrealLinkActivator
{
    [ZoneDefinition]
    public interface IUnrealLinkPluginZone : IZone
    {
    }

    [ZoneActivator]
    [ZoneMarker(typeof(IRiderBackendFeatureEnvironmentZone))]
    public class UnrealLinkPluginActivator(RiderPluginManager riderPluginManager)
        : RiderPluginZoneActivator(riderPluginManager, UnrealLinkInRiderProduct.PluginId),
            IActivateDynamic<IUnrealLinkPluginZone>;
}
