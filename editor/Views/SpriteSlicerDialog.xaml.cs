using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Shapes;
using GameEngine.Editor.Services;
using Microsoft.Win32;

namespace GameEngine.Editor.Views;

public partial class SpriteSlicerDialog : Window
{
    private BitmapImage? _bitmap;
    private List<SpriteFrameDesc> _frames = new();
    private readonly string _workspaceRoot;

    public SpriteSlicerDialog(string workspaceRoot, string? initialImagePath = null)
    {
        InitializeComponent();
        _workspaceRoot = workspaceRoot;

        if (!string.IsNullOrEmpty(initialImagePath) && File.Exists(initialImagePath))
        {
            LoadImage(initialImagePath);
        }
    }

    private void OnBrowseClick(object sender, RoutedEventArgs e)
    {
        var dlg = new OpenFileDialog
        {
            Filter = "Image Files (*.png;*.jpg)|*.png;*.jpg|All Files (*.*)|*.*",
            InitialDirectory = System.IO.Path.Combine(_workspaceRoot, "data", "assets")
        };

        if (dlg.ShowDialog() == true)
        {
            LoadImage(dlg.FileName);
        }
    }

    private void LoadImage(string path)
    {
        try
        {
            TxtTexturePath.Text = path;
            _bitmap = new BitmapImage();
            _bitmap.BeginInit();
            _bitmap.CacheOption = BitmapCacheOption.OnLoad;
            _bitmap.UriSource = new Uri(path, UriKind.Absolute);
            _bitmap.EndInit();

            ImgPreview.Source = _bitmap;
            TxtDimensions.Text = $"Image Size: {_bitmap.PixelWidth} x {_bitmap.PixelHeight} px";
            UpdateSlices();
        }
        catch (Exception ex)
        {
            StudioDialog.ShowError(this, "Hata", $"Resim yüklenemedi: {ex.Message}");
        }
    }

    private void OnParamsChanged(object sender, TextChangedEventArgs e)
    {
        UpdateSlices();
    }

    private void UpdateSlices()
    {
        if (_bitmap == null || SliceCanvas == null) return;

        if (!int.TryParse(TxtCellWidth.Text, out int cw) || cw <= 0) cw = 32;
        if (!int.TryParse(TxtCellHeight.Text, out int ch) || ch <= 0) ch = 32;
        if (!int.TryParse(TxtPadding.Text, out int pad) || pad < 0) pad = 0;

        int w = _bitmap.PixelWidth;
        int h = _bitmap.PixelHeight;

        SliceCanvas.Width = w;
        SliceCanvas.Height = h;
        SliceCanvas.Children.Clear();

        _frames = SpriteSlicerService.ComputeGridSlices(w, h, cw, ch, pad);
        TxtFramesCount.Text = $"Total Frames: {_frames.Count}";

        var dashBrush = new SolidColorBrush(Color.FromRgb(52, 211, 153));
        foreach (var f in _frames)
        {
            var r = new Rectangle
            {
                Width = f.Width,
                Height = f.Height,
                Stroke = dashBrush,
                StrokeThickness = 1,
                StrokeDashArray = new DoubleCollection { 2, 2 }
            };
            Canvas.SetLeft(r, f.X);
            Canvas.SetTop(r, f.Y);
            SliceCanvas.Children.Add(r);
        }
    }

    private void OnExportClick(object sender, RoutedEventArgs e)
    {
        if (_bitmap == null || _frames.Count == 0)
        {
            StudioDialog.ShowWarning(this, "Uyarı", "Lütfen önce geçerli dilimleme parametrelerine sahip bir resim yükleyin.");
            return;
        }

        string outDir = System.IO.Path.Combine(_workspaceRoot, "data", "assets", "atlases");
        string vfsPath = $"@assets://textures/{System.IO.Path.GetFileName(TxtTexturePath.Text)}";
        string outPath = SpriteSlicerService.ExportAtlasFile(vfsPath, _bitmap.PixelWidth, _bitmap.PixelHeight, _frames, outDir);
        if (Owner is MainWindow mw) mw.ViewModel.RefreshAssets();
        else if (Application.Current?.MainWindow is MainWindow mainWin) mainWin.ViewModel.RefreshAssets();

        StudioDialog.ShowInfo(this, "Dilimleme Başarılı", $"Atlas başarıyla oluşturuldu!\n\nKonum: {outPath}\nDilimlenen Kare Sayısı: {_frames.Count}");
    }

    private void OnCloseClick(object sender, RoutedEventArgs e)
    {
        Close();
    }
}
