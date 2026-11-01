using System.IO;

namespace GameEngine.Editor.Tests;

public static class EditorSelfTestRunner
{
    public static int Run(string rootDir)
    {
        string tempWorkspace = Path.Combine(Path.GetTempPath(), "aether_test_workspace_" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(tempWorkspace);
        try
        {
            EditorModelAndSceneTests.RunAll(tempWorkspace);
            EditorSimulationTests.RunAll(tempWorkspace);
            EditorExportAndGizmoTests.RunAll(rootDir, tempWorkspace);
            return 0;
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine($"[SELF-TEST FAILED] {ex}");
            return 1;
        }
        finally
        {
            try
            {
                if (Directory.Exists(tempWorkspace))
                {
                    Directory.Delete(tempWorkspace, true);
                }
            }
            catch
            {
            }
        }
    }
}
