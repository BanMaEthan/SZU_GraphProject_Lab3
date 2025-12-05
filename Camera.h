#ifndef _CAMERA_H_
#define _CAMERA_H_

#include "Angel.h"

class Camera
{
public:
    Camera();
    ~Camera();

    glm::mat4 getViewMatrix();
    glm::mat4 getProjectionMatrix( bool isOrtho );

    glm::mat4 lookAt(const glm::vec4& eye, const glm::vec4& at, const glm::vec4& up);

    glm::mat4 ortho(const GLfloat left, const GLfloat right,
        const GLfloat bottom, const GLfloat top,
        const GLfloat zNear, const GLfloat zFar);

    glm::mat4 perspective(const GLfloat fov, const GLfloat aspect,
        const GLfloat zNear, const GLfloat zFar);

    glm::mat4 frustum(const GLfloat left, const GLfloat right,
        const GLfloat bottom, const GLfloat top,
        const GLfloat zNear, const GLfloat zFar);

    void updateCamera();
    void keyboard(int key, int action, int mode);
    void translate(const glm::vec3& d);

    glm::mat4 viewMatrix;
    glm::mat4 projMatrix;

    float radius = 4.0;
    float rotateAngle = 0.0;
    float upAngle = 0.0;
    glm::vec4 eye;
    glm::vec4 at;
    glm::vec4 up;

    float zNear = 0.1;
    float zFar = 100.0;
    float fov = 45.0;
    float aspect = 1.0;
    float scale = 1.5;

    glm::vec3 offset = glm::vec3(0.0f);
};

#endif