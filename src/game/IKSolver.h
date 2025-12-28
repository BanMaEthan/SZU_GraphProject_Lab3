#pragma once
#include <vector>
#include "math/MathUtils.h"

struct Joint{
    Vec3 position;
    Vec3 axis;
    float angle;
    float minAngle, maxAngle;
    float length;
};

struct IKSolver{
    std::vector<Joint> joints;
    Vec3 base{0,0,0};
    bool solveCCD(const Vec3& target, int maxIter, float eps);
    Vec3 endEffector() const;
    void computePositions();
};
