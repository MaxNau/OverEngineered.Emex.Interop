using System.IO.Compression;
using System.Xml.Linq;

namespace OverEngineered.Emex.Interop.Integration.Tests;

public sealed class NuGetPackageConsumerTests
{
    [Test]
    public async Task PackedNuGetPackageHasExpectedVersionAndContents()
    {
        string repositoryRoot = FindRepositoryRoot();
        string expectedVersion = File.ReadAllText(Path.Combine(repositoryRoot, "VERSION")).Trim();
        string packedConsumerRoot = Path.Combine(
            repositoryRoot,
            "artifacts",
            "managed",
            "OverEngineered.Emex.Interop.Integration.Tests",
            "package-consumer");
        string packageDirectory = Path.Combine(packedConsumerRoot, "feed");
        string packagePath = Path.Combine(packageDirectory, $"OverEngineered.Emex.Interop.{expectedVersion}.nupkg");

        await Assert.That(File.Exists(packagePath)).IsTrue();

        using ZipArchive package = ZipFile.OpenRead(packagePath);
        string[] contents = [.. package.Entries.Select(entry => entry.FullName)];
        await Assert.That(contents.Contains("OverEngineered.Emex.Interop.nuspec")).IsTrue();
        await Assert.That(contents.Contains("lib/net10.0/OverEngineered.Emex.Interop.dll")).IsTrue();
        await Assert.That(contents.Contains("README.md")).IsTrue();
        await Assert.That(contents.Contains("emex_logo.png")).IsTrue();
        await Assert.That(contents.Contains("assets/logo/emex_logo.svg")).IsTrue();

        ZipArchiveEntry nuspec = package.GetEntry("OverEngineered.Emex.Interop.nuspec")
            ?? throw new InvalidDataException("The NuGet package does not contain its nuspec file.");
        using Stream nuspecStream = nuspec.Open();
        XDocument nuspecDocument = XDocument.Load(nuspecStream);
        XElement metadata = nuspecDocument.Descendants().First(element => element.Name.LocalName == "metadata");
        string actualVersion = metadata.Elements().First(element => element.Name.LocalName == "version").Value;
        await Assert.That(actualVersion).IsEqualTo(expectedVersion);
    }

    private static string FindRepositoryRoot()
    {
        for (DirectoryInfo? directory = new(AppContext.BaseDirectory);
            directory is not null;
            directory = directory.Parent)
        {
            if (File.Exists(Path.Combine(directory.FullName, "VERSION")) &&
                File.Exists(Path.Combine(directory.FullName, "src", "managed", "OverEngineered.Emex.Interop", "OverEngineered.Emex.Interop.csproj")))
            {
                return directory.FullName;
            }
        }

        throw new DirectoryNotFoundException("Could not locate the repository root from the test output directory.");
    }
}
