#include "MathUtils.h"
#include <cmath>
#include <random>
#include <algorithm>

Vec3 vnorm(const Vec3& a){
    float l = std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z);
    if(l>0) return {a.x/l,a.y/l,a.z/l};
    return {0,0,0};
}

Mat4 matIdentity(){ return {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}; }

Mat4 matMul(const Mat4& A, const Mat4& B){
    Mat4 R{};
    for(int i=0;i<4;i++) for(int j=0;j<4;j++){
        R[i*4+j] = A[i*4+0]*B[0*4+j] + A[i*4+1]*B[1*4+j] + A[i*4+2]*B[2*4+j] + A[i*4+3]*B[3*4+j];
    }
    return R;
}

Mat4 matPerspective(float fovDeg, float aspect, float znear, float zfar){
    float f = 1.f/std::tan(fovDeg*(float)M_PI/360.f);
    Mat4 r{}; r[0]=f/aspect; r[5]=f; r[10]=(zfar+znear)/(znear-zfar); r[11]=-1; r[14]=(2*zfar*znear)/(znear-zfar); return r;
}

Mat4 matLookAt(const Vec3& eye, const Vec3& center, const Vec3& up){
    Vec3 f = vnorm(vsub(center, eye));
    Vec3 s = vnorm(vcross(f, up));
    Vec3 u = vcross(s, f);
    Mat4 m = { s.x, u.x, -f.x, 0, s.y, u.y, -f.y, 0, s.z, u.z, -f.z, 0, 0,0,0,1 };
    Mat4 t = {1,0,0,0, 0,1,0,0, 0,0,1,0, -eye.x, -eye.y, -eye.z, 1};
    return matMul(m,t);
}

Vec3 transformPos(const Mat4& M, const Vec3& p){
    float x = M[0]*p.x + M[4]*p.y + M[8]*p.z + M[12];
    float y = M[1]*p.x + M[5]*p.y + M[9]*p.z + M[13];
    float z = M[2]*p.x + M[6]*p.y + M[10]*p.z + M[14];
    float w = M[3]*p.x + M[7]*p.y + M[11]*p.z + M[15];
    if(w!=0){ x/=w; y/=w; z/=w; }
    return {x,y,z};
}

Vec3 transformDir(const Mat4& M, const Vec3& v){
    float x = M[0]*v.x + M[4]*v.y + M[8]*v.z;
    float y = M[1]*v.x + M[5]*v.y + M[9]*v.z;
    float z = M[2]*v.x + M[6]*v.y + M[10]*v.z;
    return {x,y,z};
}

Mat4 matTranslate(const Vec3& t){
    Mat4 r = matIdentity();
    r[12] = t.x; r[13] = t.y; r[14] = t.z; return r;
}

Mat4 matRotateAxisAngle(const Vec3& axis, float a){
    Vec3 n = vnorm(axis);
    float c = std::cos(a), s = std::sin(a), ic = 1.f - c;
    Mat4 r = matIdentity();
    r[0] = c + n.x*n.x*ic;
    r[1] = n.x*n.y*ic + n.z*s;
    r[2] = n.x*n.z*ic - n.y*s;
    r[4] = n.y*n.x*ic - n.z*s;
    r[5] = c + n.y*n.y*ic;
    r[6] = n.y*n.z*ic + n.x*s;
    r[8] = n.z*n.x*ic + n.y*s;
    r[9] = n.z*n.y*ic - n.x*s;
    r[10]= c + n.z*n.z*ic;
    return r;
}

static float fade(float t){ return t*t*t*(t*(t*6-15)+10); }
static float lerp(float a, float b, float t){ return a + t*(b-a); }
static float grad(int h, float x, float y){
    int hh = h & 3;
    switch(hh){
        case 0: return  x + y;
        case 1: return -x + y;
        case 2: return  x - y;
        default: return -x - y;
    }
}

Perlin2D::Perlin2D(uint32_t seed){
    p.resize(512);
    std::vector<int> perm(256);
    for(int i=0;i<256;i++) perm[i]=i;
    std::mt19937 rng(seed);
    std::shuffle(perm.begin(), perm.end(), rng);
    for(int i=0;i<256;i++){ p[i]=perm[i]; p[i+256]=perm[i]; }
}

float Perlin2D::noise(float x, float y) const{
    int X = (int)std::floor(x) & 255;
    int Y = (int)std::floor(y) & 255;
    float xf = x - std::floor(x);
    float yf = y - std::floor(y);
    float u = fade(xf);
    float v = fade(yf);
    int aa = p[p[X] + Y];
    int ab = p[p[X] + Y + 1];
    int ba = p[p[X + 1] + Y];
    int bb = p[p[X + 1] + Y + 1];
    float x1 = lerp(grad(aa, xf, yf), grad(ba, xf-1, yf), u);
    float x2 = lerp(grad(ab, xf, yf-1), grad(bb, xf-1, yf-1), u);
    return (lerp(x1, x2, v) + 1.f) * 0.5f;
}

bool intersectRaySphere(const Vec3& ro, const Vec3& rd, const Vec3& c, float r, float& t){
    Vec3 oc = vsub(ro, c);
    float b = vdot(oc, rd);
    float c2 = vdot(oc, oc) - r*r;
    float disc = b*b - c2;
    if(disc < 0) return false;
    float s = std::sqrt(disc);
    float t0 = -b - s;
    float t1 = -b + s;
    t = (t0>0)? t0 : t1;
    return t>0;
}
