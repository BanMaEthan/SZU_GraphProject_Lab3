#include <dlfcn.h>
#ifdef __APPLE__
#include <OpenGL/gl3.h>
#else
#include <GL/gl.h>
#endif
typedef void (*GLADloadfunc)(void);
int gladLoadGL(GLADloadfunc load){ return 1; }

