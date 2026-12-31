#pragma once
#include <vulkan/vulkan.h>
#include <vector>
#include "bc_astc_probe_spv.h"

// One full-screen triangle for the final copy/upscale. No sharpening or FSR.
// encode() is called only after this flight slot's fence has retired. Source
// layout is restored to TRANSFER_SRC_OPTIMAL before later engine submissions.
struct PresentShader {
    VkDevice device{};VkRenderPass pass{};VkPipeline pipeline{};VkPipelineLayout layout{};
    VkDescriptorSetLayout set_layout{};VkDescriptorPool pool{};VkDescriptorSet sets[2]{};
    VkSampler samplers[2]{};VkImageView sources[2]{};
    std::vector<VkImageView> targets;std::vector<VkFramebuffer> framebuffers;
    uint32_t width{},height{};
    void destroy(){
        if(!device)return;
        for(auto f:framebuffers)if(f)vkDestroyFramebuffer(device,f,nullptr);
        for(auto v:targets)if(v)vkDestroyImageView(device,v,nullptr);
        for(auto v:sources)if(v)vkDestroyImageView(device,v,nullptr);
        if(pool)vkDestroyDescriptorPool(device,pool,nullptr);
        if(pipeline)vkDestroyPipeline(device,pipeline,nullptr);
        if(layout)vkDestroyPipelineLayout(device,layout,nullptr);
        if(set_layout)vkDestroyDescriptorSetLayout(device,set_layout,nullptr);
        for(auto s:samplers)if(s)vkDestroySampler(device,s,nullptr);
        if(pass)vkDestroyRenderPass(device,pass,nullptr);
        *this=PresentShader{};
    }
    VkResult init(VkDevice d,VkFormat format,uint32_t w,uint32_t h,const std::vector<VkImage>&images){
        device=d;width=w;height=h;VkResult r;
#define PRESENT_CHECK(call) do{r=(call);if(r!=VK_SUCCESS)return r;}while(0)
        VkAttachmentDescription a{};a.format=format;a.samples=VK_SAMPLE_COUNT_1_BIT;
        a.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;a.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
        a.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;a.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
        a.initialLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;a.finalLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        VkAttachmentReference ref{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};VkSubpassDescription sub{};
        sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;sub.colorAttachmentCount=1;sub.pColorAttachments=&ref;
        VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};rp.attachmentCount=1;rp.pAttachments=&a;rp.subpassCount=1;rp.pSubpasses=&sub;
        PRESENT_CHECK(vkCreateRenderPass(d,&rp,nullptr,&pass));
        VkDescriptorSetLayoutBinding binding{0,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr};
        VkDescriptorSetLayoutCreateInfo sl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};sl.bindingCount=1;sl.pBindings=&binding;
        PRESENT_CHECK(vkCreateDescriptorSetLayout(d,&sl,nullptr,&set_layout));
        VkPushConstantRange push{VK_SHADER_STAGE_VERTEX_BIT,0,16};VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        li.setLayoutCount=1;li.pSetLayouts=&set_layout;li.pushConstantRangeCount=1;li.pPushConstantRanges=&push;
        PRESENT_CHECK(vkCreatePipelineLayout(d,&li,nullptr,&layout));
        VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,2};VkDescriptorPoolCreateInfo pc{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};pc.maxSets=2;pc.poolSizeCount=1;pc.pPoolSizes=&ps;
        PRESENT_CHECK(vkCreateDescriptorPool(d,&pc,nullptr,&pool));VkDescriptorSetLayout layouts[2]={set_layout,set_layout};
        VkDescriptorSetAllocateInfo da{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};da.descriptorPool=pool;da.descriptorSetCount=2;da.pSetLayouts=layouts;
        PRESENT_CHECK(vkAllocateDescriptorSets(d,&da,sets));
        for(unsigned i=0;i<2;i++){
            VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};si.magFilter=si.minFilter=i?VK_FILTER_LINEAR:VK_FILTER_NEAREST;
            si.mipmapMode=VK_SAMPLER_MIPMAP_MODE_NEAREST;si.addressModeU=si.addressModeV=si.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;si.maxLod=0;
            PRESENT_CHECK(vkCreateSampler(d,&si,nullptr,&samplers[i]));
        }
        VkShaderModule modules[2]{};VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};mi.codeSize=sizeof(present_vert);mi.pCode=present_vert;
        PRESENT_CHECK(vkCreateShaderModule(d,&mi,nullptr,&modules[0]));mi.codeSize=sizeof(present_frag);mi.pCode=present_frag;
        r=vkCreateShaderModule(d,&mi,nullptr,&modules[1]);if(r){vkDestroyShaderModule(d,modules[0],nullptr);return r;}
        VkPipelineShaderStageCreateInfo stages[2]{};
        for(unsigned i=0;i<2;i++){stages[i].sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;stages[i].stage=i?VK_SHADER_STAGE_FRAGMENT_BIT:VK_SHADER_STAGE_VERTEX_BIT;stages[i].module=modules[i];stages[i].pName="main";}
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};vp.viewportCount=vp.scissorCount=1;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};rs.polygonMode=VK_POLYGON_MODE_FILL;rs.cullMode=VK_CULL_MODE_NONE;rs.frontFace=VK_FRONT_FACE_COUNTER_CLOCKWISE;rs.lineWidth=1;
        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};ms.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;
        VkPipelineColorBlendAttachmentState blend{};blend.colorWriteMask=15;VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};cb.attachmentCount=1;cb.pAttachments=&blend;
        VkDynamicState dyn[2]={VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR};VkPipelineDynamicStateCreateInfo dy{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};dy.dynamicStateCount=2;dy.pDynamicStates=dyn;
        VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};gp.stageCount=2;gp.pStages=stages;gp.pVertexInputState=&vi;gp.pInputAssemblyState=&ia;gp.pViewportState=&vp;gp.pRasterizationState=&rs;gp.pMultisampleState=&ms;gp.pColorBlendState=&cb;gp.pDynamicState=&dy;gp.layout=layout;gp.renderPass=pass;
        r=vkCreateGraphicsPipelines(d,VK_NULL_HANDLE,1,&gp,nullptr,&pipeline);
        for(auto m:modules)vkDestroyShaderModule(d,m,nullptr);if(r)return r;
        for(auto im:images){
            VkImageViewCreateInfo v{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};v.image=im;v.viewType=VK_IMAGE_VIEW_TYPE_2D;v.format=format;v.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
            VkImageView view{};PRESENT_CHECK(vkCreateImageView(d,&v,nullptr,&view));targets.push_back(view);
            VkFramebufferCreateInfo f{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};f.renderPass=pass;f.attachmentCount=1;f.pAttachments=&targets.back();f.width=w;f.height=h;f.layers=1;
            VkFramebuffer fb{};PRESENT_CHECK(vkCreateFramebuffer(d,&f,nullptr,&fb));framebuffers.push_back(fb);
        }
        return VK_SUCCESS;
#undef PRESENT_CHECK
    }
    VkResult encode(VkCommandBuffer cmd,unsigned flight,unsigned index,VkImage source,VkFormat format,uint32_t sw,uint32_t sh,int x,int y,int w,int h,int dx,int dy,int dw,int dh,VkFilter filter){
        // The caller retired this slot before replacing its descriptor/view.
        if(sources[flight]){vkDestroyImageView(device,sources[flight],nullptr);sources[flight]=VK_NULL_HANDLE;}
        VkImageViewCreateInfo v{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};v.image=source;v.viewType=VK_IMAGE_VIEW_TYPE_2D;v.format=format;v.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
        VkImageViewUsageCreateInfo usage{VK_STRUCTURE_TYPE_IMAGE_VIEW_USAGE_CREATE_INFO};usage.usage=VK_IMAGE_USAGE_SAMPLED_BIT;v.pNext=&usage;
        VkResult r=vkCreateImageView(device,&v,nullptr,&sources[flight]);if(r)return r;
        VkDescriptorImageInfo ii{samplers[filter==VK_FILTER_LINEAR],sources[flight],VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};VkWriteDescriptorSet wr{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};wr.dstSet=sets[flight];wr.dstBinding=0;wr.descriptorCount=1;wr.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;wr.pImageInfo=&ii;vkUpdateDescriptorSets(device,1,&wr,0,nullptr);
        VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};b.image=source;b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;b.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};b.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;b.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;b.srcAccessMask=VK_ACCESS_MEMORY_WRITE_BIT|VK_ACCESS_MEMORY_READ_BIT;b.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&b);
        VkClearValue black{};VkRenderPassBeginInfo begin{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};begin.renderPass=pass;begin.framebuffer=framebuffers[index];begin.renderArea.extent={width,height};begin.clearValueCount=1;begin.pClearValues=&black;vkCmdBeginRenderPass(cmd,&begin,VK_SUBPASS_CONTENTS_INLINE);
        VkViewport vp{float(dx),float(dy),float(dw),float(dh),0,1};VkRect2D rect{{dx,dy},{uint32_t(dw),uint32_t(dh)}};
        float crop[4]={float(x)/sw,float(y)/sh,float(w)/sw,float(h)/sh};vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,1,&sets[flight],0,nullptr);vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof crop,crop);vkCmdSetViewport(cmd,0,1,&vp);vkCmdSetScissor(cmd,0,1,&rect);vkCmdDraw(cmd,3,1,0,0);vkCmdEndRenderPass(cmd);
        b.oldLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;b.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;b.srcAccessMask=VK_ACCESS_SHADER_READ_BIT;b.dstAccessMask=VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,0,nullptr,0,nullptr,1,&b);
        return VK_SUCCESS;
    }
};
