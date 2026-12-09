using JetBrains.Application.BuildScript.Compile;
using JetBrains.Application.BuildScript.Solution;
using JetBrains.Build;
using JetBrains.Rider.Backend.BuildScript;
using JetBrains.Util;

namespace RiderPlugin.UnrealLink.BuildScript
{
  /// <summary>
  ///   Defines a bundled plugin which drives adding the referenced packages as a plugin for Rider.
  /// </summary>
  public class UnrealLinkInRiderProduct
  {
    public static readonly SubplatformName ThisSubplatformName = new((RelativePath)"Plugins" / "UnrealLink" / "src" / "dotnet");

    public static readonly RelativePath PluginFolder = RiderLocations.PluginsFolder / "UnrealLink";

    public const string ProductTechnicalName = "UnrealLink";

    public const string PluginId = "unreal-link";

    [BuildStep]
    public static SubplatformComponentForPackagingFast[] ProductMetaDependency(AllAssembliesOnSources allassSrc) =>
      RiderProductComponents.CreateIfOnSources(allassSrc, ThisSubplatformName);

    public class EditorPlugin
    {
      public static readonly SubplatformName EditorSubplatformName = new((RelativePath)"Plugins" / "UnrealLink" / "src" / "cpp");

      public static readonly RelativePath EditorFolder = PluginFolder / "EditorPlugin";

      public const string ProductTechnicalName = "UnrealLink.EditorPlugin";

      [BuildStep]
      public static SubplatformComponentForPackagingFast[] ProductMetaDependency(AllAssembliesOnSources allassSrc) =>
        RiderProductComponents.CreateIfOnSources(allassSrc, EditorSubplatformName);
    }
  }
}