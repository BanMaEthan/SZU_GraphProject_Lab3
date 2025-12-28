#ifndef GLAD_GL_H_
#define GLAD_GL_H_
typedef void (*GLADloadfunc)(void);
#ifdef __cplusplus
extern "C" {
#endif
int gladLoadGL(GLADloadfunc load);
#ifdef __cplusplus
}
#endif
#endif

