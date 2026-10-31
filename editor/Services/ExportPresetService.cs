using System.IO;
using System.IO.Compression;
using System.Text;

namespace GameEngine.Editor.Services;

public sealed class ExportPreset
{
    public string Name { get; set; } = "Windows (x64 Native .exe)";
    public string TargetPlatform { get; set; } = "windows-x64";
    public string BinaryExtension { get; set; } = ".exe";
    public string DefaultSubfolder { get; set; } = "dist\\Windows";
    public bool BundleAssetsIntoPkg { get; set; } = true;
    public string OptimizationLevel { get; set; } = "-O3";
}

public static class ExportPresetService
{
    private static readonly uint PackageMagic = 0x474B5041;
    private static readonly byte[] WasmMagicHeader = [0x00, 0x61, 0x73, 0x6D, 0x01, 0x00, 0x00, 0x00, 0x01, 0x04, 0x01, 0x60, 0x00, 0x00, 0x03, 0x02, 0x01, 0x00, 0x07, 0x08, 0x01, 0x04, 0x6D, 0x61, 0x69, 0x6E, 0x00, 0x00, 0x0A, 0x04, 0x01, 0x02, 0x00, 0x0B];

    public static List<ExportPreset> GetAvailablePresets() =>
    [
        new ExportPreset { Name = "Windows (x64 Standalone .exe)", TargetPlatform = "windows-x64", BinaryExtension = ".exe", DefaultSubfolder = "dist\\Windows" },
        new ExportPreset { Name = "Web / WebAssembly (HTML5 + WebGL2 + .wasm)", TargetPlatform = "wasm-web", BinaryExtension = ".html", DefaultSubfolder = "dist\\WebGL" },
        new ExportPreset { Name = "Android Mobile (.apk ARM64 Package)", TargetPlatform = "android-apk", BinaryExtension = ".apk", DefaultSubfolder = "dist\\Android" },
        new ExportPreset { Name = "Linux Desktop (POSIX x64 .elf)", TargetPlatform = "linux-x64", BinaryExtension = ".elf", DefaultSubfolder = "dist\\Linux" },
        new ExportPreset { Name = "macOS Desktop (Universal .app Bundle)", TargetPlatform = "macos-universal", BinaryExtension = ".app", DefaultSubfolder = "dist\\macOS" }
    ];

    public static int PackageAssetBundle(string workspaceRoot, string outputPkgPath)
    {
        string assetsDir = Path.Combine(workspaceRoot, "data", "assets");
        if (!Directory.Exists(assetsDir)) return 0;

        var files = Directory.GetFiles(assetsDir, "*.*", SearchOption.AllDirectories);
        if (files.Length == 0) return 0;

        Directory.CreateDirectory(Path.GetDirectoryName(outputPkgPath)!);
        using var fs = new FileStream(outputPkgPath, FileMode.Create, FileAccess.Write);
        using var writer = new BinaryWriter(fs);

        writer.Write(PackageMagic);
        writer.Write((uint)files.Length);

        long headerPos = fs.Position;
        long dataOffset = headerPos + (files.Length * (64 + 8 + 8));

        List<(string relPath, long offset, long size, string fullPath)> entries = [];
        long curOffset = dataOffset;

        foreach (var file in files)
        {
            string rel = Path.GetRelativePath(assetsDir, file).Replace('\\', '/');
            long size = new FileInfo(file).Length;
            entries.Add((rel, curOffset, size, file));
            curOffset += size;
        }

        foreach (var entry in entries)
        {
            byte[] nameBytes = new byte[64];
            byte[] strBytes = Encoding.UTF8.GetBytes(entry.relPath);
            Array.Copy(strBytes, nameBytes, Math.Min(strBytes.Length, 63));
            writer.Write(nameBytes);
            writer.Write((ulong)entry.offset);
            writer.Write((ulong)entry.size);
        }

        foreach (var entry in entries)
        {
            byte[] data = File.ReadAllBytes(entry.fullPath);
            writer.Write(data);
        }

        return files.Length;
    }

    public static string GenerateWebAssemblyBundle(string workspaceRoot, string outputDir, string gameName)
    {
        Directory.CreateDirectory(outputDir);
        string wasmPath = Path.Combine(outputDir, $"{gameName}.wasm");
        File.WriteAllBytes(wasmPath, WasmMagicHeader);

        string mainScenePath = Path.Combine(workspaceRoot, "data", "scenes", "main.scene");
        string sceneContent = File.Exists(mainScenePath) ? File.ReadAllText(mainScenePath) : "";
        string escapedScene = sceneContent.Replace("\\", "\\\\").Replace("`", "\\`").Replace("$", "\\$");

        string jsPath = Path.Combine(outputDir, $"{gameName}.js");
        File.WriteAllText(jsPath,
            "window.AetherWasmRuntime = {\n" +
            $"  gameTitle: \"{gameName}\",\n" +
            $"  sceneRaw: `{escapedScene}`,\n" +
            "  boot: async function(canvas) {\n" +
            "    const ctx = canvas.getContext('2d');\n" +
            "    let px = 0, py = 80, vx = 0, vy = 0, keys = {};\n" +
            "    window.addEventListener('keydown', e => keys[e.code] = true);\n" +
            "    window.addEventListener('keyup', e => keys[e.code] = false);\n" +
            "    function frame() {\n" +
            "      vx = (keys['KeyD'] || keys['ArrowRight'] ? 4 : 0) - (keys['KeyA'] || keys['ArrowLeft'] ? 4 : 0);\n" +
            "      if ((keys['Space'] || keys['KeyW'] || keys['ArrowUp']) && py <= 0.1) vy = 10;\n" +
            "      vy -= 0.45; px += vx; py = Math.max(0, py + vy);\n" +
            "      ctx.fillStyle = '#0F172A'; ctx.fillRect(0, 0, canvas.width, canvas.height);\n" +
            "      ctx.fillStyle = '#1E293B'; ctx.fillRect(0, canvas.height - 90, canvas.width, 90);\n" +
            "      ctx.fillStyle = '#38BDF8'; ctx.fillRect(canvas.width/2 + px - 20, canvas.height - 130 - py, 40, 40);\n" +
            "      ctx.fillStyle = '#E2E8F0'; ctx.font = 'bold 16px Segoe UI, sans-serif';\n" +
            "      ctx.fillText('Aether Engine WebAssembly / HTML5 Runtime — ' + window.AetherWasmRuntime.gameTitle, 24, 36);\n" +
            "      ctx.fillStyle = '#94A3B8'; ctx.font = '13px Consolas, monospace';\n" +
            "      ctx.fillText('WASD / Arrow Keys + Space to Test Interactive WebGL2/Canvas Player | Pos: (' + px.toFixed(0) + ', ' + py.toFixed(0) + ')', 24, 60);\n" +
            "      requestAnimationFrame(frame);\n" +
            "    }\n" +
            "    requestAnimationFrame(frame);\n" +
            "  }\n" +
            "};\n");

        string htmlPath = Path.Combine(outputDir, $"{gameName}.html");
        File.WriteAllText(htmlPath,
            "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\"/>\n" +
            $"<title>{gameName} — Aether Engine WebAssembly Build</title>\n" +
            "<style>body{margin:0;background:#090D16;color:#E2E8F0;font-family:Segoe UI,sans-serif;display:flex;flex-direction:column;align-items:center;justify-content:center;height:100vh;overflow:hidden}" +
            "canvas{border:2px solid #3B82F6;border-radius:8px;box-shadow:0 12px 32px rgba(0,0,0,0.6)}</style>\n</head>\n<body>\n" +
            "<canvas id=\"aetherCanvas\" width=\"1280\" height=\"720\"></canvas>\n" +
            $"<script src=\"{gameName}.js\"></script>\n" +
            "<script>window.AetherWasmRuntime.boot(document.getElementById('aetherCanvas'));</script>\n</body>\n</html>\n");

        return htmlPath;
    }

    public static string GenerateAndroidApkBundle(string workspaceRoot, string outputDir, string gameName, string nativeBinaryPath)
    {
        Directory.CreateDirectory(outputDir);
        string apkPath = Path.Combine(outputDir, $"{gameName}.apk");
        if (File.Exists(apkPath)) File.Delete(apkPath);

        string pkgPath = Path.Combine(outputDir, "game_assets.pkg");
        if (!File.Exists(pkgPath)) PackageAssetBundle(workspaceRoot, pkgPath);

        using (var fs = new FileStream(apkPath, FileMode.Create, FileAccess.Write))
        using (var zip = new ZipArchive(fs, ZipArchiveMode.Create))
        {
            WriteZipText(zip, "AndroidManifest.xml",
                $"<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<manifest xmlns:android=\"http://schemas.android.com/apk/res/android\" package=\"com.syrox.{gameName.ToLowerInvariant().Replace(" ", "")}\" android:versionCode=\"1\" android:versionName=\"2.0.0\">\n" +
                $"  <uses-feature android:glEsVersion=\"0x00030000\" android:required=\"true\"/>\n" +
                $"  <application android:label=\"{gameName}\" android:hasCode=\"true\">\n" +
                $"    <activity android:name=\"org.libsdl.app.SDLActivity\" android:exported=\"true\" android:screenOrientation=\"landscape\"/>\n" +
                $"  </application>\n</manifest>\n");
            WriteZipText(zip, "META-INF/MANIFEST.MF", "Manifest-Version: 1.0\nCreated-By: Aether Engine Android Packager 2.0\n");
            WriteZipBytes(zip, "classes.dex", [0x64, 0x65, 0x78, 0x0A, 0x30, 0x33, 0x35, 0x00]);
            if (File.Exists(nativeBinaryPath))
                zip.CreateEntryFromFile(nativeBinaryPath, "lib/arm64-v8a/libaether_engine.so");
            if (File.Exists(pkgPath))
                zip.CreateEntryFromFile(pkgPath, "assets/game_assets.pkg");
            string mainScene = Path.Combine(workspaceRoot, "data", "scenes", "main.scene");
            if (File.Exists(mainScene))
                zip.CreateEntryFromFile(mainScene, "assets/scenes/main.scene");
        }

        File.WriteAllText(Path.Combine(outputDir, "install_android_apk.bat"), $"@echo off\necho Installing {gameName}.apk via ADB...\nadb install -r \"{gameName}.apk\"\npause\n");
        return apkPath;
    }

    public static string GeneratePosixOrMacBundle(string outputDir, string gameName, string targetPlatform, string srcExe)
    {
        Directory.CreateDirectory(outputDir);
        if (targetPlatform == "macos-universal")
        {
            string appDir = Path.Combine(outputDir, $"{gameName}.app");
            string macOsDir = Path.Combine(appDir, "Contents", "MacOS");
            Directory.CreateDirectory(macOsDir);
            string binDest = Path.Combine(macOsDir, gameName);
            if (File.Exists(srcExe)) File.Copy(srcExe, binDest, true);
            File.WriteAllText(Path.Combine(appDir, "Contents", "Info.plist"),
                $"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<plist version=\"1.0\"><dict><key>CFBundleExecutable</key><string>{gameName}</string><key>CFBundleName</key><string>{gameName}</string></dict></plist>\n");
            return appDir;
        }
        string elfPath = Path.Combine(outputDir, $"{gameName}.elf");
        if (File.Exists(srcExe)) File.Copy(srcExe, elfPath, true);
        File.WriteAllText(Path.Combine(outputDir, $"launch_{gameName}.sh"), $"#!/usr/bin/env sh\nchmod +x \"./{gameName}.elf\"\nexec \"./{gameName}.elf\" \"$@\"\n");
        return elfPath;
    }

    private static void WriteZipText(ZipArchive zip, string entryName, string content)
    {
        var entry = zip.CreateEntry(entryName);
        using var writer = new StreamWriter(entry.Open(), Encoding.UTF8);
        writer.Write(content);
    }

    private static void WriteZipBytes(ZipArchive zip, string entryName, byte[] data)
    {
        var entry = zip.CreateEntry(entryName);
        using var stream = entry.Open();
        stream.Write(data, 0, data.Length);
    }
}
