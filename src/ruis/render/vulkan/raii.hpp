/*
ruis-render-vulkan - Vulkan renderer

Copyright (C) 2012-2026  Ivan Gagis <igagis@gmail.com>

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

/* ================ LICENSE END ================ */

#pragma once

#include <utility>

#include <vulkan/vulkan.h>

namespace ruis::render::vulkan {

/**
 * @brief Owning RAII wrapper for a Vulkan handle.
 *
 * The wrapper owns the handle and destroys it (with @ref destroy_fn) when it is
 * destroyed or reassigned. It is move-only: moving transfers the ownership.
 *
 * @tparam t_type the Vulkan handle type (e.g. VkImage)
 * @tparam destroy_fn the destruction function, with the signature of the
 * corresponding @c vkDestroy* / @c vkFree* function.
 */
template <typename t_type, void (*destroy_fn)(VkDevice, t_type, const VkAllocationCallbacks*)>
class vk_guard
{
public:
	using handle_type = t_type;

	vk_guard() = default;

	vk_guard(VkDevice device, t_type handle) :
		m_device(device),
		m_handle(handle)
	{}

	vk_guard(const vk_guard&) = delete;
	vk_guard& operator=(const vk_guard&) = delete;

	vk_guard(vk_guard&& o) noexcept :
		m_device(o.m_device),
		m_handle(o.m_handle)
	{
		o.m_device = VK_NULL_HANDLE;
		o.m_handle = VK_NULL_HANDLE;
	}

	vk_guard& operator=(vk_guard&& o) noexcept
	{
		if (this != &o) {
			this->destroy();
			this->m_device = o.m_device;
			this->m_handle = o.m_handle;
			o.m_device = VK_NULL_HANDLE;
			o.m_handle = VK_NULL_HANDLE;
		}
		return *this;
	}

	~vk_guard()
	{
		this->destroy();
	}

	// the owned handle (VK_NULL_HANDLE if none is owned)
	t_type get() const noexcept
	{
		return this->m_handle;
	}

	// the device the owned handle is associated with (VK_NULL_HANDLE if none is owned)
	VkDevice get_device() const noexcept
	{
		return this->m_device;
	}

	explicit operator bool() const noexcept
	{
		return this->m_handle != VK_NULL_HANDLE;
	}

	// destroy the currently owned handle (if any) and adopt the given one
	void reset(VkDevice device, t_type handle = VK_NULL_HANDLE)
	{
		this->destroy();
		this->m_device = device;
		this->m_handle = handle;
	}

	// release the ownership without destroying the handle and return it
	t_type release() noexcept
	{
		const auto res = this->m_handle;
		this->m_device = VK_NULL_HANDLE;
		this->m_handle = VK_NULL_HANDLE;
		return res;
	}

private:
	// destroy the owned handle (if any); the result is ignored, because destruction
	// can only fail with invalid handles (and an exception must not escape a destructor)
	void destroy() noexcept
	{
		if (this->m_handle != VK_NULL_HANDLE) {
			destroy_fn(this->m_device, this->m_handle, nullptr);
			this->m_device = VK_NULL_HANDLE;
			this->m_handle = VK_NULL_HANDLE;
		}
	}

	VkDevice m_device = VK_NULL_HANDLE;
	t_type m_handle = VK_NULL_HANDLE;
};

// destruction functions for the vk_guard instantiations

inline void destroy_vk_buffer(VkDevice d, VkBuffer h, const VkAllocationCallbacks* a)
{
	vkDestroyBuffer(d, h, a);
}

inline void destroy_vk_command_pool(VkDevice d, VkCommandPool h, const VkAllocationCallbacks* a)
{
	vkDestroyCommandPool(d, h, a);
}

inline void destroy_vk_descriptor_pool(VkDevice d, VkDescriptorPool h, const VkAllocationCallbacks* a)
{
	vkDestroyDescriptorPool(d, h, a);
}

inline void destroy_vk_descriptor_set_layout(VkDevice d, VkDescriptorSetLayout h, const VkAllocationCallbacks* a)
{
	vkDestroyDescriptorSetLayout(d, h, a);
}

inline void destroy_vk_fence(VkDevice d, VkFence h, const VkAllocationCallbacks* a)
{
	vkDestroyFence(d, h, a);
}

inline void destroy_vk_framebuffer(VkDevice d, VkFramebuffer h, const VkAllocationCallbacks* a)
{
	vkDestroyFramebuffer(d, h, a);
}

inline void destroy_vk_image(VkDevice d, VkImage h, const VkAllocationCallbacks* a)
{
	vkDestroyImage(d, h, a);
}

inline void destroy_vk_image_view(VkDevice d, VkImageView h, const VkAllocationCallbacks* a)
{
	vkDestroyImageView(d, h, a);
}

inline void destroy_vk_pipeline(VkDevice d, VkPipeline h, const VkAllocationCallbacks* a)
{
	vkDestroyPipeline(d, h, a);
}

inline void destroy_vk_pipeline_cache(VkDevice d, VkPipelineCache h, const VkAllocationCallbacks* a)
{
	vkDestroyPipelineCache(d, h, a);
}

inline void destroy_vk_pipeline_layout(VkDevice d, VkPipelineLayout h, const VkAllocationCallbacks* a)
{
	vkDestroyPipelineLayout(d, h, a);
}

inline void destroy_vk_render_pass(VkDevice d, VkRenderPass h, const VkAllocationCallbacks* a)
{
	vkDestroyRenderPass(d, h, a);
}

inline void destroy_vk_sampler(VkDevice d, VkSampler h, const VkAllocationCallbacks* a)
{
	vkDestroySampler(d, h, a);
}

inline void destroy_vk_semaphore(VkDevice d, VkSemaphore h, const VkAllocationCallbacks* a)
{
	vkDestroySemaphore(d, h, a);
}

inline void destroy_vk_shader_module(VkDevice d, VkShaderModule h, const VkAllocationCallbacks* a)
{
	vkDestroyShaderModule(d, h, a);
}

inline void destroy_vk_swapchain(VkDevice d, VkSwapchainKHR h, const VkAllocationCallbacks* a)
{
	vkDestroySwapchainKHR(d, h, a);
}

inline void destroy_vk_device_memory(VkDevice d, VkDeviceMemory h, const VkAllocationCallbacks* a)
{
	vkFreeMemory(d, h, a);
}

// the RAII handle wrappers

using vk_buffer = vk_guard<VkBuffer, destroy_vk_buffer>;
using vk_command_pool = vk_guard<VkCommandPool, destroy_vk_command_pool>;
using vk_descriptor_pool = vk_guard<VkDescriptorPool, destroy_vk_descriptor_pool>;
using vk_descriptor_set_layout = vk_guard<VkDescriptorSetLayout, destroy_vk_descriptor_set_layout>;
using vk_fence = vk_guard<VkFence, destroy_vk_fence>;
using vk_framebuffer = vk_guard<VkFramebuffer, destroy_vk_framebuffer>;
using vk_image = vk_guard<VkImage, destroy_vk_image>;
using vk_image_view = vk_guard<VkImageView, destroy_vk_image_view>;
using vk_pipeline = vk_guard<VkPipeline, destroy_vk_pipeline>;
using vk_pipeline_cache = vk_guard<VkPipelineCache, destroy_vk_pipeline_cache>;
using vk_pipeline_layout = vk_guard<VkPipelineLayout, destroy_vk_pipeline_layout>;
using vk_render_pass = vk_guard<VkRenderPass, destroy_vk_render_pass>;
using vk_sampler = vk_guard<VkSampler, destroy_vk_sampler>;
using vk_semaphore = vk_guard<VkSemaphore, destroy_vk_semaphore>;
using vk_shader_module = vk_guard<VkShaderModule, destroy_vk_shader_module>;
using vk_swapchain = vk_guard<VkSwapchainKHR, destroy_vk_swapchain>;
using vk_device_memory = vk_guard<VkDeviceMemory, destroy_vk_device_memory>;

/**
 * @brief Owning RAII wrapper for a command buffer allocated from a command pool.
 *
 * The command buffer is freed back to the pool (vkFreeCommandBuffers) when the
 * wrapper is destroyed or reassigned. Move-only.
 */
class vk_command_buffer
{
public:
	vk_command_buffer() = default;

	vk_command_buffer(VkDevice device, VkCommandPool pool, VkCommandBuffer buffer) :
		m_device(device),
		m_pool(pool),
		m_buffer(buffer)
	{}

	vk_command_buffer(const vk_command_buffer&) = delete;
	vk_command_buffer& operator=(const vk_command_buffer&) = delete;

	vk_command_buffer(vk_command_buffer&& o) noexcept :
		m_device(o.m_device),
		m_pool(o.m_pool),
		m_buffer(o.m_buffer)
	{
		o.m_device = VK_NULL_HANDLE;
		o.m_pool = VK_NULL_HANDLE;
		o.m_buffer = VK_NULL_HANDLE;
	}

	vk_command_buffer& operator=(vk_command_buffer&& o) noexcept
	{
		if (this != &o) {
			this->free();
			this->m_device = o.m_device;
			this->m_pool = o.m_pool;
			this->m_buffer = o.m_buffer;
			o.m_device = VK_NULL_HANDLE;
			o.m_pool = VK_NULL_HANDLE;
			o.m_buffer = VK_NULL_HANDLE;
		}
		return *this;
	}

	~vk_command_buffer()
	{
		this->free();
	}

	// the owned command buffer (VK_NULL_HANDLE if none is owned)
	VkCommandBuffer get() const noexcept
	{
		return this->m_buffer;
	}

	explicit operator bool() const noexcept
	{
		return this->m_buffer != VK_NULL_HANDLE;
	}

	// free the currently owned command buffer (if any) back to its pool and adopt
	// the given one
	void reset(VkDevice device, VkCommandPool pool, VkCommandBuffer buffer = VK_NULL_HANDLE)
	{
		this->free();
		this->m_device = device;
		this->m_pool = pool;
		this->m_buffer = buffer;
	}

private:
	// free the owned command buffer back to the pool; the result is ignored, because
	// freeing can only fail with invalid handles (and an exception must not escape a destructor)
	void free() noexcept
	{
		if (this->m_buffer != VK_NULL_HANDLE) {
			vkFreeCommandBuffers(this->m_device, this->m_pool, 1, &this->m_buffer);
			this->m_device = VK_NULL_HANDLE;
			this->m_pool = VK_NULL_HANDLE;
			this->m_buffer = VK_NULL_HANDLE;
		}
	}

	VkDevice m_device = VK_NULL_HANDLE;
	VkCommandPool m_pool = VK_NULL_HANDLE;
	VkCommandBuffer m_buffer = VK_NULL_HANDLE;
};

/**
 * @brief Owning RAII wrapper for a descriptor set allocated from a descriptor pool.
 *
 * The descriptor set is freed back to the pool (vkFreeDescriptorSets) when the
 * wrapper is destroyed or reassigned. Move-only.
 */
class vk_descriptor_set
{
public:
	vk_descriptor_set() = default;

	vk_descriptor_set(VkDevice device, VkDescriptorPool pool, VkDescriptorSet set) :
		m_device(device),
		m_pool(pool),
		m_set(set)
	{}

	vk_descriptor_set(const vk_descriptor_set&) = delete;
	vk_descriptor_set& operator=(const vk_descriptor_set&) = delete;

	vk_descriptor_set(vk_descriptor_set&& o) noexcept :
		m_device(o.m_device),
		m_pool(o.m_pool),
		m_set(o.m_set)
	{
		o.m_device = VK_NULL_HANDLE;
		o.m_pool = VK_NULL_HANDLE;
		o.m_set = VK_NULL_HANDLE;
	}

	vk_descriptor_set& operator=(vk_descriptor_set&& o) noexcept
	{
		if (this != &o) {
			this->free();
			this->m_device = o.m_device;
			this->m_pool = o.m_pool;
			this->m_set = o.m_set;
			o.m_device = VK_NULL_HANDLE;
			o.m_pool = VK_NULL_HANDLE;
			o.m_set = VK_NULL_HANDLE;
		}
		return *this;
	}

	~vk_descriptor_set()
	{
		this->free();
	}

	// the owned descriptor set (VK_NULL_HANDLE if none is owned)
	VkDescriptorSet get() const noexcept
	{
		return this->m_set;
	}

	explicit operator bool() const noexcept
	{
		return this->m_set != VK_NULL_HANDLE;
	}

	// free the currently owned descriptor set (if any) back to its pool and adopt
	// the given one
	void reset(VkDevice device, VkDescriptorPool pool, VkDescriptorSet set = VK_NULL_HANDLE)
	{
		this->free();
		this->m_device = device;
		this->m_pool = pool;
		this->m_set = set;
	}

private:
	// free the owned descriptor set back to the pool; the result is ignored, because
	// freeing can only fail with invalid handles (and an exception must not escape a destructor)
	void free() noexcept
	{
		if (this->m_set != VK_NULL_HANDLE) {
			vkFreeDescriptorSets(this->m_device, this->m_pool, 1, &this->m_set);
			this->m_device = VK_NULL_HANDLE;
			this->m_pool = VK_NULL_HANDLE;
			this->m_set = VK_NULL_HANDLE;
		}
	}

	VkDevice m_device = VK_NULL_HANDLE;
	VkDescriptorPool m_pool = VK_NULL_HANDLE;
	VkDescriptorSet m_set = VK_NULL_HANDLE;
};

/**
 * @brief Owning RAII wrapper for a buffer together with its device memory
 * (and an optional persistent host mapping of the memory).
 *
 * The buffer is destroyed before its memory is freed. If the memory is
 * persistently mapped, it is unmapped first. Move-only.
 */
class vk_buffer_with_memory
{
public:
	vk_buffer_with_memory() = default;

	vk_buffer_with_memory(const vk_buffer_with_memory&) = delete;
	vk_buffer_with_memory& operator=(const vk_buffer_with_memory&) = delete;

	vk_buffer_with_memory(vk_buffer_with_memory&& o) noexcept :
		buffer(std::move(o.buffer)),
		memory(std::move(o.memory)),
		mapped(o.mapped)
	{
		o.mapped = nullptr;
	}

	vk_buffer_with_memory& operator=(vk_buffer_with_memory&& o) noexcept
	{
		if (this != &o) {
			this->release_all();
			this->buffer = std::move(o.buffer);
			this->memory = std::move(o.memory);
			this->mapped = o.mapped;
			o.mapped = nullptr;
		}
		return *this;
	}

	~vk_buffer_with_memory()
	{
		this->release_all();
	}

	// destroy the buffer, unmap and free the memory (if any)
	void release_all()
	{
		if (this->mapped != nullptr) {
			vkUnmapMemory(this->memory.get_device(), this->memory.get());
			this->mapped = nullptr;
		}
		this->buffer = vk_buffer();
		this->memory = vk_device_memory();
	}

	vk_buffer buffer;
	vk_device_memory memory;
	// the persistent host mapping of the memory (nullptr if the memory is not mapped)
	void* mapped = nullptr;
};

/**
 * @brief Owning RAII wrapper for an image together with its image view and
 * device memory.
 *
 * The handles are released in the reverse order of their creation: the image
 * view first (it references the image), then the image, then the memory is
 * freed. Move-only.
 */
class vk_image_resource
{
public:
	vk_image_resource() = default;

	vk_image_resource(const vk_image_resource&) = delete;
	vk_image_resource& operator=(const vk_image_resource&) = delete;

	vk_image_resource(vk_image_resource&& o) noexcept :
		image(std::move(o.image)),
		image_view(std::move(o.image_view)),
		memory(std::move(o.memory))
	{}

	vk_image_resource& operator=(vk_image_resource&& o) noexcept
	{
		if (this != &o) {
			this->release_all();
			this->image = std::move(o.image);
			this->image_view = std::move(o.image_view);
			this->memory = std::move(o.memory);
		}
		return *this;
	}

	~vk_image_resource()
	{
		this->release_all();
	}

	// release the image view, the image and the memory (in that order)
	void release_all()
	{
		this->image_view = vk_image_view();
		this->image = vk_image();
		this->memory = vk_device_memory();
	}

	vk_image image;
	vk_image_view image_view;
	vk_device_memory memory;
};

} // namespace ruis::render::vulkan