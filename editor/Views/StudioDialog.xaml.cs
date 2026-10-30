using System.Windows;
using System.Windows.Input;
using System.Windows.Media;

namespace GameEngine.Editor.Views;

public enum StudioDialogResult
{
    Ok,
    Cancel,
    No
}

public partial class StudioDialog : Window
{
    public StudioDialogResult Result { get; private set; } = StudioDialogResult.Cancel;

    public StudioDialog()
    {
        InitializeComponent();
    }

    private void OnHeaderMouseDown(object sender, MouseButtonEventArgs e)
    {
        if (e.ChangedButton == MouseButton.Left) DragMove();
    }

    private void OnCloseClick(object sender, RoutedEventArgs e)
    {
        Result = StudioDialogResult.Cancel;
        Close();
    }

    private void OnOkClick(object sender, RoutedEventArgs e)
    {
        Result = StudioDialogResult.Ok;
        Close();
    }

    private void OnCancelClick(object sender, RoutedEventArgs e)
    {
        Result = StudioDialogResult.Cancel;
        Close();
    }

    private void OnNoClick(object sender, RoutedEventArgs e)
    {
        Result = StudioDialogResult.No;
        Close();
    }

    public static void ShowInfo(Window? owner, string title, string message)
    {
        var dlg = new StudioDialog { Owner = owner };
        dlg.TxtTitle.Text = title;
        dlg.TxtHeader.Text = title;
        dlg.TxtMessage.Text = message;
        dlg.TxtIcon.Text = "ℹ";
        dlg.TxtIcon.Foreground = new SolidColorBrush(Color.FromRgb(56, 189, 248));
        dlg.IconBadge.Background = new SolidColorBrush(Color.FromRgb(30, 41, 59));
        dlg.BtnCancel.Visibility = Visibility.Collapsed;
        dlg.BtnNo.Visibility = Visibility.Collapsed;
        dlg.BtnOk.Content = "Tamam";
        dlg.ShowDialog();
    }

    public static void ShowWarning(Window? owner, string title, string message)
    {
        var dlg = new StudioDialog { Owner = owner };
        dlg.TxtTitle.Text = title;
        dlg.TxtHeader.Text = title;
        dlg.TxtMessage.Text = message;
        dlg.TxtIcon.Text = "⚠";
        dlg.TxtIcon.Foreground = new SolidColorBrush(Color.FromRgb(251, 191, 36));
        dlg.IconBadge.Background = new SolidColorBrush(Color.FromRgb(45, 35, 20));
        dlg.BtnCancel.Visibility = Visibility.Collapsed;
        dlg.BtnNo.Visibility = Visibility.Collapsed;
        dlg.BtnOk.Content = "Tamam";
        dlg.ShowDialog();
    }

    public static void ShowError(Window? owner, string title, string message)
    {
        var dlg = new StudioDialog { Owner = owner };
        dlg.TxtTitle.Text = title;
        dlg.TxtHeader.Text = title;
        dlg.TxtMessage.Text = message;
        dlg.TxtIcon.Text = "✕";
        dlg.TxtIcon.Foreground = new SolidColorBrush(Color.FromRgb(248, 113, 113));
        dlg.IconBadge.Background = new SolidColorBrush(Color.FromRgb(50, 25, 25));
        dlg.BtnCancel.Visibility = Visibility.Collapsed;
        dlg.BtnNo.Visibility = Visibility.Collapsed;
        dlg.BtnOk.Content = "Tamam";
        dlg.ShowDialog();
    }

    public static bool ShowConfirm(Window? owner, string title, string message, string okText = "Evet", string cancelText = "İptal")
    {
        var dlg = new StudioDialog { Owner = owner };
        dlg.TxtTitle.Text = title;
        dlg.TxtHeader.Text = title;
        dlg.TxtMessage.Text = message;
        dlg.TxtIcon.Text = "?";
        dlg.TxtIcon.Foreground = new SolidColorBrush(Color.FromRgb(96, 165, 250));
        dlg.IconBadge.Background = new SolidColorBrush(Color.FromRgb(25, 35, 55));
        dlg.BtnCancel.Visibility = Visibility.Visible;
        dlg.BtnCancel.Content = cancelText;
        dlg.BtnNo.Visibility = Visibility.Collapsed;
        dlg.BtnOk.Content = okText;
        dlg.ShowDialog();
        return dlg.Result == StudioDialogResult.Ok;
    }

    public static StudioDialogResult ShowSavePrompt(Window? owner, string sceneName)
    {
        var dlg = new StudioDialog { Owner = owner };
        dlg.TxtTitle.Text = "Sahneyi Kaydet";
        dlg.TxtHeader.Text = "Kaydedilmemiş Değişiklikler";
        dlg.TxtMessage.Text = $"'{sceneName}' sahnesinde kaydedilmemiş değişiklikler var.\n\nKapatmadan önce kaydetmek istiyor musunuz?";
        dlg.TxtIcon.Text = "💾";
        dlg.TxtIcon.Foreground = new SolidColorBrush(Color.FromRgb(52, 211, 153));
        dlg.IconBadge.Background = new SolidColorBrush(Color.FromRgb(20, 45, 35));
        dlg.BtnCancel.Visibility = Visibility.Visible;
        dlg.BtnCancel.Content = "İptal";
        dlg.BtnNo.Visibility = Visibility.Visible;
        dlg.BtnNo.Content = "Kaydetme";
        dlg.BtnOk.Content = "Kaydet";
        dlg.ShowDialog();
        return dlg.Result;
    }
}
