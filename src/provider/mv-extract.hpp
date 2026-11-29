// ~/fsr4-vk/src/provider/mv-extract.hpp
//
// Motion Vector extraction from foreign game descriptor sets.
// Three hooks build a lookup; at dispatch time you fingerprint the MV.
//
// Usage:
//   MvExtractor extractor;
//   // In your layer's vkCreateImageView override:
//   extractor.onCreateImageView(view, &info);
//   // In your layer's vkUpdateDescriptorSets override:
//   extractor.onUpdateDescriptorSets(device, &info);
//   // In your layer's vkCmdBindDescriptorSets override:
//   extractor.onBindDescriptorSets(cmd, pipeBind, layout, set);
//   // Before your dispatch:
//   auto result = extractor.findTemporalInputs(renderW, renderH);
//   if (result.valid) {
//       // result.colorView, result.depthView, result.mvView are yours to use
//   }
#pragma once
#include <vulkan/vulkan.h>
#include <unordered_map>
#include <vector>

struct TemporalInputs {
    VkImageView colorView;
    VkImageView depthView;
    VkImageView mvView;
    bool valid;
};

class MvExtractor {
public:
    void onCreateImageView(VkImageView view, const VkImageViewCreateInfo* info) {
        ViewMeta meta;
        meta.format = info->format;
        meta.width = 0;
        meta.height = 0;
        views_[view] = meta;
    }

    void setImageSize(VkImageView view, uint32_t w, uint32_t h) {
        if (auto it = views_.find(view); it != views_.end()) {
            it->second.width = w;
            it->second.height = h;
        }
    }

    void onUpdateDescriptorSets(const VkWriteDescriptorSet* writes) {
        for (uint32_t i = 0; i < writes->descriptorCount; ++i) {
            auto key = makeKey(writes->dstSet, writes->dstBinding + i);
            if (writes->pImageInfo && writes->pImageInfo[i].imageView) {
                setBindings_[key] = writes->pImageInfo[i].imageView;
            }
        }
    }

    void onBindDescriptorSets(uint32_t firstSet, const VkDescriptorSet* sets, uint32_t setCount) {
        for (uint32_t i = 0; i < setCount; ++i)
            currentSets_.push_back(sets[i]);
    }

    void clearSets() {
        currentSets_.clear();
    }

    TemporalInputs findTemporalInputs(uint32_t renderW, uint32_t renderH) const {
        TemporalInputs result{VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE, false};

        for (auto currentSet : currentSets_) {
            for (auto& [key, view] : setBindings_) {
                if (key.set != currentSet) continue;
                auto it = views_.find(view);
                if (it == views_.end()) continue;
                const auto& meta = it->second;
                if (meta.width != renderW || meta.height != renderH) continue;

                if (isColorFormat(meta.format))
                    result.colorView = view;
                else if (isDepthFormat(meta.format))
                    result.depthView = view;
                else if (isMvFormat(meta.format))
                    result.mvView = view;
            }
        }

        result.valid = (result.colorView != VK_NULL_HANDLE &&
        result.depthView != VK_NULL_HANDLE &&
        result.mvView != VK_NULL_HANDLE);
        return result;
    }

    void onDestroyImageView(VkImageView view) {
        views_.erase(view);
    }

private:
    struct ViewMeta {
        VkFormat format = VK_FORMAT_UNDEFINED;
        uint32_t width = 0;
        uint32_t height = 0;
    };

    struct BindingKey {
        VkDescriptorSet set;
        uint32_t binding;
        bool operator==(const BindingKey& o) const {
            return set == o.set && binding == o.binding;
        }
    };

    struct BindingKeyHash {
        size_t operator()(const BindingKey& k) const {
            return std::hash<uint64_t>()(
                (uint64_t)(uintptr_t)k.set << 32 | k.binding);
        }
    };

    static BindingKey makeKey(VkDescriptorSet set, uint32_t binding) {
        return {set, binding};
    }

    static bool isColorFormat(VkFormat f) {
        return f == VK_FORMAT_R16G16B16A16_SFLOAT ||
        f == VK_FORMAT_R8G8B8A8_UNORM ||
        f == VK_FORMAT_B8G8R8A8_UNORM ||
        f == VK_FORMAT_R8G8B8A8_SRGB;
    }

    static bool isDepthFormat(VkFormat f) {
        return f == VK_FORMAT_R32_SFLOAT ||
        f == VK_FORMAT_D32_SFLOAT ||
        f == VK_FORMAT_D24_UNORM_S8_UINT ||
        f == VK_FORMAT_D32_SFLOAT_S8_UINT;
    }

    static bool isMvFormat(VkFormat f) {
        return f == VK_FORMAT_R16G16_SFLOAT ||
        f == VK_FORMAT_R32G32_SFLOAT;
    }

    std::unordered_map<VkImageView, ViewMeta> views_;
    std::unordered_map<BindingKey, VkImageView, BindingKeyHash> setBindings_;
    std::vector<VkDescriptorSet> currentSets_;
public:
    TemporalInputs findAnyTemporalInputs() const {
        TemporalInputs result{VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE, false};
        for (auto currentSet : currentSets_) {
            for (auto& [key, view] : setBindings_) {
                if (key.set != currentSet) continue;
                auto it = views_.find(view);
                if (it == views_.end()) continue;
                const auto& meta = it->second;
                if (meta.width == 0) continue;
                if (isColorFormat(meta.format))
                    result.colorView = view;
                else if (isDepthFormat(meta.format))
                    result.depthView = view;
                else if (isMvFormat(meta.format))
                    result.mvView = view;
            }
        }
        result.valid = (result.colorView != VK_NULL_HANDLE &&
        result.depthView != VK_NULL_HANDLE &&
        result.mvView != VK_NULL_HANDLE);
        return result;
    }
};
