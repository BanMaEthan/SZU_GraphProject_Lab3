#include "ProceduralMesh.h"
#include <cmath>
#include <vector>
#include <algorithm>

// Helper for vector length, since it's not in MathUtils.h
static float vlen(const Vec3& v) {
    return std::sqrt(vdot(v, v));
}

// Helper: Create a rotation matrix that aligns vector 'from' to vector 'to'
// We assume 'from' is always (0,1,0) in our usage, but general case is good.
// Actually, we only use it to align (0,1,0) to 'ndir'.
static Mat4 alignVectors(Vec3 from, Vec3 to) {
    Vec3 v = vcross(from, to);
    float s = vlen(v);
    float c = vdot(from, to);
    
    if (s < 0.0001f) {
        // Vectors are parallel
        if (c > 0) return matIdentity(); // Same direction
        else {
            // Opposite direction
            // Return a scaling matrix (-1, -1, -1) is not a rotation, it's a point inversion.
            // But for just aligning vectors it might "work" if we don't care about winding order, 
            // however, it's better to rotate 180 degrees around X or Z.
            // Let's just return Identity with scale -1, -1, -1 for now as a fallback, 
            // or better, construct a 180 degree rotation.
            // Rotate 180 around X axis:
            // 1  0  0  0
            // 0 -1  0  0
            // 0  0 -1  0
            // 0  0  0  1
            Mat4 m = matIdentity();
            m[5] = -1; m[10] = -1;
            return m;
        }
    }
    
    // Construct basis:
    // Y axis is 'to' direction.
    Vec3 yAxis = vnorm(to);
    Vec3 xAxis;
    if (std::abs(yAxis.y) < 0.9f) xAxis = vcross(yAxis, Vec3{0,1,0});
    else xAxis = vcross(yAxis, Vec3{0,0,1}); // Handle gimbal lock case
    xAxis = vnorm(xAxis);
    Vec3 zAxis = vcross(xAxis, yAxis);
    
    // Construct Matrix (Column-Major)
    // Col 0: xAxis
    // Col 1: yAxis
    // Col 2: zAxis
    // Col 3: Translation (0,0,0)
    Mat4 m = matIdentity();
    
    m[0] = xAxis.x; m[4] = yAxis.x; m[8] = zAxis.x; m[12] = 0;
    m[1] = xAxis.y; m[5] = yAxis.y; m[9] = zAxis.y; m[13] = 0;
    m[2] = xAxis.z; m[6] = yAxis.z; m[10]= zAxis.z; m[14] = 0;
    m[3] = 0;       m[7] = 0;       m[11]= 0;       m[15] = 1;
    
    return m;
}

Mesh makeSphere(float r, int segU, int segV){
    Mesh m; m.positions.reserve(segU*segV); m.normals.reserve(segU*segV); m.uvs.reserve(segU*segV);
    for(int v=0; v<=segV; ++v){
        float phi = (float)v * (float)M_PI / (float)segV;
        for(int u=0; u<=segU; ++u){
            float theta = (float)u * 2.f*(float)M_PI / (float)segU;
            float x = r * std::cos(theta) * std::sin(phi);
            float y = r * std::cos(phi);
            float z = r * std::sin(theta) * std::sin(phi);
            Vec3 p{x,y,z}; m.positions.push_back(p); m.normals.push_back(vnorm(p));
            m.uvs.push_back(Vec2{ theta/(2.f*(float)M_PI), phi/(float)M_PI });
        }
    }
    for(int v=0; v<segV; ++v){
        for(int u=0; u<segU; ++u){
            int i0 = v*(segU+1) + u;
            int i1 = i0 + 1;
            int i2 = i0 + (segU+1);
            int i3 = i2 + 1;
            m.indices.insert(m.indices.end(), { (unsigned)i0,(unsigned)i2,(unsigned)i3, (unsigned)i0,(unsigned)i3,(unsigned)i1 });
        }
    }
    return m;
}

// Structure to hold line segments of the tree skeleton
struct SkeletonSegment {
    Vec3 start;
    Vec3 end;
    float radius;
};

// Recursive function to generate skeleton
// currentPos: Start point of this branch
// currentDir: Direction of this branch (normalized)
// length: Length of this branch
// radius: Radius of this branch
// depth: Recursion depth
static void generateSkeleton(std::vector<SkeletonSegment>& segments, Vec3 currentPos, Vec3 currentDir, float length, float radius, float angleRad, int depth) {
    if (depth <= 0) return;

    // Calculate end point: currentPos + currentDir * length
    Vec3 endPos = vadd(currentPos, vmul(currentDir, length));

    // Store this segment
    segments.push_back({currentPos, endPos, radius});

    // Recursion parameters
    float nextLen = length * 0.95f; // Length decay
    float nextRad = radius * 0.85f; // Radius decay
    float nextAngle = angleRad * 0.95f; // Angle decay

    // We want a 3D tree.
    // Instead of just left/right in a plane, we can generate N branches around the current direction.
    // For a binary tree in 3D, we can rotate the plane of bifurcation.
    // Or we can have more than 2 branches. Let's stick to 3 branches for a fuller 3D tree, 
    // or 2 branches but with a twist around the axis.
    
    // Let's do 3 branches distributed around the trunk.
    int numBranches = 3;
    
    // Local coordinate system
    Vec3 up = Vec3{0, 1, 0};
    Vec3 right = vcross(currentDir, up);
    if (vlen(right) < 0.001f) right = Vec3{1, 0, 0};
    right = vnorm(right);
    // forward is not needed if we use axis-angle rotation properly from a reference

    for(int i=0; i<numBranches; ++i){
        // 1. Roll rotation: distribute branches around the currentDir axis
        float rollAngle = (float)i * (2.0f * 3.14159f / (float)numBranches);
        // Add some randomness or offset to avoid perfect symmetry if desired, but let's keep it regular first.
        // To make it look more natural, we can add a spiral offset based on depth.
        rollAngle += (float)depth * 1.0f; 

        Mat4 roll = matRotateAxisAngle(currentDir, rollAngle);
        
        // 2. Pitch rotation: branch out away from the trunk
        // We rotate the 'currentDir' vector outwards.
        // First, we need a vector perpendicular to currentDir to rotate around.
        // 'right' is perpendicular. We roll 'right' vector to get the rotation axis for this branch.
        Vec3 rotAxis = transformDir(roll, right);
        
        Mat4 pitch = matRotateAxisAngle(rotAxis, nextAngle);
        
        // Combine rotations: apply pitch
        Vec3 branchDir = transformDir(pitch, currentDir);
        
        generateSkeleton(segments, endPos, vnorm(branchDir), nextLen, nextRad, nextAngle, depth - 1);
    }
}

// Function to build mesh from skeleton
static Mesh buildMeshFromSkeleton(const std::vector<SkeletonSegment>& segments) {
    Mesh m;
    int seg = 12; // Radial segments for cylinder

    for (const auto& s : segments) {
        Vec3 dir = vsub(s.end, s.start);
        float h = vlen(dir);
        if (h < 0.0001f) continue;
        
        // Normalize direction
        Vec3 ndir = vnorm(dir);

        // Create a transformation matrix that positions the cylinder at 'start'
        // and aligns its Y axis with 'dir'.
        Mat4 align = alignVectors(Vec3{0, 1, 0}, ndir);
        Mat4 trans = matTranslate(s.start);
        // Note: matMul(A, B) in MathUtils seems to compute B * A (or A is applied second?)
        // We want T * R (Rotate first, then Translate). 
        // Based on analysis: matMul(R, T) produces [R T], which is T*R.
        Mat4 tr = matMul(align, trans);

        // 1. Generate Joint Sphere at Start
        // This ensures perfect connection with parent
        {
            Mesh sphere = makeSphere(s.radius, 8, 6);
            unsigned baseIdx = (unsigned)m.positions.size();
            for(size_t i=0; i<sphere.positions.size(); ++i){
                Vec3 p = transformPos(matTranslate(s.start), sphere.positions[i]); // Sphere at start
                m.positions.push_back(p);
                m.normals.push_back(sphere.normals[i]); // Normals are already good for sphere
                m.uvs.push_back(sphere.uvs[i]);
            }
            for(unsigned idx : sphere.indices) m.indices.push_back(baseIdx + idx);
        }

        // 2. Generate Cylinder for the segment
        unsigned baseCyl = (unsigned)m.positions.size();
        float topR = s.radius * 0.85f; // Taper slightly
        
        for (int i = 0; i <= seg; ++i) {
            float theta = (float)i * 2.0f * 3.14159f / (float)seg;
            float x = std::cos(theta);
            float z = std::sin(theta);

            // Bottom ring (at local 0,0,0 -> s.start)
            Vec3 p0 = transformPos(tr, Vec3{x * s.radius, 0, z * s.radius});
            Vec3 n0 = vnorm(transformDir(tr, Vec3{x, 0, z}));
            
            // Top ring (at local 0,h,0 -> s.end)
            Vec3 p1 = transformPos(tr, Vec3{x * topR, h, z * topR});
            Vec3 n1 = n0; // Approximate normal

            m.positions.push_back(p0); m.normals.push_back(n0); m.uvs.push_back(Vec2{0, 0});
            m.positions.push_back(p1); m.normals.push_back(n1); m.uvs.push_back(Vec2{0, 1});
        }

        for (int i = 0; i < seg; ++i) {
            int i0 = baseCyl + i * 2;
            int i1 = baseCyl + i * 2 + 1;
            int i2 = baseCyl + (i + 1) * 2;
            int i3 = baseCyl + (i + 1) * 2 + 1;
            
            m.indices.push_back(i0); m.indices.push_back(i2); m.indices.push_back(i1);
            m.indices.push_back(i1); m.indices.push_back(i2); m.indices.push_back(i3);
        }
    }
    return m;
}

Mesh makeFractalTree(int depth, float len, float angleDeg, float radiusBase){
    std::vector<SkeletonSegment> skeleton;
    
    // Root segment
    Vec3 startPos = Vec3{0, 0, 0};
    Vec3 startDir = Vec3{0, 1, 0};
    float startLen = len * 1.2f;
    float startAngle = angleDeg;
    if(startAngle > 45.0f) startAngle = 45.0f;

    // skeleton.push_back({startPos, startPos + startDir * startLen, radiusBase});
    // Use vector math functions
    Vec3 endPos = vadd(startPos, vmul(startDir, startLen));
    skeleton.push_back({startPos, endPos, radiusBase});
    
    // Recursively generate branches from the top of the trunk
    // generateSkeleton(skeleton, endPos, startDir, startLen * 0.95f, radiusBase * 0.85f, startAngle * 3.14159f / 180.0f, depth);
    generateSkeleton(skeleton, endPos, startDir, startLen * 0.95f, radiusBase * 0.85f, startAngle * 3.14159f / 180.0f, depth);

    return buildMeshFromSkeleton(skeleton);
}

Mesh makeCylinder(float r, float h, int segU, int segH){
    Mesh m; float half = h*0.5f;
    for(int y=0; y<=segH; ++y){
        float t = (float)y/(float)segH; float yy = -half + h*t;
        for(int u=0; u<=segU; ++u){
            float theta = (float)u * 2.f*(float)M_PI / (float)segU;
            float x = r * std::cos(theta);
            float z = r * std::sin(theta);
            m.positions.push_back(Vec3{x,yy,z});
            m.normals.push_back(vnorm(Vec3{x,0,z}));
            m.uvs.push_back(Vec2{ (float)u/(float)segU, t });
        }
    }
    for(int y=0; y<segH; ++y){
        for(int u=0; u<segU; ++u){
            int i0 = y*(segU+1) + u;
            int i1 = i0 + 1;
            int i2 = i0 + (segU+1);
            int i3 = i2 + 1;
            m.indices.insert(m.indices.end(), { (unsigned)i0,(unsigned)i2,(unsigned)i3, (unsigned)i0,(unsigned)i3,(unsigned)i1 });
        }
    }
    return m;
}

Mesh makeCapsule(float r, float h, int segU, int segV){
    Mesh m;
    Mesh cyl = makeCylinder(r, h, segU, segV);
    m = cyl;
    Mesh sphTop = makeSphere(r, segU, segV);
    Mesh sphBot = sphTop;
    // translate spheres
    for(auto& p: sphTop.positions) p.y += h*0.5f;
    for(auto& p: sphBot.positions) p.y -= h*0.5f;
    // append
    unsigned base = (unsigned)m.positions.size();
    m.positions.insert(m.positions.end(), sphTop.positions.begin(), sphTop.positions.end());
    m.normals.insert(m.normals.end(), sphTop.normals.begin(), sphTop.normals.end());
    m.uvs.insert(m.uvs.end(), sphTop.uvs.begin(), sphTop.uvs.end());
    for(auto idx: sphTop.indices) m.indices.push_back(base + idx);

    base = (unsigned)m.positions.size();
    m.positions.insert(m.positions.end(), sphBot.positions.begin(), sphBot.positions.end());
    m.normals.insert(m.normals.end(), sphBot.normals.begin(), sphBot.normals.end());
    m.uvs.insert(m.uvs.end(), sphBot.uvs.begin(), sphBot.uvs.end());
    for(auto idx: sphBot.indices) m.indices.push_back(base + idx);
    return m;
}
