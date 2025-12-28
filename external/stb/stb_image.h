//
// stb_image - v2.28 - public domain image loader
//
#ifndef STB_IMAGE_H
#define STB_IMAGE_H

#ifdef __cplusplus
extern "C" {
#endif

#ifndef STBI_NO_STDIO
#include <stdio.h>
#endif

typedef unsigned char stbi_uc;
typedef unsigned short stbi_us;

#ifndef STBI_EXTERN
#define STBI_EXTERN extern
#endif

STBI_EXTERN int      stbi_info_from_memory(stbi_uc const *buffer, int len, int *x, int *y, int *comp);
STBI_EXTERN int      stbi_info_from_file(FILE *f, int *x, int *y, int *comp);
STBI_EXTERN int      stbi_is_16_bit_from_memory(stbi_uc const *buffer, int len);
STBI_EXTERN int      stbi_is_16_bit_from_file(FILE *f);

STBI_EXTERN stbi_uc *stbi_load_from_memory(stbi_uc const *buffer, int len, int *x, int *y, int *comp, int req_comp);
STBI_EXTERN stbi_uc *stbi_load_from_file(const char *filename, int *x, int *y, int *comp, int req_comp);
STBI_EXTERN stbi_us *stbi_load_16_from_memory(stbi_uc const *buffer, int len, int *x, int *y, int *comp, int req_comp);
STBI_EXTERN stbi_us *stbi_load_16_from_file(const char *filename, int *x, int *y, int *comp, int req_comp);

STBI_EXTERN void     stbi_image_free(void *retval_from_stbi_load);
STBI_EXTERN void     stbi_set_flip_vertically_on_load(int flag_true_if_should_flip);

#ifdef __cplusplus
}
#endif

#endif

