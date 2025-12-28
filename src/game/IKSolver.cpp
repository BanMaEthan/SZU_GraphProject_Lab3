#include "IKSolver.h"
#include <cmath>

Vec3 IKSolver::endEffector() const{
    Mat4 M = matTranslate(base);
    Vec3 p = base;
    for(const auto& j: joints){
        M = matMul(M, matRotateAxisAngle(j.axis, j.angle));
        p = transformPos(M, Vec3{0,0, j.length});
        M = matMul(M, matTranslate(Vec3{0,0, j.length}));
    }
    return p;
}

bool IKSolver::solveCCD(const Vec3& target, int maxIter, float eps){
    for(int it=0; it<maxIter; ++it){
        // compute current end effector position
        Vec3 cur = endEffector();
        Vec3 err = vsub(target, cur);
        if(std::sqrt(vdot(err,err)) < eps) return true;
        // iterate joints from end to start
        for(int i=(int)joints.size()-1; i>=0; --i){
            // simplistic: rotate around joint axis to reduce angle between vectors
            Vec3 toEnd = vsub(cur, joints[i].position);
            Vec3 toTgt = vsub(target, joints[i].position);
            toEnd = vnorm(toEnd); toTgt = vnorm(toTgt);
            float cosang = vdot(toEnd, toTgt);
            cosang = std::fmax(-1.f, std::fmin(1.f, cosang));
            float ang = std::acos(cosang);
            // apply small step toward target
            float step = ang * 0.5f;
            joints[i].angle = std::fmax(joints[i].minAngle, std::fmin(joints[i].maxAngle, joints[i].angle + step));
            cur = endEffector();
        }
    }
    return false;
}

void IKSolver::computePositions(){
    Mat4 M = matTranslate(base);
    Vec3 acc = base;
    for(auto& j: joints){
        j.position = acc;
        M = matMul(M, matRotateAxisAngle(j.axis, j.angle));
        acc = transformPos(M, Vec3{0,0,j.length});
    }
}
