using System.Collections.Specialized;
using System.Windows;
using System.Windows.Controls;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class ConsoleView : UserControl
{
    private MainViewModel? ViewModel => DataContext as MainViewModel;

    public ConsoleView()
    {
        InitializeComponent();
        Loaded += (_, _) =>
        {
            if (ViewModel?.ConsoleLogs is INotifyCollectionChanged obs)
            {
                obs.CollectionChanged += (_, _) =>
                {
                    if (LogListBox.Items.Count > 0)
                    {
                        LogListBox.ScrollIntoView(LogListBox.Items[^1]);
                    }
                };
            }
        };
    }

    private void OnClearClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.ConsoleLogs.Clear();
    }
}
