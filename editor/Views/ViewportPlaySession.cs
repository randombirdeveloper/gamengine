using System.IO;
using System.Windows;
using System.Windows.Input;
using GameEngine.Editor.Interop;
using GameEngine.Editor.Services;

namespace GameEngine.Editor.Views;

public partial class ViewportView
{
    public void SetTab(bool isScene)
    {
        if (_isGameTab == !isScene && (isScene || _gameRunner.IsRunning || GpuFpsViewport.IsRunning || (UseNativeGameView && ViewModel!.Host!.IsPlaying))) return;
        _isGameTab = !isScene; ViewportTabController.ApplyTabStyle(BtnSceneTab, BtnGameTab, isScene);
        bool nativeFps = !isScene && string.Equals(ViewModel?.ActiveScene.GameModule, "fps3d", StringComparison.OrdinalIgnoreCase);
        GpuFpsViewport.Visibility = nativeFps ? Visibility.Visible : Visibility.Collapsed;
        bool hasHost = HasNativeHost, useNativeGame = !isScene && UseNativeGameView;
        SimBanner.Visibility = (!isScene && !(ViewModel?.Is3DMode == true || ViewModel?.ActiveScene.GameModule == "fps3d")) ? Visibility.Visible : Visibility.Collapsed;
        NativeViewport.Visibility = (isScene ? hasHost : useNativeGame) ? Visibility.Visible : Visibility.Collapsed;
        FpsSurface.Visibility = (!isScene && !nativeFps && !useNativeGame && (ViewModel?.Is3DMode == true || ViewModel?.ActiveScene.GameModule == "fps3d")) ? Visibility.Visible : Visibility.Collapsed;
        GameCanvas.Visibility = (!isScene && !nativeFps && !useNativeGame && FpsSurface.Visibility != Visibility.Visible) ? Visibility.Visible : Visibility.Collapsed;
        GridCanvas.Visibility = EntitiesCanvas.Visibility = GizmoCanvas.Visibility = isScene ? Visibility.Visible : Visibility.Collapsed;
        if (isScene)
        {
            GpuFpsViewport.Stop();
            FpsMouseLook.Unlock(this); ReleaseMouseCapture();
            if (hasHost) { ViewModel!.Host!.StopPlay(); NativeViewport.AttachHost(ViewModel.Host, HostViewKind.Scene); }
            _gameRunner.Stop();
            if (_playModeSnapshot != null && ViewModel != null)
            { string? prevSel = ViewModel.SelectedEntity?.Name; ViewModel.ActiveScene = _playModeSnapshot; _playModeSnapshot = null; ViewModel.SelectedEntity = (prevSel != null ? ViewModel.ActiveScene.FindEntity(prevSel) : null) ?? ViewModel.ActiveScene.RootEntities.FirstOrDefault(); }
            if (ViewModel != null) ViewModel.IsPlayingInEditor = false;
            Redraw();
        }
        else if (ViewModel != null)
        {
            _playModeSnapshot = ViewModel.ActiveScene.Clone();
            string autoPath = Path.Combine(ViewModel.WorkspaceRoot, "data", "scenes", "editor_autosave.scene");
            Directory.CreateDirectory(Path.GetDirectoryName(autoPath)!); SceneSerializer.SaveScene(ViewModel.ActiveScene.Clone(), autoPath);
            if (ViewModel.Host != null) ViewModel.Host.IsGameMode = !string.IsNullOrEmpty(ViewModel.ActiveScene.GameModule);
            if (nativeFps) { _gameRunner.Stop(); NativeViewport.DetachHost(); GpuFpsViewport.Start(ViewModel.WorkspaceRoot, ViewModel.ActiveScene); }
            else if (useNativeGame) { HostSyncService.SyncFullScene(ViewModel.Host!, ViewModel.ActiveScene); BlueprintScriptRunner.ExecuteSceneStep("OnStart", ViewModel.ActiveScene, 0.0166f, ViewModel.WorkspaceRoot, ViewModel.Host); NativeViewport.AttachHost(ViewModel.Host!, HostViewKind.Game); ViewModel.Host!.StartPlay(); }
            else { _gameRunner.Start(GameCanvas, ViewModel.ActiveScene, ViewModel.Host, FpsSurface); if (FpsSurface.Visibility == Visibility.Visible) FpsMouseLook.Lock(this); }
            ViewModel.IsPlayingInEditor = true; Focus(); Keyboard.Focus(this);
        }
        ViewModel?.AddLog(isScene ? "[VIEWPORT] Switched to Scene Edit View (Scene restored)." : "[VIEWPORT] Switched to Live Game View.");
    }

}
