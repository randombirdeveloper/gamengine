using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Runtime.CompilerServices;

namespace GameEngine.Editor.Models;

public sealed class IkJointNode
{
    public string JointName { get; set; } = "Joint";
    public float PositionX { get; set; }
    public float PositionY { get; set; }
    public float PositionZ { get; set; }
    public float Length { get; set; } = 1.0f;
    public float MinAngleDegrees { get; set; } = -180.0f;
    public float MaxAngleDegrees { get; set; } = 180.0f;

    public IkJointNode(string jointName = "Joint", float length = 1.0f)
    {
        JointName = jointName;
        Length = length;
    }
}

public sealed class InverseKinematicsComponent : Component
{
    private string _solverType = "TwoBone";
    private string _targetEntityName = "IK_Target";
    private float _targetPositionX = 0.0f;
    private float _targetPositionY = 0.0f;
    private float _targetPositionZ = 0.0f;
    private string _poleVectorEntityName = "IK_Pole";
    private float _poleVectorX = 0.0f;
    private float _poleVectorY = 1.0f;
    private float _poleVectorZ = 0.0f;
    private float _weight = 1.0f;
    private int _chainLength = 2;
    private int _maxIterations = 15;
    private float _tolerance = 0.001f;
    private bool _enableGroundAlignment = true;
    private float _groundOffset = 0.05f;

    public override string TypeName => "InverseKinematics";

    public string SolverType
    {
        get => _solverType;
        set { if (_solverType != value) { _solverType = value; OnPropertyChanged(); } }
    }

    public string TargetEntityName
    {
        get => _targetEntityName;
        set { if (_targetEntityName != value) { _targetEntityName = value; OnPropertyChanged(); } }
    }

    public float TargetPositionX
    {
        get => _targetPositionX;
        set { if (_targetPositionX != value) { _targetPositionX = value; OnPropertyChanged(); } }
    }

    public float TargetPositionY
    {
        get => _targetPositionY;
        set { if (_targetPositionY != value) { _targetPositionY = value; OnPropertyChanged(); } }
    }

    public float TargetPositionZ
    {
        get => _targetPositionZ;
        set { if (_targetPositionZ != value) { _targetPositionZ = value; OnPropertyChanged(); } }
    }

    public string PoleVectorEntityName
    {
        get => _poleVectorEntityName;
        set { if (_poleVectorEntityName != value) { _poleVectorEntityName = value; OnPropertyChanged(); } }
    }

    public float PoleVectorX
    {
        get => _poleVectorX;
        set { if (_poleVectorX != value) { _poleVectorX = value; OnPropertyChanged(); } }
    }

    public float PoleVectorY
    {
        get => _poleVectorY;
        set { if (_poleVectorY != value) { _poleVectorY = value; OnPropertyChanged(); } }
    }

    public float PoleVectorZ
    {
        get => _poleVectorZ;
        set { if (_poleVectorZ != value) { _poleVectorZ = value; OnPropertyChanged(); } }
    }

    public float Weight
    {
        get => _weight;
        set { if (_weight != value) { _weight = value; OnPropertyChanged(); } }
    }

    public int ChainLength
    {
        get => _chainLength;
        set { if (_chainLength != value) { _chainLength = value; OnPropertyChanged(); } }
    }

    public int MaxIterations
    {
        get => _maxIterations;
        set { if (_maxIterations != value) { _maxIterations = value; OnPropertyChanged(); } }
    }

    public float Tolerance
    {
        get => _tolerance;
        set { if (_tolerance != value) { _tolerance = value; OnPropertyChanged(); } }
    }

    public bool EnableGroundAlignment
    {
        get => _enableGroundAlignment;
        set { if (_enableGroundAlignment != value) { _enableGroundAlignment = value; OnPropertyChanged(); } }
    }

    public float GroundOffset
    {
        get => _groundOffset;
        set { if (_groundOffset != value) { _groundOffset = value; OnPropertyChanged(); } }
    }

    public ObservableCollection<IkJointNode> Joints { get; } = [];
}
