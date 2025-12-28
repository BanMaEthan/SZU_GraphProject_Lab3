#pragma once
#include <vector>
#include "math/MathUtils.h"

struct Mesh {
    std::vector<Vec3> positions;
    std::vector<Vec3> normals;
    std::vector<Vec2> uvs;
    std::vector<unsigned> indices;
};

Mesh makeSphere(float r, int segU, int segV);
Mesh makeCylinder(float r, float h, int segU, int segH);
Mesh makeCapsule(float r, float h, int segU, int segV);
Mesh makeFractalTree(int depth, float len, float angleDeg, float radiusBase);

