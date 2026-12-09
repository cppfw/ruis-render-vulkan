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

#include "texture_depth.hpp"

#include <utility>

#include "context.hpp"

using namespace ruis::render::vulkan;

texture_depth::texture_depth(
	utki::shared_ref<const ruis::render::factory> factory, //
	r4::vector2<uint32_t> dims
) :
	ruis::render::texture_depth(std::move(factory), dims)
{
	this->create_image();
}

texture_depth::~texture_depth()
{
	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast, "the renderer owns the object; the base-class reference comes from the ruis API")
	const auto& f = static_cast<const ruis::render::vulkan::factory&>(this->factory.get());
	// defer the destruction: the image may still be referenced by a context's
	// recorded-but-not-submitted command buffer (the ownership of the handles is
	// moved into the deferred destruction)
	f.defer_destroy(
		{.image_view = std::move(this->image_view), .image = std::move(this->image), .memory = std::move(this->memory)}
	);
}

void texture_depth::create_image()
{
	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast, "the renderer owns the object; the base-class reference comes from the ruis API")
	const auto& ctx = static_cast<const ruis::render::vulkan::factory&>(this->factory.get());

	const auto image_info = VkImageCreateInfo{
		.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
		.imageType = VK_IMAGE_TYPE_2D,
		.format = VK_FORMAT_D32_SFLOAT,
		.extent = {static_cast<uint32_t>(this->dims().x()), static_cast<uint32_t>(this->dims().y()), 1},
		.mipLevels = 1,
		.arrayLayers = 1,
		.samples = VK_SAMPLE_COUNT_1_BIT,
		.tiling = VK_IMAGE_TILING_OPTIMAL,
		.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
		.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
	};
	VkImage raw_image = VK_NULL_HANDLE;
	check_vk_result(vkCreateImage(ctx.device, &image_info, nullptr, &raw_image), "vkCreateImage");
	this->image.reset(ctx.device, raw_image);

	VkMemoryRequirements mem_reqs{};
	vkGetImageMemoryRequirements(ctx.device, this->image.get(), &mem_reqs);
	const auto alloc_info = VkMemoryAllocateInfo{
		.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
		.allocationSize = mem_reqs.size,
		.memoryTypeIndex = pick_device_local_memory_type(ctx.physical_device, mem_reqs)
	};
	VkDeviceMemory raw_memory = VK_NULL_HANDLE;
	check_vk_result(vkAllocateMemory(ctx.device, &alloc_info, nullptr, &raw_memory), "vkAllocateMemory");
	this->memory.reset(ctx.device, raw_memory);
	check_vk_result(vkBindImageMemory(ctx.device, this->image.get(), this->memory.get(), 0), "vkBindImageMemory");

	const auto view_info = VkImageViewCreateInfo{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = this->image.get(),
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = VK_FORMAT_D32_SFLOAT,
		.subresourceRange =
			{.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
							   .baseMipLevel = 0,
							   .levelCount = 1,
							   .baseArrayLayer = 0,
							   .layerCount = 1}
	};
	VkImageView raw_view = VK_NULL_HANDLE;
	check_vk_result(vkCreateImageView(ctx.device, &view_info, nullptr, &raw_view), "vkCreateImageView");
	this->image_view.reset(ctx.device, raw_view);
}
