using System.Numerics;

namespace GameEngine.Editor.Services;

public static class InverseKinematicsSolver
{
    public static bool SolveTwoBoneIk(
        Vector3 rootPosition,
        Vector3 middlePosition,
        Vector3 endPosition,
        Vector3 targetPosition,
        Vector3 poleVector,
        float upperLength,
        float lowerLength,
        out Vector3 solvedMiddlePosition,
        out Vector3 solvedEndPosition)
    {
        solvedMiddlePosition = middlePosition;
        solvedEndPosition = endPosition;

        Vector3 rootToTarget = targetPosition - rootPosition;
        float targetDistance = rootToTarget.Length();
        float totalLength = upperLength + lowerLength;

        if (targetDistance < 0.0001f) return false;

        float clampedDistance = MathF.Min(targetDistance, totalLength - 0.001f);
        clampedDistance = MathF.Max(clampedDistance, MathF.Abs(upperLength - lowerLength) + 0.001f);

        Vector3 targetDirection = Vector3.Normalize(rootToTarget);

        float cosineAngleUpper = ((clampedDistance * clampedDistance) + (upperLength * upperLength) - (lowerLength * lowerLength))
            / (2.0f * clampedDistance * upperLength);
        cosineAngleUpper = Math.Clamp(cosineAngleUpper, -1.0f, 1.0f);
        float angleUpperRadians = MathF.Acos(cosineAngleUpper);

        Vector3 rootToPole = poleVector - rootPosition;
        Vector3 bendNormal = Vector3.Cross(targetDirection, rootToPole);
        if (bendNormal.LengthSquared() < 0.0001f)
        {
            bendNormal = Vector3.Cross(targetDirection, Vector3.UnitY);
            if (bendNormal.LengthSquared() < 0.0001f)
            {
                bendNormal = Vector3.Cross(targetDirection, Vector3.UnitZ);
            }
        }
        bendNormal = Vector3.Normalize(bendNormal);

        Vector3 limbBendDirection = Vector3.Cross(bendNormal, targetDirection);
        limbBendDirection = Vector3.Normalize(limbBendDirection);

        solvedMiddlePosition = rootPosition
            + (targetDirection * (upperLength * MathF.Cos(angleUpperRadians)))
            + (limbBendDirection * (upperLength * MathF.Sin(angleUpperRadians)));

        solvedEndPosition = rootPosition + (targetDirection * clampedDistance);
        return true;
    }

    public static bool SolveFabrik(
        List<Vector3> jointPositions,
        List<float> boneLengths,
        Vector3 targetPosition,
        int maximumIterations,
        float toleranceDistance)
    {
        if (jointPositions.Count < 2 || boneLengths.Count != jointPositions.Count - 1)
        {
            return false;
        }

        Vector3 rootOrigin = jointPositions[0];
        float totalChainLength = 0.0f;
        foreach (float length in boneLengths)
        {
            totalChainLength += length;
        }

        float distanceToTarget = Vector3.Distance(rootOrigin, targetPosition);
        if (distanceToTarget >= totalChainLength)
        {
            Vector3 directionToTarget = Vector3.Normalize(targetPosition - rootOrigin);
            for (int index = 0; index < boneLengths.Count; index++)
            {
                jointPositions[index + 1] = jointPositions[index] + (directionToTarget * boneLengths[index]);
            }
            return true;
        }

        for (int iteration = 0; iteration < maximumIterations; iteration++)
        {
            jointPositions[^1] = targetPosition;
            for (int jointIndex = jointPositions.Count - 2; jointIndex >= 0; jointIndex--)
            {
                Vector3 direction = Vector3.Normalize(jointPositions[jointIndex] - jointPositions[jointIndex + 1]);
                jointPositions[jointIndex] = jointPositions[jointIndex + 1] + (direction * boneLengths[jointIndex]);
            }

            jointPositions[0] = rootOrigin;
            for (int jointIndex = 0; jointIndex < jointPositions.Count - 1; jointIndex++)
            {
                Vector3 direction = Vector3.Normalize(jointPositions[jointIndex + 1] - jointPositions[jointIndex]);
                jointPositions[jointIndex + 1] = jointPositions[jointIndex] + (direction * boneLengths[jointIndex]);
            }

            float currentError = Vector3.Distance(jointPositions[^1], targetPosition);
            if (currentError <= toleranceDistance)
            {
                break;
            }
        }

        return true;
    }

    public static Vector3 SolveLookAt(
        Vector3 currentPosition,
        Vector3 forwardDirection,
        Vector3 targetPosition,
        float maximumAngleDegrees)
    {
        Vector3 targetVector = targetPosition - currentPosition;
        if (targetVector.LengthSquared() < 0.0001f) return forwardDirection;

        Vector3 desiredDirection = Vector3.Normalize(targetVector);
        Vector3 baseForward = Vector3.Normalize(forwardDirection);

        float dotProduct = Math.Clamp(Vector3.Dot(baseForward, desiredDirection), -1.0f, 1.0f);
        float angleRadians = MathF.Acos(dotProduct);
        float maximumAngleRadians = maximumAngleDegrees * (MathF.PI / 180.0f);

        if (angleRadians <= maximumAngleRadians)
        {
            return desiredDirection;
        }

        float interpolationFactor = maximumAngleRadians / MathF.Max(0.0001f, angleRadians);
        return Vector3.Normalize(Vector3.Lerp(baseForward, desiredDirection, interpolationFactor));
    }

    public static Vector3 SolveGroundAlignment(
        Vector3 footPosition,
        float downwardRayDistance,
        float groundHeightLevel,
        float groundFootOffset)
    {
        float targetY = groundHeightLevel + groundFootOffset;
        if (MathF.Abs(footPosition.Y - targetY) <= downwardRayDistance)
        {
            return new Vector3(footPosition.X, targetY, footPosition.Z);
        }
        return footPosition;
    }
}
