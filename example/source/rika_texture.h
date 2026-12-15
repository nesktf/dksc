#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

const uint8_t* rika_texture_pixels(void);
unsigned rika_texture_width(void);
unsigned rika_texture_height(void);

#ifdef __cplusplus
}
#endif
