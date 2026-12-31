#pragma once
#include <stddef.h>
#include <stdint.h>
enum {VKA_BC_NONE=0,VKA_BC1_RGB=1,VKA_BC1_RGBA=2,VKA_BC2=3,VKA_BC3=4};
extern "C" void vka_bc_transcode_astc_rows(uint8_t kind,const uint8_t *src,size_t pitch,uint8_t *dst,uint32_t width,uint32_t height,uint32_t y0,uint32_t y1);
