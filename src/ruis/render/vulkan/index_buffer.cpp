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

#include "index_buffer.hpp"

#include <cstring>
#include <utility>

#include "context.hpp"

using namespace ruis::render::vulkan;

index_buffer::index_buffer(
	utki::shared_ref<const ruis::render::factory> factory, //
	const void* data,
	size_t size_bytes,
	size_t size,
	VkIndexType index_type
) :
	ruis::render::index_buffer(std::move(factory)),
	index_type(index_type),
	elements_count(uint32_t(size)),
	byte_size(uint32_t(size_bytes))
{
	this->create_vk_buffer(data, size_bytes);
}

index_buffer::index_buffer(
	utki::shared_ref<const ruis::render::factory> factory, //
	utki::span<const uint16_t> indices
) :
	index_buffer(
		std::move(factory), //
		indices.data(),
		indices.size_bytes(),
		indices.size(),
		VK_INDEX_TYPE_UINT16
	)
{}

index_buffer::index_buffer(
	utki::shared_ref<const ruis::render::factory> factory, //
	utki::span<const uint32_t> indices
) :
	index_buffer(
		std::move(factory), //
		indices.data(),
		indices.size_bytes(),
		indices.size(),
		VK_INDEX_TYPE_UINT32
	)
{}

index_buffer::~index_buffer()
{
	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast, "the renderer owns the object; the base-class reference comes from the ruis API")
	const auto& f = static_cast<const ruis::render::vulkan::factory&>(this->factory.get());
	// defer the destruction: the buffer may still be referenced by a context's
	// recorded-but-not-submitted command buffer (the ownership of the handles is
	// moved into the deferred destruction)
	f.defer_destroy({.buffer = std::move(this->buffer), .memory = std::move(this->memory)});
}

void index_buffer::create_vk_buffer(const void* data, size_t size_bytes)
{
	if (size_bytes == 0) {
		return;
	}

	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast, "the renderer owns the object; the base-class reference comes from the ruis API")
	const auto& ctx = static_cast<const ruis::render::vulkan::factory&>(this->factory.get());

	const auto buffer_info = VkBufferCreateInfo{
		.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
		.size = this->byte_size,
		.usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE
	};
	VkBuffer raw_buffer = VK_NULL_HANDLE;
	check_vk_result(vkCreateBuffer(ctx.device, &buffer_info, nullptr, &raw_buffer), "vkCreateBuffer");
	this->buffer.reset(ctx.device, raw_buffer);

	VkMemoryRequirements mem_reqs{};
	vkGetBufferMemoryRequirements(ctx.device, this->buffer.get(), &mem_reqs);

	const auto alloc_info = VkMemoryAllocateInfo{
		.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
		.allocationSize = mem_reqs.size,
		.memoryTypeIndex = pick_host_visible_memory_type(ctx.physical_device, mem_reqs)
	};
	VkDeviceMemory raw_memory = VK_NULL_HANDLE;
	check_vk_result(vkAllocateMemory(ctx.device, &alloc_info, nullptr, &raw_memory), "vkAllocateMemory");
	this->memory.reset(ctx.device, raw_memory);
	check_vk_result(vkBindBufferMemory(ctx.device, this->buffer.get(), this->memory.get(), 0), "vkBindBufferMemory");

	void* mapped = nullptr;
	check_vk_result(vkMapMemory(ctx.device, this->memory.get(), 0, this->byte_size, 0, &mapped), "vkMapMemory");
	std::memcpy(mapped, data, size_bytes);
	vkUnmapMemory(ctx.device, this->memory.get());
}
