from pathlib import Path
import argparse
parser=argparse.ArgumentParser(description='Extract actual split-pass functions into a standalone native policy test')
parser.add_argument('output',type=Path)
args=parser.parse_args()
dm=Path(__file__).resolve().parents[2]
s=(dm/'gfx/vulkan/engine/xbg_game.cpp').read_text(encoding='utf-8');o=args.output
o.mkdir(parents=True,exist_ok=True)
def fn(sig):
 a=s.index(sig);b=s.index('{',a);i=b+1;d=1
 while d:d+=(s[i]=='{')-(s[i]=='}');i+=1
 return s[a:i]
head=r'''
#include <vulkan/vulkan.h>
#include <cassert>
#include <algorithm>
#include <vector>
#include <cstdio>
#include "xbg_split_pass.h"
#include "xbg_pipeline_key.h"
uint64_t write_seq=7,barrier_seq=0,barrier_by[64]{};unsigned cur_op=0,full_calls=0,light_calls=0;
VkPipelineStageFlags got_src{},got_dst{};VkMemoryBarrier got_memory{};
void fake_barrier(VkCommandBuffer,VkPipelineStageFlags src,VkPipelineStageFlags dst,VkDependencyFlags,uint32_t nm,const VkMemoryBarrier*m,uint32_t,const VkBufferMemoryBarrier*,uint32_t,const VkImageMemoryBarrier*){assert(nm==1);got_src=src;got_dst=dst;got_memory=*m;if(dst==VK_PIPELINE_STAGE_ALL_COMMANDS_BIT)++full_calls;else ++light_calls;}
#define vkCmdPipelineBarrier fake_barrier
struct Image{VkImageLayout layout=VK_IMAGE_LAYOUT_GENERAL;uint64_t last_write=7;void transition(VkCommandBuffer,VkImageLayout next){layout=next;}};
struct{VkCommandBuffer cmd{};std::vector<Image*>images;}open_pass;
void end_open_pass(){if(open_pass.cmd){open_pass.cmd=nullptr;open_pass.images.clear();if(xbg_split_pass::enabled)xbg_split_pass::debt=true;}}
'''
body=head+'\n'+fn('void full_barrier(VkCommandBuffer cmd){')+'\n'+fn('void fragment_barrier(VkCommandBuffer cmd){')+'\n'+fn('void prepare_read(Image &im,VkCommandBuffer cmd){')
body+=r'''
int main(){
 using namespace xbg_split_pass;auto cmd=reinterpret_cast<VkCommandBuffer>(uintptr_t(1));enabled=true;full(0);fragment_draw=true;Image im;
 assert(fragment_order(0x12)&&fragment_order(2)&&fragment_order(4)&&!fragment_order(0x13)&&!fragment_order(0x1a)&&!fragment_order(0x92));
 prepare_read(im,cmd);assert(light_calls==1&&full_calls==0&&visible==write_seq&&debt);assert(!(got_dst&(VK_PIPELINE_STAGE_VERTEX_SHADER_BIT|VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT|VK_PIPELINE_STAGE_TRANSFER_BIT)));assert(got_src==VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT);assert(got_memory.srcAccessMask==attachment_writes);
 prepare_read(im,cmd);assert(light_calls==1);im.last_write=++write_seq;prepare_read(im,cmd);assert(light_calls==2);
 fragment_draw=false;prepare_read(im,cmd);assert(full_calls==1&&!debt&&barrier_seq==write_seq);
 fragment_draw=true;attachments_only=false;im.last_write=++write_seq;prepare_read(im,cmd);assert(full_calls==2&&attachments_only);
 im.layout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;im.last_write=++write_seq;prepare_read(im,cmd);assert(full_calls==3&&im.layout==VK_IMAGE_LAYOUT_GENERAL);
 open_pass.cmd=cmd;open_pass.images={&im};prepare_read(im,cmd);assert(!open_pass.cmd&&light_calls==3&&debt);
 enabled=false;im.last_write=++write_seq;prepare_read(im,cmd);assert(full_calls==4);
 VkSubpassDependency deps[2]{};deps[0]={VK_SUBPASS_EXTERNAL,0,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT,VK_ACCESS_MEMORY_WRITE_BIT,attachment_access,0};deps[1]={0,VK_SUBPASS_EXTERNAL,VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,attachment_writes,VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT,0};
 VkAttachmentDescription a{};a.format=VK_FORMAT_R8G8B8A8_UNORM;a.samples=VK_SAMPLE_COUNT_1_BIT;a.initialLayout=a.finalLayout=VK_IMAGE_LAYOUT_GENERAL;VkAttachmentReference ref{0,VK_IMAGE_LAYOUT_GENERAL};VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;sub.colorAttachmentCount=1;sub.pColorAttachments=&ref;VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};rp.attachmentCount=1;rp.pAttachments=&a;rp.subpassCount=1;rp.pSubpasses=&sub;rp.dependencyCount=2;rp.pDependencies=deps;
 XbgPipelineKey oldkey,newkey;assert(xbg_renderpass_key(oldkey,rp));enabled=true;dependencies(deps);assert(deps[0].dstStageMask==attachment_stages&&deps[1].dstStageMask==fragment_stages);assert(deps[0].srcStageMask==VK_PIPELINE_STAGE_ALL_COMMANDS_BIT&&deps[1].srcStageMask==VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT);assert(deps[1].srcAccessMask==attachment_writes);assert(xbg_renderpass_key(newkey,rp)&&!oldkey.same(newkey));
 puts("PASS actual policy/functions: fragment visibility, new writes, vertex/storage/layout fallbacks, feedback closure, disabled path, barrier flags, dependency masks and distinct render-pass cache keys");
}
'''
o.joinpath('split-policy-probe.cpp').write_text(body,encoding='utf-8',newline='\n')
