#include <vulkan/vulkan.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include "bc_astc_gpu_helper.h"
#include "vka_bc_decode.h"
#include "xbg_astc_transcode.h"
#include <cmath>
#define BCDEC_IMPLEMENTATION
#include "third_party/bcdec/bcdec.h"
#define CHECK(x) do{VkResult e=(x);if(e){fprintf(stderr,"Vulkan error %d line %d\n",int(e),__LINE__);return 1;}}while(0)
VkDevice dev;VkPhysicalDevice gpu;VkPhysicalDeviceMemoryProperties mem;
uint32_t mt(uint32_t bits,VkMemoryPropertyFlags flags){for(uint32_t i=0;i<mem.memoryTypeCount;i++)if((bits>>i&1)&&(mem.memoryTypes[i].propertyFlags&flags)==flags)return i;abort();}
struct Im{VkImage image;VkDeviceMemory memory;};
Im make_image(uint32_t w,uint32_t h,VkFormat format,VkImageUsageFlags usage){Im v{};VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};ci.imageType=VK_IMAGE_TYPE_2D;ci.extent={w,h,1};ci.mipLevels=ci.arrayLayers=1;ci.samples=VK_SAMPLE_COUNT_1_BIT;ci.format=format;ci.tiling=VK_IMAGE_TILING_OPTIMAL;ci.usage=usage;ci.sharingMode=VK_SHARING_MODE_EXCLUSIVE;assert(vkCreateImage(dev,&ci,nullptr,&v.image)==0);VkMemoryRequirements mr;vkGetImageMemoryRequirements(dev,v.image,&mr);VkMemoryAllocateInfo a{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};a.allocationSize=mr.size;a.memoryTypeIndex=mt(mr.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);assert(vkAllocateMemory(dev,&a,nullptr,&v.memory)==0);assert(vkBindImageMemory(dev,v.image,v.memory,0)==0);return v;}
struct Buf{VkBuffer buffer;VkDeviceMemory memory;unsigned char*data;};
Buf make_buffer(VkDeviceSize bytes){Buf b{};VkBufferCreateInfo c{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};c.size=bytes;c.usage=VK_BUFFER_USAGE_TRANSFER_SRC_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT;c.sharingMode=VK_SHARING_MODE_EXCLUSIVE;assert(vkCreateBuffer(dev,&c,nullptr,&b.buffer)==0);VkMemoryRequirements r;vkGetBufferMemoryRequirements(dev,b.buffer,&r);VkMemoryAllocateInfo a{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};a.allocationSize=r.size;a.memoryTypeIndex=mt(r.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);assert(vkAllocateMemory(dev,&a,nullptr,&b.memory)==0);assert(vkBindBufferMemory(dev,b.buffer,b.memory,0)==0);assert(vkMapMemory(dev,b.memory,0,VK_WHOLE_SIZE,0,reinterpret_cast<void**>(&b.data))==0);return b;}
void barrier(VkCommandBuffer cmd,VkImage image,VkImageLayout old,VkImageLayout next){VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};b.image=image;b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;b.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};b.oldLayout=old;b.newLayout=next;b.srcAccessMask=old==VK_IMAGE_LAYOUT_UNDEFINED?0:VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;b.dstAccessMask=VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,0,nullptr,0,nullptr,1,&b);}
int main(){
 uint8_t gate[16]{};
 assert(xbg_astc_block_safe(1,gate));gate[4]=1;assert(xbg_astc_block_safe(1,gate));
 memset(gate,0,16);assert(xbg_astc_block_safe(3,gate));gate[0]=1;assert(!xbg_astc_block_safe(3,gate));
 memset(gate,0,16);gate[0]=255;assert(xbg_astc_block_safe(4,gate));gate[2]=1;assert(xbg_astc_block_safe(4,gate));
 for(unsigned i=0;i<8;i++)gate[i]=uint8_t(2*i+((2*i+1)<<4));assert(!xbg_astc_block_safe(3,gate));
 memset(gate,0,16);gate[0]=255;{uint64_t codes=0;for(unsigned i=0;i<16;i++)codes|=uint64_t(i%8)<<(3*i);for(unsigned i=0;i<6;i++)gate[2+i]=codes>>(8*i);}assert(!xbg_astc_block_safe(4,gate));


 VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO};ai.apiVersion=VK_API_VERSION_1_1;VkInstanceCreateInfo ic{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};ic.pApplicationInfo=&ai;VkInstance inst;CHECK(vkCreateInstance(&ic,nullptr,&inst));uint32_t n=1;CHECK(vkEnumeratePhysicalDevices(inst,&n,&gpu));vkGetPhysicalDeviceMemoryProperties(gpu,&mem);vkGetPhysicalDeviceQueueFamilyProperties(gpu,&n,nullptr);std::vector<VkQueueFamilyProperties> qs(n);vkGetPhysicalDeviceQueueFamilyProperties(gpu,&n,qs.data());uint32_t family=0;while(!(qs[family].queueFlags&VK_QUEUE_GRAPHICS_BIT))++family;float priority=1;VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};q.queueFamilyIndex=family;q.queueCount=1;q.pQueuePriorities=&priority;VkPhysicalDeviceFeatures features{};features.textureCompressionASTC_LDR=VK_TRUE;VkDeviceCreateInfo dc{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};dc.pEnabledFeatures=&features;dc.queueCreateInfoCount=1;dc.pQueueCreateInfos=&q;CHECK(vkCreateDevice(gpu,&dc,nullptr,&dev));VkQueue queue;vkGetDeviceQueue(dev,family,0,&queue);
 VkCommandPoolCreateInfo pc{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};pc.queueFamilyIndex=family;pc.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;VkCommandPool pool;CHECK(vkCreateCommandPool(dev,&pc,nullptr,&pool));VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};ca.commandPool=pool;ca.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;ca.commandBufferCount=1;VkCommandBuffer cmd;CHECK(vkAllocateCommandBuffers(dev,&ca,&cmd));

 const uint32_t W=256,H=256,BW=W/4,BH=H/4;auto upload=make_buffer(BW*BH*16);auto rb=make_buffer(W*H*4);uint32_t rng=0x5a3187c2;
 for(unsigned variant=0;variant<5;variant++)for(unsigned srgb=0;srgb<2;srgb++)for(unsigned kind=1;kind<=4;kind++){
  const unsigned bpb=kind<=2?8:16;std::vector<uint8_t> bc(BW*BH*bpb),ref(W*H*4),astc(BW*BH*16);
  auto random_byte=[&](){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return uint8_t(rng);};
  unsigned attempts=0;
  for(unsigned block=0;block<BW*BH;block++){
   auto b=bc.data()+block*bpb;
   unsigned trial=0;do{
    ++attempts;++trial;for(unsigned i=0;i<bpb;i++)b[i]=random_byte();
    if(kind<=2){unsigned c0=b[0]|unsigned(b[1])<<8,c1=b[2]|unsigned(b[3])<<8;
     if(variant==0){if(c0<=c1){b[0]=255;b[1]=255;b[2]=0;b[3]=0;}}
     else{if(c0>c1){std::swap(b[0],b[2]);std::swap(b[1],b[3]);}
      if(variant==1){for(unsigned i=0;i<4;i++){uint8_t v=0;for(unsigned j=0;j<4;j++)v|=(random_byte()%3)<<(2*j);b[4+i]=v;}}
      if(variant==4){if((block&1) || kind==2){b[0]=b[1]=0;}else{unsigned c=random_byte()%32;b[0]=uint8_t(c|(c<<6));b[1]=uint8_t((c<<3)|(c>>2));}}
      if(variant==3){unsigned colour=block%3;for(unsigned i=0;i<4;i++){uint8_t v=0;for(unsigned j=0;j<4;j++)v|=((random_byte()&1)?3:colour)<<(2*j);b[4+i]=v;}}
     }
    }else if(variant==0){if(kind==3){uint8_t a=b[0]&15;memset(b,a|(a<<4),8);}else{b[0]=255;memset(b+2,0,6);}}
    else if(kind==3){unsigned lo=variant==2?(random_byte()&15):0,hi=variant==2?(random_byte()&15):15;for(unsigned i=0;i<8;i++){unsigned x=random_byte();b[i]=((x&1)?hi:lo)|(((x&2)?hi:lo)<<4);}}
    else{if(variant==2){uint64_t bits=0;for(unsigned i=0;i<16;i++)bits|=uint64_t(random_byte()&1)<<(3*i);for(unsigned i=0;i<6;i++)b[2+i]=bits>>(8*i);}else{b[0]=0;b[1]=255;uint64_t bits=0;for(unsigned i=0;i<16;i++)bits|=uint64_t((random_byte()&1)?7:6)<<(3*i);for(unsigned i=0;i<6;i++)b[2+i]=bits>>(8*i);}}

    if(trial>=128 && kind>2){
     // Exact independent RGB/alpha corners; alternate endpoint order to cover
     // blue contraction and alpha-plane inversion in both directions.
     b[8]=b[9]=(block&1)?255:0;b[10]=b[11]=(block&1)?0:255;
     for(unsigned j=0;j<4;j++)b[12+j]=random_byte()&0x55;
    }
   }while(!xbg_astc_block_safe(kind,b));
  }
  printf("variant=%u admitted=%u candidates=%u ",variant,BW*BH,attempts);
  memset(bc.data(),0,bpb); // black constant block, valid for every format
  for(unsigned by=0;by<BH;by++)for(unsigned bx=0;bx<BW;bx++){
   auto src=bc.data()+(by*BW+bx)*bpb;uint8_t pixels[64];
   if(kind<=2){bcdec_bc1(src,pixels,16);if(kind==1)for(unsigned i=0;i<16;i++)pixels[i*4+3]=255;}
   else if(kind==3)bcdec_bc2(src,pixels,16);else bcdec_bc3(src,pixels,16);
   for(unsigned y=0;y<4;y++)memcpy(ref.data()+((by*4+y)*W+bx*4)*4,pixels+y*16,16);
  }
  vka_bc_transcode_astc_rows(kind,bc.data(),BW*bpb,astc.data(),W,H,0,BH);memcpy(upload.data,astc.data(),astc.size());
  VkFormat sf=srgb?VK_FORMAT_ASTC_4x4_SRGB_BLOCK:VK_FORMAT_ASTC_4x4_UNORM_BLOCK,df=srgb?VK_FORMAT_R8G8B8A8_SRGB:VK_FORMAT_R8G8B8A8_UNORM;
  auto source=make_image(W,H,sf,VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT|VK_IMAGE_USAGE_SAMPLED_BIT);auto dest=make_image(W,H,df,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT);PresentShader shader;CHECK(shader.init(dev,df,W,H,{dest.image}));CHECK(vkResetCommandPool(dev,pool,0));VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};CHECK(vkBeginCommandBuffer(cmd,&begin));barrier(cmd,source.image,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);VkBufferImageCopy copy{};copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.imageExtent={W,H,1};vkCmdCopyBufferToImage(cmd,upload.buffer,source.image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&copy);barrier(cmd,source.image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);barrier(cmd,dest.image,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);CHECK(shader.encode(cmd,0,0,source.image,sf,W,H,0,0,W,H,0,0,W,H,VK_FILTER_NEAREST));barrier(cmd,dest.image,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);vkCmdCopyImageToBuffer(cmd,dest.image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,rb.buffer,1,&copy);VkMemoryBarrier host{VK_STRUCTURE_TYPE_MEMORY_BARRIER};host.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;host.dstAccessMask=VK_ACCESS_HOST_READ_BIT;vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&host,0,nullptr,0,nullptr);CHECK(vkEndCommandBuffer(cmd));VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};si.commandBufferCount=1;si.pCommandBuffers=&cmd;CHECK(vkQueueSubmit(queue,1,&si,VK_NULL_HANDLE));CHECK(vkQueueWaitIdle(queue));
  double mse_rgb=0,mse_a=0;unsigned max_rgb=0,max_a=0,invalid=0;
  for(unsigned i=0;i<W*H;i++)for(unsigned c=0;c<4;c++){unsigned d=abs(int(ref[i*4+c])-int(rb.data[i*4+c]));if(c==3){mse_a+=d*d;max_a=std::max(max_a,d);}else{mse_rgb+=d*d;max_rgb=std::max(max_rgb,d);}}
  for(unsigned by=0;by<BH;by++)for(unsigned bx=0;bx<BW;bx++){bool magenta=true;for(unsigned y=0;y<4;y++)for(unsigned x=0;x<4;x++){auto q=rb.data+((by*4+y)*W+bx*4+x)*4;auto expected=ref.data()+((by*4+y)*W+bx*4+x)*4;magenta=magenta&&q[0]==255&&q[1]==0&&q[2]==255&&q[3]==255&&memcmp(q,expected,4)!=0;}if(magenta)++invalid;}
  printf("kind=%u srgb=%u PSNR_RGB=%.2f PSNR_A=%.2f maxRGB=%u maxA=%u invalidBlocks=%u\n",kind,srgb,mse_rgb?10*log10(255.0*255.0/(mse_rgb/(W*H*3))):999.,mse_a?10*log10(255.0*255.0/(mse_a/(W*H))):999.,max_rgb,max_a,invalid);if(invalid || max_rgb>2 || max_a>1)return 2;
  for(unsigned y=0;y<4;y++)for(unsigned x=0;x<4;x++)for(unsigned c=0;c<4;c++)assert(abs(int(ref[(y*W+x)*4+c])-int(rb.data[(y*W+x)*4+c]))<=1);
  shader.destroy();for(auto v:{source,dest}){vkDestroyImage(dev,v.image,nullptr);vkFreeMemory(dev,v.memory,nullptr);}
 }
 puts("PASS old and extended BC subsets; alpha gradients rejected, admitted quality bounded by GPU readback");
 for(auto b:{upload,rb}){vkUnmapMemory(dev,b.memory);vkDestroyBuffer(dev,b.buffer,nullptr);vkFreeMemory(dev,b.memory,nullptr);}vkDestroyCommandPool(dev,pool,nullptr);vkDestroyDevice(dev,nullptr);vkDestroyInstance(inst,nullptr);return 0;
}
