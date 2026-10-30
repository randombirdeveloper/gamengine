using System.Collections.ObjectModel;

namespace GameEngine.Editor.Models;

public sealed class AnimationKeyframe
{
    public float Time { get; set; }
    public float Value { get; set; }

    public AnimationKeyframe(float time = 0.0f, float value = 0.0f)
    {
        Time = time;
        Value = value;
    }
}

public sealed class AnimationTrack
{
    public string PropertyName { get; set; } = "PositionX";
    public ObservableCollection<AnimationKeyframe> Keyframes { get; } = [];

    public float Evaluate(float time)
    {
        if (Keyframes.Count == 0) return 0.0f;
        if (Keyframes.Count == 1) return Keyframes[0].Value;

        var ordered = Keyframes.OrderBy(k => k.Time).ToList();
        if (time <= ordered[0].Time) return ordered[0].Value;
        if (time >= ordered[^1].Time) return ordered[^1].Value;

        for (int i = 0; i < ordered.Count - 1; i++)
        {
            if (time >= ordered[i].Time && time <= ordered[i + 1].Time)
            {
                float t0 = ordered[i].Time;
                float t1 = ordered[i + 1].Time;
                float v0 = ordered[i].Value;
                float v1 = ordered[i + 1].Value;
                float factor = (time - t0) / Math.Max(0.0001f, t1 - t0);
                return v0 + (v1 - v0) * factor;
            }
        }

        return ordered[^1].Value;
    }
}

public sealed class AnimationComponent : Component
{
    public override string TypeName => "Animation";

    public string ClipName { get; set; } = "Walk_Cycle";
    public float Duration { get; set; } = 1.0f;
    public float CurrentTime { get; set; }
    public float PlaybackSpeed { get; set; } = 1.0f;
    public bool IsPlaying { get; set; }
    public bool Loop { get; set; } = true;

    public ObservableCollection<AnimationTrack> Tracks { get; } = [];

    public void AddKeyframe(string prop, float time, float val)
    {
        var track = Tracks.FirstOrDefault(t => t.PropertyName == prop);
        if (track == null)
        {
            track = new AnimationTrack { PropertyName = prop };
            Tracks.Add(track);
        }
        track.Keyframes.Add(new AnimationKeyframe(time, val));
        OnPropertyChanged(nameof(Tracks));
    }
}
