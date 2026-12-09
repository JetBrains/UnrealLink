using System;
using System.IO;
using ICSharpCode.SharpZipLib.Zip;
using JetBrains.Application;
using JetBrains.Application.Parts;
using JetBrains.Extension;
using JetBrains.Rider.Backend.Env;
using JetBrains.Util;
using RiderPlugin.UnrealLink.BuildScript;

namespace RiderPlugin.UnrealLink.PluginInstaller
{
    [ShellComponent(Instantiation.DemandAnyThreadSafe)]
    public class PluginPathsProvider
    {
        private readonly ILogger myLogger;

        private static readonly string EditorPluginFile = "RiderLink.zip";
        public readonly FileSystemPath PathToPackedPlugin;
        public readonly byte[] CurrentPluginChecksum;
        public static readonly byte[] NullChecksum = { 0 };

        public PluginPathsProvider(RiderPluginManager riderPluginManager, ILogger logger)
        {
            myLogger = logger;
            var editorPluginDirectory = riderPluginManager.GetDirectory(UnrealLinkInRiderProduct.PluginId, UnrealLinkInRiderProduct.EditorPlugin.EditorFolder.Name);
            PathToPackedPlugin = editorPluginDirectory / EditorPluginFile;
            CurrentPluginChecksum = GetCurrentPluginChecksum();
        }

        private byte[] GetCurrentPluginChecksum()
        {
          return PathToPackedPlugin.ReadStream(stream =>
          {
            using(var zip = new ZipFile(stream))
            {
              if(zip.GetEntry(UnrealPluginDetector.CHEKCSUM_ENTRY_PATH) is not { } zentry)
                return null;
              using(var streamEntry = zip.GetInputStream(zentry))
                return streamEntry.ReadAllBytes();
            }
          });
        }

        public byte[] GetPluginChecksum(VirtualFileSystemPath checksumPath)
        {
            if (!checksumPath.ExistsFile)
            {
                return NullChecksum;
            }
            try
            {
                return File.ReadAllBytes(checksumPath.FullPath);
            }
            catch (Exception exception)
            {
                myLogger.Error(exception, "[UnrealLink]: Couldn't read RiderLink plugin version");
                return null;
            }
        }
    }
}