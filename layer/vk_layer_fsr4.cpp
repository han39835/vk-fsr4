#include <vulkan/vulkan.h>
#include <vulkan/vk_layer.h>
#include <stdio.h>
#include <string.h>
#include <unordered_map>

#include "../src/provider/mv-extract.hpp"

static MvExtractor g_extractor;
static std::unordered_map<VkImage, uint64_t> g_imageSizes;

static PFN_vkGetInstanceProcAddr nextGIPA = nullptr;
static PFN_vkGetDeviceProcAddr nextGDPA = nullptr;
static PFN_vkCreateImage nCreateImage = nullptr;
static PFN_vkCreateImageView nCreateImageView = nullptr;
static PFN_vkUpdateDescriptorSets nUpdateDescriptorSets = nullptr;
static PFN_vkCmdBindDescriptorSets nCmdBindDescriptorSets = nullptr;
static PFN_vkQueuePresentKHR nQueuePresentKHR = nullptr;
static PFN_vkDestroyImage nDestroyImage = nullptr;
static PFN_vkDestroyImageView nDestroyImageView = nullptr;
static VkDevice g_device = VK_NULL_HANDLE;

static void resolve(VkDevice d) {
    if (g_device) return;
    g_device = d;
    nCreateImage = (PFN_vkCreateImage)nextGDPA(d, "vkCreateImage");
    nCreateImageView = (PFN_vkCreateImageView)nextGDPA(d, "vkCreateImageView");
    nUpdateDescriptorSets = (PFN_vkUpdateDescriptorSets)nextGDPA(d, "vkUpdateDescriptorSets");
    nCmdBindDescriptorSets = (PFN_vkCmdBindDescriptorSets)nextGDPA(d, "vkCmdBindDescriptorSets");
    nQueuePresentKHR = (PFN_vkQueuePresentKHR)nextGDPA(d, "vkQueuePresentKHR");
    nDestroyImage = (PFN_vkDestroyImage)nextGDPA(d, "vkDestroyImage");
    nDestroyImageView = (PFN_vkDestroyImageView)nextGDPA(d, "vkDestroyImageView");
    fprintf(stderr, "[vk-fsr4] active\n");
}

static VKAPI_ATTR VkResult VKAPI_CALL
my_CreateImage(VkDevice d, const VkImageCreateInfo* i, const VkAllocationCallbacks* a, VkImage* img) {
    resolve(d);
    VkResult r = nCreateImage(d, i, a, img);
    if (r == VK_SUCCESS)
        g_imageSizes[*img] = ((uint64_t)i->extent.width << 32) | i->extent.height;
    return r;
}

static VKAPI_ATTR VkResult VKAPI_CALL
my_CreateImageView(VkDevice d, const VkImageViewCreateInfo* i, const VkAllocationCallbacks* a, VkImageView* v) {
    resolve(d);
    VkResult r = nCreateImageView(d, i, a, v);
    if (r == VK_SUCCESS) {
        g_extractor.onCreateImageView(*v, i);
        auto it = g_imageSizes.find(i->image);
        if (it != g_imageSizes.end())
            g_extractor.setImageSize(*v, it->second >> 32, it->second & 0xFFFFFFFF);
    }
    return r;
}

static VKAPI_ATTR void VKAPI_CALL
my_UpdateDescriptorSets(VkDevice d, uint32_t wc, const VkWriteDescriptorSet* w, uint32_t cc, const VkCopyDescriptorSet* c) {
    (void)cc; (void)c;
    resolve(d);
    for (uint32_t i = 0; i < wc; ++i)
        g_extractor.onUpdateDescriptorSets(&w[i]);
    nUpdateDescriptorSets(d, wc, w, cc, c);
}

static VKAPI_ATTR void VKAPI_CALL
my_CmdBindDescriptorSets(VkCommandBuffer cb, VkPipelineBindPoint bp, VkPipelineLayout pl,
                         uint32_t fs, uint32_t sc, const VkDescriptorSet* sets,
                         uint32_t doc, const uint32_t* doff) {
    (void)cb; (void)bp; (void)pl; (void)doc; (void)doff;
    g_extractor.onBindDescriptorSets(fs, sets, sc);
    nCmdBindDescriptorSets(cb, bp, pl, fs, sc, sets, doc, doff);
                         }

                         static VKAPI_ATTR VkResult VKAPI_CALL
                         my_QueuePresentKHR(VkQueue q, const VkPresentInfoKHR* p) {
                             auto t = g_extractor.findAnyTemporalInputs();
                             if (t.valid)
                                 fprintf(stderr, "[vk-fsr4] MV FOUND: color=%p depth=%p mv=%p\n",
                                         (void*)(uintptr_t)t.colorView,
                                         (void*)(uintptr_t)t.depthView,
                                         (void*)(uintptr_t)t.mvView);
                                 g_extractor.clearSets();
                             return nQueuePresentKHR(q, p);
                         }

                         static VKAPI_ATTR void VKAPI_CALL
                         my_DestroyImage(VkDevice d, VkImage img, const VkAllocationCallbacks* a) {
                             g_imageSizes.erase(img);
                             nDestroyImage(d, img, a);
                         }

                         static VKAPI_ATTR void VKAPI_CALL
                         my_DestroyImageView(VkDevice d, VkImageView v, const VkAllocationCallbacks* a) {
                             g_extractor.onDestroyImageView(v);
                             nDestroyImageView(d, v, a);
                         }

                         static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL
                         my_GDPA(VkDevice d, const char* name) {
                             resolve(d);
                             if (!strcmp(name, "vkCreateImage")) return (PFN_vkVoidFunction)my_CreateImage;
                             if (!strcmp(name, "vkCreateImageView")) return (PFN_vkVoidFunction)my_CreateImageView;
                             if (!strcmp(name, "vkUpdateDescriptorSets")) return (PFN_vkVoidFunction)my_UpdateDescriptorSets;
                             if (!strcmp(name, "vkCmdBindDescriptorSets")) return (PFN_vkVoidFunction)my_CmdBindDescriptorSets;
                             if (!strcmp(name, "vkQueuePresentKHR")) return (PFN_vkVoidFunction)my_QueuePresentKHR;
    if (!strcmp(name, "vkDestroyImage")) return (PFN_vkVoidFunction)my_DestroyImage;
    if (!strcmp(name, "vkDestroyImageView")) return (PFN_vkVoidFunction)my_DestroyImageView;
    return nextGDPA(d, name);
                         }

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL
my_GIPA(VkInstance i, const char* name) {
    (void)i;
    if (!strcmp(name, "vkGetDeviceProcAddr")) return (PFN_vkVoidFunction)my_GDPA;
    if (nextGIPA) return nextGIPA(i, name);
    return nullptr;
}

VKAPI_ATTR VkResult VKAPI_CALL
vkNegotiateLoaderLayerInterfaceVersion(VkNegotiateLayerInterface* p) {
    if (!p->pfnGetInstanceProcAddr)
        return VK_ERROR_INITIALIZATION_FAILED;
    nextGIPA = p->pfnGetInstanceProcAddr;
    nextGDPA = p->pfnGetDeviceProcAddr;
    p->pfnGetInstanceProcAddr = my_GIPA;
    p->pfnGetDeviceProcAddr = nextGDPA ? my_GDPA : nullptr;
    p->pfnGetPhysicalDeviceProcAddr = nullptr;
    fprintf(stderr, "[vk-fsr4] negotiate ok\n");
    return VK_SUCCESS;
}
