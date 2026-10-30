namespace GameEngine.Editor.Models;

public struct RuntimeParticle
{
    public float X;
    public float Y;
    public float Vx;
    public float Vy;
    public float Life;
    public float MaxLife;
    public float Size;
}

public sealed class ParticleComponent : Component
{
    public override string TypeName => "ParticleSystem";

    public float EmissionRate { get; set; } = 25.0f;
    public float Lifetime { get; set; } = 1.5f;
    public float InitialSpeed { get; set; } = 60.0f;
    public float GravityModifier { get; set; } = -20.0f;
    public float StartSize { get; set; } = 8.0f;
    public float EndSize { get; set; } = 2.0f;
    public string StartColorHex { get; set; } = "#FF8C00";
    public string EndColorHex { get; set; } = "#DC2626";
    public bool IsEmitting { get; set; } = true;
    public int MaxParticles { get; set; } = 100;

    public List<RuntimeParticle> Particles { get; } = [];

    public void StepSimulation(float dt)
    {
        for (int i = Particles.Count - 1; i >= 0; i--)
        {
            var p = Particles[i];
            p.Life -= dt;
            if (p.Life <= 0.0f)
            {
                Particles.RemoveAt(i);
                continue;
            }
            p.X += p.Vx * dt;
            p.Y += p.Vy * dt;
            p.Vy += GravityModifier * dt;
            float lifeNorm = p.Life / p.MaxLife;
            p.Size = EndSize + (StartSize - EndSize) * lifeNorm;
            Particles[i] = p;
        }

        if (IsEmitting && Particles.Count < MaxParticles)
        {
            int toSpawn = Math.Max(1, (int)(EmissionRate * dt));
            for (int k = 0; k < toSpawn && Particles.Count < MaxParticles; k++)
            {
                float angle = (float)(Random.Shared.NextDouble() * Math.PI * 2.0);
                float speed = InitialSpeed * (0.8f + (float)Random.Shared.NextDouble() * 0.4f);
                Particles.Add(new RuntimeParticle
                {
                    X = 0.0f,
                    Y = 0.0f,
                    Vx = MathF.Cos(angle) * speed,
                    Vy = MathF.Sin(angle) * speed,
                    Life = Lifetime,
                    MaxLife = Lifetime,
                    Size = StartSize
                });
            }
        }
    }
}
