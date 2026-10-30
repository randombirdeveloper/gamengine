using System.Collections.ObjectModel;
using System.IO;
using System.Text;
using System.Windows;
using System.Windows.Controls;

namespace GameEngine.Editor.Views;

public sealed class LocaleEntryItem
{
    public string Section { get; set; } = "ui.menu";
    public string Key { get; set; } = "new_key";
    public string EnValue { get; set; } = "";
    public string TrValue { get; set; } = "";
}

public partial class LocalizationEditorDialog : Window
{
    private readonly string _workspaceRoot;
    private readonly ObservableCollection<LocaleEntryItem> _allItems = new();

    public LocalizationEditorDialog(string workspaceRoot)
    {
        InitializeComponent();
        _workspaceRoot = workspaceRoot;
        LoadLocales();
    }

    private void LoadLocales()
    {
        _allItems.Clear();
        string enPath = Path.Combine(_workspaceRoot, "data", "locales", "en-US.loc");
        string trPath = Path.Combine(_workspaceRoot, "data", "locales", "tr-TR.loc");

        var enDict = ParseLocFile(enPath);
        var trDict = ParseLocFile(trPath);
        var allKeys = enDict.Keys.Union(trDict.Keys).OrderBy(k => k).ToList();

        foreach (var fullKey in allKeys)
        {
            string section = fullKey.Contains('.') ? fullKey[..fullKey.LastIndexOf('.')] : "general";
            string key = fullKey.Contains('.') ? fullKey[(fullKey.LastIndexOf('.') + 1)..] : fullKey;

            enDict.TryGetValue(fullKey, out string? enVal);
            trDict.TryGetValue(fullKey, out string? trVal);

            _allItems.Add(new LocaleEntryItem
            {
                Section = section,
                Key = key,
                EnValue = enVal ?? "",
                TrValue = trVal ?? ""
            });
        }

        FilterList();
        TxtSummary.Text = $"Total Entries: {_allItems.Count}";
    }

    private static Dictionary<string, string> ParseLocFile(string path)
    {
        var dict = new Dictionary<string, string>();
        if (!File.Exists(path)) return dict;

        string currentSection = "general";
        foreach (var rawLine in File.ReadAllLines(path))
        {
            string line = rawLine.Trim();
            if (string.IsNullOrEmpty(line) || line.StartsWith("#") || line.StartsWith(";")) continue;
            if (line.StartsWith("[") && line.EndsWith("]"))
            {
                currentSection = line[1..^1].Trim();
            }
            else if (line.Contains('='))
            {
                int eq = line.IndexOf('=');
                string key = line[..eq].Trim();
                string val = line[(eq + 1)..].Trim().Trim('"');
                dict[$"{currentSection}.{key}"] = val;
            }
        }
        return dict;
    }

    private void FilterList()
    {
        string filter = TxtSearch.Text.Trim();
        if (string.IsNullOrEmpty(filter))
        {
            GridLocales.ItemsSource = _allItems;
        }
        else
        {
            GridLocales.ItemsSource = _allItems.Where(i =>
                i.Section.Contains(filter, StringComparison.OrdinalIgnoreCase) ||
                i.Key.Contains(filter, StringComparison.OrdinalIgnoreCase) ||
                i.EnValue.Contains(filter, StringComparison.OrdinalIgnoreCase) ||
                i.TrValue.Contains(filter, StringComparison.OrdinalIgnoreCase)
            ).ToList();
        }
    }

    private void OnSearchChanged(object sender, TextChangedEventArgs e) => FilterList();

    private void OnAddKeyClick(object sender, RoutedEventArgs e)
    {
        var item = new LocaleEntryItem { Section = "ui.custom", Key = $"key_{_allItems.Count + 1}", EnValue = "English Text", TrValue = "Türkçe Metin" };
        _allItems.Add(item);
        FilterList();
        GridLocales.SelectedItem = item;
        GridLocales.ScrollIntoView(item);
    }

    private void OnCheckMissingClick(object sender, RoutedEventArgs e)
    {
        var missing = _allItems.Where(i => string.IsNullOrWhiteSpace(i.EnValue) || string.IsNullOrWhiteSpace(i.TrValue)).ToList();
        if (missing.Count == 0)
        {
            MessageBox.Show("Tüm anahtarlar eksiksiz çevrilmiş durumda! Hiçbir eksik metin bulunamadı.", "Doğrulama Başarılı", MessageBoxButton.OK, MessageBoxImage.Information);
        }
        else
        {
            MessageBox.Show($"Toplam {missing.Count} anahtarda eksik çeviri tespit edildi!", "Eksik Çeviri Uyarısı", MessageBoxButton.OK, MessageBoxImage.Warning);
            GridLocales.ItemsSource = missing;
        }
    }

    private void OnSaveClick(object sender, RoutedEventArgs e)
    {
        string enPath = Path.Combine(_workspaceRoot, "data", "locales", "en-US.loc");
        string trPath = Path.Combine(_workspaceRoot, "data", "locales", "tr-TR.loc");

        SaveLocFile(enPath, item => item.EnValue);
        SaveLocFile(trPath, item => item.TrValue);

        TxtStatus.Text = $"Locales saved successfully at {DateTime.Now:HH:mm:ss}";
        MessageBox.Show("Yerelleştirme dosyaları başarıyla kaydedildi!", "Kayıt Başarılı", MessageBoxButton.OK, MessageBoxImage.Information);
    }

    private void SaveLocFile(string path, Func<LocaleEntryItem, string> valSelector)
    {
        var sb = new StringBuilder();
        var groups = _allItems.GroupBy(i => i.Section).OrderBy(g => g.Key);

        foreach (var g in groups)
        {
            sb.AppendLine($"[{g.Key}]");
            foreach (var item in g)
            {
                sb.AppendLine($"{item.Key} = \"{valSelector(item)}\"");
            }
            sb.AppendLine();
        }

        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        File.WriteAllText(path, sb.ToString(), Encoding.UTF8);
    }

    private void OnCloseClick(object sender, RoutedEventArgs e) => Close();
}
