using System.Windows.Media;

namespace GameEngine.Editor.Services;

public sealed class EditorFrameLoop
{
    private const double FixedDeltaTime = 1.0 / 60.0;
    private const double MaxAccumulatorSec = 0.2;
    private const int MaxSubsteps = 4;
    private readonly System.Diagnostics.Stopwatch _stopwatch = new();
    private double _previousTimeSec;
    private double _accumulator;
    private bool _isRunning;
    private bool _isStepping;

    public event Action<float>? FixedUpdate;
    public event Action<float>? Render;

    public bool IsPaused { get; set; }

    public void Start()
    {
        if (_isRunning) return;
        _isRunning = true;
        _stopwatch.Restart();
        _previousTimeSec = _stopwatch.Elapsed.TotalSeconds;
        _accumulator = 0.0;
        CompositionTarget.Rendering += OnRendering;
    }

    public void Stop()
    {
        if (!_isRunning) return;
        _isRunning = false;
        CompositionTarget.Rendering -= OnRendering;
        _stopwatch.Stop();
        _accumulator = 0.0;
    }

    public void Step()
    {
        IsPaused = true;
        _isStepping = true;
        FixedUpdate?.Invoke((float)FixedDeltaTime);
        Render?.Invoke(1.0f);
        _isStepping = false;
    }

    private void OnRendering(object? sender, EventArgs e)
    {
        if (!_isRunning || _isStepping) return;

        double currentTimeSec = _stopwatch.Elapsed.TotalSeconds;
        double frameDelta = currentTimeSec - _previousTimeSec;
        _previousTimeSec = currentTimeSec;

        if (frameDelta <= 0.0) return;
        if (frameDelta > MaxAccumulatorSec) frameDelta = MaxAccumulatorSec;

        if (!IsPaused)
        {
            _accumulator += frameDelta;
            int substeps = 0;
            while (_accumulator >= FixedDeltaTime && substeps < MaxSubsteps)
            {
                FixedUpdate?.Invoke((float)FixedDeltaTime);
                _accumulator -= FixedDeltaTime;
                substeps++;
            }
            if (_accumulator >= FixedDeltaTime)
            {
                _accumulator = 0.0;
            }
        }
        else
        {
            _accumulator = 0.0;
        }

        float alpha = IsPaused ? 1.0f : (float)Math.Clamp(_accumulator / FixedDeltaTime, 0.0, 1.0);
        Render?.Invoke(alpha);
    }
}
