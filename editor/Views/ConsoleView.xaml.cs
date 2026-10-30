using System.Collections.Specialized;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class ConsoleView : UserControl
{
    private MainViewModel? ViewModel => DataContext as MainViewModel;

    public ConsoleView()
    {
        InitializeComponent();
        Loaded += OnLoaded;
    }

    private void OnLoaded(object sender, RoutedEventArgs e)
    {
        if (ViewModel?.LogEntries is INotifyCollectionChanged obs)
        {
            obs.CollectionChanged += (_, _) =>
            {
                if (AutoScrollCheck.IsChecked == true && LogListBox.Items.Count > 0)
                {
                    LogListBox.ScrollIntoView(LogListBox.Items[^1]);
                }
            };
        }
    }

    private void OnClearClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.ClearLogs();
    }

    private void OnLogFilterChanged(object sender, TextChangedEventArgs e)
    {
        string filter = LogFilterBox.Text.Trim();
        var view = CollectionViewSource.GetDefaultView(LogListBox.ItemsSource);
        if (view == null) return;

        if (string.IsNullOrEmpty(filter))
        {
            view.Filter = null;
        }
        else
        {
            view.Filter = obj =>
            {
                if (obj is ConsoleLogItem item)
                {
                    return item.Message.Contains(filter, StringComparison.OrdinalIgnoreCase) ||
                           item.Severity.Contains(filter, StringComparison.OrdinalIgnoreCase);
                }
                return false;
            };
        }
    }
}
