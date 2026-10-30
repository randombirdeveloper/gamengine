using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class HistoryView : UserControl
{
    private MainViewModel? ViewModel => DataContext as MainViewModel;

    public HistoryView()
    {
        InitializeComponent();
        DataContextChanged += OnDataContextChanged;
    }

    private void OnDataContextChanged(object sender, DependencyPropertyChangedEventArgs e)
    {
        if (e.OldValue is MainViewModel oldVm)
        {
            oldVm.History.HistoryChanged -= RefreshHistory;
        }

        if (e.NewValue is MainViewModel newVm)
        {
            newVm.History.HistoryChanged += RefreshHistory;
            RefreshHistory();
        }
    }

    private void RefreshHistory()
    {
        if (ViewModel == null) return;

        HistoryItemsList.Children.Clear();
        var undo = ViewModel.History.UndoHistory;
        var redo = ViewModel.History.RedoHistory;

        TxtStatus.Text = $"{undo.Count} Undos | {redo.Count} Redos";
        BtnUndo.IsEnabled = ViewModel.History.CanUndo;
        BtnRedo.IsEnabled = ViewModel.History.CanRedo;

        for (int i = 0; i < undo.Count; i++)
        {
            var item = undo[i];
            bool isLatest = i == 0;
            var border = new Border
            {
                Background = isLatest ? new SolidColorBrush(Color.FromRgb(44, 93, 136)) : new SolidColorBrush(Color.FromRgb(34, 34, 34)),
                BorderBrush = new SolidColorBrush(Color.FromRgb(50, 50, 50)),
                BorderThickness = new Thickness(1),
                CornerRadius = new CornerRadius(3),
                Margin = new Thickness(2),
                Padding = new Thickness(6, 4, 6, 4)
            };

            var sp = new StackPanel { Orientation = Orientation.Horizontal };
            sp.Children.Add(new TextBlock
            {
                Text = isLatest ? "● " : "○ ",
                Foreground = isLatest ? new SolidColorBrush(Color.FromRgb(56, 189, 248)) : new SolidColorBrush(Color.FromRgb(140, 140, 140)),
                FontSize = 10,
                FontWeight = FontWeights.Bold
            });
            sp.Children.Add(new TextBlock
            {
                Text = item.Description,
                Foreground = isLatest ? Brushes.White : new SolidColorBrush(Color.FromRgb(200, 200, 200)),
                FontSize = 10
            });

            border.Child = sp;
            HistoryItemsList.Children.Add(border);
        }

        if (undo.Count == 0 && redo.Count == 0)
        {
            HistoryItemsList.Children.Add(new TextBlock
            {
                Text = "No command history yet. Edit entities or transforms to record steps.",
                Foreground = new SolidColorBrush(Color.FromRgb(120, 120, 120)),
                FontSize = 10,
                Margin = new Thickness(8)
            });
        }
    }

    private void OnUndoClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.History.Undo();
    }

    private void OnRedoClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.History.Redo();
    }

    private void OnClearClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.History.Clear();
    }
}
