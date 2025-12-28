#pragma once
#include <vector>
#include <array>
#include <cstdint>

struct Vec3{ float x,y,z; };
struct Vec2{ float x,y; };

inline Vec3 vadd(const Vec3& a, const Vec3& b){ return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline Vec3 vsub(const Vec3& a, const Vec3& b){ return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Vec3 vmul(const Vec3& a, float s){ return {a.x*s,a.y*s,a.z*s}; }
inline float vdot(const Vec3& a, const Vec3& b){ return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec3 vcross(const Vec3& a, const Vec3& b){ return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x}; }
Vec3 vnorm(const Vec3& a);

using Mat4 = std::array<float,16>;
Mat4 matIdentity();
Mat4 matMul(const Mat4& A, const Mat4& B);
Mat4 matPerspective(float fovDeg, float aspect, float znear, float zfar);
Mat4 matLookAt(const Vec3& eye, const Vec3& center, const Vec3& up);
Vec3 transformPos(const Mat4& M, const Vec3& p);
Mat4 matTranslate(const Vec3& t);
Mat4 matRotateAxisAngle(const Vec3& axis, float angleRad);
bool intersectRaySphere(const Vec3& ro, const Vec3& rd, const Vec3& c, float r, float& t);
Vec3 transformDir(const Mat4& M, const Vec3& v);

struct Perlin2D{
    std::vector<int> p;
    explicit Perlin2D(uint32_t seed=1234);
    float noise(float x, float y) const;
};
