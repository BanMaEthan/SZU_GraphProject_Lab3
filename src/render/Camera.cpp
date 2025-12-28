#include "Camera.h"
#include <cmath>

static void normalize(float v[3]){
    float len = std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
    if(len>0){ v[0]/=len; v[1]/=len; v[2]/=len; }
}

void cameraForwardRight(const Camera& c, float outForward[3], float outRight[3]){
    float radYaw = c.yaw * (float)M_PI/180.f;
    float radPitch = c.pitch * (float)M_PI/180.f;
    outForward[0] = std::cos(radYaw)*std::cos(radPitch);
    outForward[1] = std::sin(radPitch);
    outForward[2] = std::sin(radYaw)*std::cos(radPitch);
    normalize(outForward);
    float up[3] = {0.f,1.f,0.f};
    outRight[0] = up[1]*outForward[2] - up[2]*outForward[1];
    outRight[1] = up[2]*outForward[0] - up[0]*outForward[2];
    outRight[2] = up[0]*outForward[1] - up[1]*outForward[0];
    normalize(outRight);
}

std::array<float,16> lookAt(const float eye[3], const float center[3], const float up[3]){
    float f[3] = { center[0]-eye[0], center[1]-eye[1], center[2]-eye[2] };
    normalize(f);
    float u[3] = { up[0], up[1], up[2] };
    normalize(u);
    float s[3] = { f[1]*u[2] - f[2]*u[1], f[2]*u[0] - f[0]*u[2], f[0]*u[1] - f[1]*u[0] };
    normalize(s);
    u[0] = s[1]*f[2] - s[2]*f[1];
    u[1] = s[2]*f[0] - s[0]*f[2];
    u[2] = s[0]*f[1] - s[1]*f[0];
    std::array<float,16> m = {
        s[0], u[0], -f[0], 0,
        s[1], u[1], -f[1], 0,
        s[2], u[2], -f[2], 0,
        0,    0,     0,    1
    };
    std::array<float,16> t = {
        1,0,0,0,
        0,1,0,0,
        0,0,1,0,
        -eye[0], -eye[1], -eye[2], 1
    };
    std::array<float,16> r;
    for(int i=0;i<4;i++) for(int j=0;j<4;j++){
        r[i*4+j] = m[i*4+0]*t[0*4+j] + m[i*4+1]*t[1*4+j] + m[i*4+2]*t[2*4+j] + m[i*4+3]*t[3*4+j];
    }
    return r;
}

std::array<float,16> perspective(float fovDeg, float aspect, float znear, float zfar){
    float f = 1.f / std::tan(fovDeg*(float)M_PI/360.f);
    std::array<float,16> r = {0};
    r[0] = f/aspect; r[5] = f;
    r[10] = (zfar+znear)/(znear-zfar);
    r[11] = -1.f;
    r[14] = (2*zfar*znear)/(znear-zfar);
    return r;
}

std::array<float,16> Camera::view() const{
    float forward[3], right[3];
    cameraForwardRight(*this, forward, right);
    float center[3] = { pos[0]+forward[0], pos[1]+forward[1], pos[2]+forward[2] };
    float up[3] = {0.f,1.f,0.f};
    return lookAt(pos, center, up);
}

std::array<float,16> Camera::proj(float aspect) const{ return perspective(fov, aspect, 0.1f, 100.f); }

