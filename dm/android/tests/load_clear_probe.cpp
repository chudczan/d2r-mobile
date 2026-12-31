// Native ARM64 probe: link xbg_clear.cpp and include dm/gfx/vulkan/engine.
// Compile with assertions enabled (-UNDEBUG); no game assets are required.
#include "xbg_clear.h"
#include "xbg_pipeline_key.h"
#include <cassert>
#include <cstring>
#include <cstdio>
int main(){
 VkAttachmentDescription original[3]{};for(auto &a:original){a.format=VK_FORMAT_R8G8B8A8_UNORM;a.samples=VK_SAMPLE_COUNT_1_BIT;a.loadOp=a.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_LOAD;a.storeOp=a.stencilStoreOp=VK_ATTACHMENT_STORE_OP_STORE;a.initialLayout=a.finalLayout=VK_IMAGE_LAYOUT_GENERAL;}
 original[1].format=VK_FORMAT_D24_UNORM_S8_UINT;
 VkAttachmentReference colors[]={{0,VK_IMAGE_LAYOUT_GENERAL},{2,VK_IMAGE_LAYOUT_GENERAL},{VK_ATTACHMENT_UNUSED,VK_IMAGE_LAYOUT_GENERAL}},depth{1,VK_IMAGE_LAYOUT_GENERAL};
 VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;sub.colorAttachmentCount=3;sub.pColorAttachments=colors;sub.pDepthStencilAttachment=&depth;
 VkRect2D rect{{0,0},{832,499}};VkClearAttachment clear{};VkAttachmentDescription changed[3];uint32_t index=99;
 auto reset=[&](){memcpy(changed,original,sizeof changed);index=99;};
 auto check_unchanged=[&](){assert(!memcmp(changed,original,sizeof changed)&&index==99);};
 reset();clear.aspectMask=VK_IMAGE_ASPECT_COLOR_BIT;clear.colorAttachment=1;
 assert(xbg_clear_load_plan(832,499,832,499,&rect,3,changed,&sub,&clear,&index)&&index==2);assert(changed[2].loadOp==VK_ATTACHMENT_LOAD_OP_CLEAR);changed[2].loadOp=VK_ATTACHMENT_LOAD_OP_LOAD;assert(!memcmp(changed,original,sizeof changed));
 reset();clear.aspectMask=VK_IMAGE_ASPECT_DEPTH_BIT;assert(xbg_clear_load_plan(832,499,832,499,&rect,3,changed,&sub,&clear,&index)&&index==1);assert(changed[1].loadOp==VK_ATTACHMENT_LOAD_OP_CLEAR&&changed[1].stencilLoadOp==VK_ATTACHMENT_LOAD_OP_LOAD);
 reset();clear.aspectMask=VK_IMAGE_ASPECT_STENCIL_BIT;assert(xbg_clear_load_plan(832,499,832,499,&rect,3,changed,&sub,&clear,&index)&&index==1);assert(changed[1].loadOp==VK_ATTACHMENT_LOAD_OP_LOAD&&changed[1].stencilLoadOp==VK_ATTACHMENT_LOAD_OP_CLEAR);
 reset();clear.aspectMask=VK_IMAGE_ASPECT_DEPTH_BIT|VK_IMAGE_ASPECT_STENCIL_BIT;assert(xbg_clear_load_plan(832,499,832,499,&rect,3,changed,&sub,&clear,&index));assert(changed[1].loadOp==VK_ATTACHMENT_LOAD_OP_CLEAR&&changed[1].stencilLoadOp==VK_ATTACHMENT_LOAD_OP_CLEAR);
 VkRenderPassCreateInfo a{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};a.attachmentCount=3;a.pAttachments=original;a.subpassCount=1;a.pSubpasses=&sub;auto b=a;b.pAttachments=changed;XbgPipelineKey ka,kb;assert(xbg_renderpass_key(ka,a)&&xbg_renderpass_key(kb,b));assert(ka.count==kb.count&&memcmp(ka.words,kb.words,ka.count*4));
 changed[1].loadOp=changed[1].stencilLoadOp=VK_ATTACHMENT_LOAD_OP_LOAD;assert(!memcmp(changed,original,sizeof changed)); // format, samples, layout and stores preserved
 reset();rect.extent.width=831;assert(!xbg_clear_load_plan(832,499,832,499,&rect,3,changed,&sub,&clear,&index));check_unchanged();rect.extent.width=832;
 reset();rect.offset.y=1;assert(!xbg_clear_load_plan(832,499,832,499,&rect,3,changed,&sub,&clear,&index));check_unchanged();rect.offset.y=0;
 reset();clear.aspectMask=VK_IMAGE_ASPECT_COLOR_BIT;clear.colorAttachment=2;assert(!xbg_clear_load_plan(832,499,832,499,&rect,3,changed,&sub,&clear,&index));check_unchanged();
 reset();clear.colorAttachment=3;assert(!xbg_clear_load_plan(832,499,832,499,&rect,3,changed,&sub,&clear,&index));check_unchanged();
 reset();clear.aspectMask=VK_IMAGE_ASPECT_COLOR_BIT|VK_IMAGE_ASPECT_DEPTH_BIT;assert(!xbg_clear_load_plan(832,499,832,499,&rect,3,changed,&sub,&clear,&index));check_unchanged();
 reset();clear.aspectMask=VK_IMAGE_ASPECT_DEPTH_BIT;sub.pDepthStencilAttachment=nullptr;assert(!xbg_clear_load_plan(832,499,832,499,&rect,3,changed,&sub,&clear,&index));check_unchanged();
 reset();assert(!xbg_clear_load_plan(0,499,832,499,&rect,3,changed,&sub,&clear,&index));check_unchanged();
 reset();rect.extent={416,249};assert(!xbg_clear_load_plan(416,249,832,499,&rect,3,changed,&sub,&clear,&index));check_unchanged();
 puts("PASS full-clear attachment selection, separate depth/stencil preservation, partial/invalid rejection, distinct cache keys and unchanged compatibility fields");
}
