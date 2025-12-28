#ifndef __ANGEL_H__
#define __ANGEL_H__

#include <cmath>
#include <iostream>

#ifndef M_PI
#  define M_PI  3.14159265358979323846
#endif

#define GL_SILENCE_DEPRECATION

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define BUFFER_OFFSET( offset )   ((GLvoid*) (offset))

namespace Angel {
GLuint InitShader( const char* vertexShaderFile,
                   const char* fragmentShaderFile );

const GLfloat  DivideByZeroTolerance = GLfloat(1.0e-07);
const GLfloat  DegreesToRadians = M_PI / 180.0;
}

#include "CheckError.h"

using namespace Angel;

#endif // __ANGEL_H__