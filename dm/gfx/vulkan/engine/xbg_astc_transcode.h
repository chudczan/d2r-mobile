#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>

// Content policy lives with the encoder; all mip blocks must qualify.
inline unsigned xbg_astc_kind(uint32_t f){return f>=0x41 && f<=0x48?((f-0x41)&3)+1:0;}
inline VkFormat xbg_astc_format(uint32_t f){return f>=0x45 && f<=0x48?VK_FORMAT_ASTC_4x4_SRGB_BLOCK:VK_FORMAT_ASTC_4x4_UNORM_BLOCK;}
extern "C" bool vka_bc_astc_block_safe(uint8_t kind,const uint8_t *block);
inline bool xbg_astc_block_safe(unsigned kind,const uint8_t *block){return vka_bc_astc_block_safe(uint8_t(kind),block);}

// Previous policy, retained only to count the live images newly admitted.
inline bool xbg_astc_block_legacy_safe(unsigned kind,const uint8_t *b){
    if(kind==1 || kind==2){unsigned c0=b[0]|unsigned(b[1])<<8,c1=b[2]|unsigned(b[3])<<8;if(c0>c1)return true;unsigned first=b[4]&3;for(unsigned i=0;i<16;i++)if(((b[4+i/4]>>(2*(i%4)))&3)!=first)return false;return true;}
    if(kind==3){unsigned first=b[0]&15;for(unsigned i=0;i<16;i++)if(((b[i/2]>>(4*(i%2)))&15)!=first)return false;return true;}
    if(kind==4){unsigned a[8]={b[0],b[1]},first=0;uint64_t bits=0;for(unsigned i=0;i<6;i++)bits|=uint64_t(b[2+i])<<(i*8);
        if(a[0]>a[1])for(unsigned i=2;i<8;i++)a[i]=((8-i)*a[0]+(i-1)*a[1])/7;
        else{for(unsigned i=2;i<6;i++)a[i]=((6-i)*a[0]+(i-1)*a[1])/5;a[6]=0;a[7]=255;}
        first=a[bits&7];for(unsigned i=1;i<16;i++)if(a[(bits>>(i*3))&7]!=first)return false;return true;}
    return false;
}
