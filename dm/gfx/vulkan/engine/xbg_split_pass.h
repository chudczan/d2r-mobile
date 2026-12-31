#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>

// Experimental split-pass policy, independently adapted from SMO's scoped
// attachment dependencies and deferred full synchronization for other consumers.
namespace xbg_split_pass {
inline bool enabled=false,debt=false,attachments_only=true,fragment_draw=false,storage_draw=false;
inline uint64_t visible=0,light=0,settled=0,vertex_fallback=0,storage_fallback=0,passes=0;
constexpr VkPipelineStageFlags attachment_stages=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT|VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
constexpr VkPipelineStageFlags fragment_stages=VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT|attachment_stages;
constexpr VkAccessFlags attachment_access=VK_ACCESS_COLOR_ATTACHMENT_READ_BIT|VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
constexpr VkAccessFlags attachment_writes=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
inline bool fragment_order(uint32_t bits){return (bits&0x6u) && !(bits&~0x16u);}
inline void full(uint64_t seq){debt=false;attachments_only=true;visible=seq;}
inline void dependencies(VkSubpassDependency dep[2]){
    if(!enabled)return;
    dep[0].dstStageMask=attachment_stages;
    dep[1].dstStageMask=fragment_stages;
    dep[1].dstAccessMask=VK_ACCESS_SHADER_READ_BIT|attachment_access;
}
inline VkMemoryBarrier light_memory(){VkMemoryBarrier b{VK_STRUCTURE_TYPE_MEMORY_BARRIER};b.srcAccessMask=attachment_writes;b.dstAccessMask=VK_ACCESS_SHADER_READ_BIT|attachment_access;return b;}
}
