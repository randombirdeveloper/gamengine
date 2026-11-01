using System.IO;
using System.Linq;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.Services;

public static class DocScreenshotGenerator
{
    private const int DefaultWidth = 1440;
    private const int DefaultHeight = 900;
    private const int DialogHubWidth = 860;
    private const int DialogHubHeight = 560;
    private const int DialogBuildWidth = 720;
    private const int DialogBuildHeight = 520;
    private const double Dpi = 96.0;

    public static void GenerateAll(MainWindow window, string outputDir)
    {
        Directory.CreateDirectory(outputDir);

        if (window.Content is FrameworkElement root)
        {
            root.Width = DefaultWidth;
            root.Height = DefaultHeight;
            root.Measure(new Size(DefaultWidth, DefaultHeight));
            root.Arrange(new Rect(0, 0, DefaultWidth, DefaultHeight));
            root.UpdateLayout();

            if (window.ViewModel.ActiveScene.RootEntities.Count > 0)
            {
                window.ViewModel.SelectedEntity = window.ViewModel.ActiveScene.RootEntities[0];
            }

            SaveFrameworkElement(root, DefaultWidth, DefaultHeight, Path.Combine(outputDir, "editor-workspace-preview.png"));

            int vpW = (int)window.ViewportPanel.ActualWidth;
            int vpH = (int)window.ViewportPanel.ActualHeight;
            if (vpW <= 0 || vpH <= 0)
            {
                vpW = 860;
                vpH = 560;
            }

            SaveFrameworkElement(window.ViewportPanel, vpW, vpH, Path.Combine(outputDir, "scene-viewport-preview.png"));

            window.ViewportPanel.SetTab(false);
            window.UpdateLayout();
            SaveFrameworkElement(window.ViewportPanel, vpW, vpH, Path.Combine(outputDir, "game-runtime-preview.png"));
            window.ViewportPanel.SetTab(true);

            window.AssetsPanel.Visibility = Visibility.Collapsed;
            window.NodeGraphPanel.Visibility = Visibility.Visible;
            window.UpdateLayout();
            SaveFrameworkElement(root, DefaultWidth, DefaultHeight, Path.Combine(outputDir, "visual-script-animator-preview.png"));

            window.NodeGraphPanel.Visibility = Visibility.Collapsed;
            window.AudioMixerPanel.Visibility = Visibility.Visible;
            window.UpdateLayout();
            SaveFrameworkElement(root, DefaultWidth, DefaultHeight, Path.Combine(outputDir, "audio-mixer-profiler-preview.png"));

            var projectHub = new NewProjectDialog(window.ViewModel.WorkspaceRoot);
            if (projectHub.Content is FrameworkElement hubRoot)
            {
                hubRoot.Width = DialogHubWidth;
                hubRoot.Height = DialogHubHeight;
                SaveFrameworkElement(hubRoot, DialogHubWidth, DialogHubHeight, Path.Combine(outputDir, "project-hub-preview.png"));
            }

            var buildDialog = new BuildSettingsDialog(window.ViewModel.WorkspaceRoot);
            if (buildDialog.Content is FrameworkElement buildRoot)
            {
                buildRoot.Width = DialogBuildWidth;
                buildRoot.Height = DialogBuildHeight;
                SaveFrameworkElement(buildRoot, DialogBuildWidth, DialogBuildHeight, Path.Combine(outputDir, "build-export-preview.png"));
            }
        }
    }

    private static void SaveFrameworkElement(FrameworkElement visual, int width, int height, string filePath)
    {
        visual.Measure(new Size(width, height));
        visual.Arrange(new Rect(0, 0, width, height));
        visual.UpdateLayout();

        RenderTargetBitmap rtb = new(width, height, Dpi, Dpi, PixelFormats.Pbgra32);
        rtb.Render(visual);

        PngBitmapEncoder encoder = new();
        encoder.Frames.Add(BitmapFrame.Create(rtb));

        using FileStream stream = File.Create(filePath);
        encoder.Save(stream);
    }
}
