using System.Diagnostics;
using System.IO;
using System.Windows;
using System.Windows.Media;

namespace GameEngine.Editor.Views;

public partial class BuildResultDialog : Window
{
    private readonly string _exePath;

    public BuildResultDialog(bool success, string gameTitle, string exePath, string? errorMessage = null)
    {
        InitializeComponent();
        _exePath = exePath;

        TxtGameName.Text = gameTitle;
        TxtPath.Text = exePath;

        if (success)
        {
            ApplySuccessState(exePath);
        }
        else
        {
            ApplyFailureState(errorMessage);
        }
    }

    private void ApplySuccessState(string exePath)
    {
        TxtTitle.Text = "Derleme Başarıyla Tamamlandı!";
        TxtTitle.Foreground = new SolidColorBrush(Color.FromRgb(52, 211, 153));
        TxtSubtitle.Text = "Oyun paketiniz bağımsız yürütülebilir dosya olarak hazırlandı.";
        IconBadge.Background = new SolidColorBrush(Color.FromRgb(20, 83, 45));
        IconBadge.BorderBrush = new SolidColorBrush(Color.FromRgb(34, 197, 94));
        TxtIcon.Text = "✓";
        TxtIcon.Foreground = new SolidColorBrush(Color.FromRgb(134, 239, 172));

        if (File.Exists(exePath))
        {
            long bytes = new FileInfo(exePath).Length;
            TxtFileSize.Text = bytes >= 1048576 ? $"{bytes / 1048576.0:F2} MB" : $"{bytes / 1024.0:F1} KB";
        }
        else
        {
            TxtFileSize.Text = "Dağıtım Dizini Hazır";
        }
    }

    private void ApplyFailureState(string? errorMessage)
    {
        TxtTitle.Text = "Derleme Başarısız Oldu!";
        TxtTitle.Foreground = new SolidColorBrush(Color.FromRgb(248, 113, 113));
        TxtSubtitle.Text = string.IsNullOrEmpty(errorMessage) ? "Ninja C17 derleyicisi bir hata bildirdi. Konsol logunu inceleyin." : errorMessage;
        IconBadge.Background = new SolidColorBrush(Color.FromRgb(127, 29, 29));
        IconBadge.BorderBrush = new SolidColorBrush(Color.FromRgb(239, 68, 68));
        TxtIcon.Text = "✕";
        TxtIcon.Foreground = new SolidColorBrush(Color.FromRgb(254, 202, 202));
        TxtFileSize.Text = "Oluşturulamadı";
        BtnRunGame.Visibility = Visibility.Collapsed;
        BtnShowFolder.Visibility = Visibility.Collapsed;
    }

    private void OnShowFolderClick(object sender, RoutedEventArgs e)
    {
        try
        {
            if (File.Exists(_exePath))
            {
                Process.Start("explorer.exe", $"/select,\"{_exePath}\"");
            }
            else
            {
                string? dir = Path.GetDirectoryName(_exePath);
                if (dir != null && Directory.Exists(dir))
                {
                    Process.Start("explorer.exe", $"\"{dir}\"");
                }
            }
        }
        catch (Exception ex)
        {
            StudioDialog.ShowError(this, "Hata", $"Klasör açılamadı: {ex.Message}");
        }
    }

    private void OnRunGameClick(object sender, RoutedEventArgs e)
    {
        try
        {
            if (_exePath.EndsWith(".exe", StringComparison.OrdinalIgnoreCase) && File.Exists(_exePath))
            {
                Process.Start(new ProcessStartInfo(_exePath) { WorkingDirectory = Path.GetDirectoryName(_exePath)! });
                Close();
            }
            else if (_exePath.EndsWith(".html", StringComparison.OrdinalIgnoreCase) && File.Exists(_exePath))
            {
                Process.Start(new ProcessStartInfo(_exePath) { UseShellExecute = true });
                Close();
            }
            else if (File.Exists(_exePath) || Directory.Exists(_exePath))
            {
                Process.Start("explorer.exe", $"/select,\"{_exePath}\"");
                Close();
            }
            else
            {
                StudioDialog.ShowWarning(this, "Hata", "Hedef oyun paketi bulunamadı!");
            }
        }
        catch (Exception ex)
        {
            StudioDialog.ShowError(this, "Hata", $"Oyun başlatılamadı: {ex.Message}");
        }
    }

    private void OnCloseClick(object sender, RoutedEventArgs e) => Close();
}
