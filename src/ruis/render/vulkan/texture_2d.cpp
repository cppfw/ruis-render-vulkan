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

#include "texture_2d.hpp"

#include <cstring>
#include <utility>
#include <vector>

#include "context.hpp"

using namespace ruis::render::vulkan;

namespace {
// fully opaque alpha value
constexpr uint8_t opaque_alpha = 255;
} // namespace

texture_2d::texture_2d(
	utki::shared_ref<const ruis::render::factory> factory, //
	rasterimage::format type,
	rasterimage::dimensioned::dimensions_type dims,
	const uint8_t* data,
	size_t data_size,
	ruis::render::factory::texture_2d_parameters params
) :
	ruis::render::texture_2d(
		std::move(factory), //
		dims
	),
	format(to_vk_format_8bit(type)), //
	ri_format(type) //
{
	this->create_image(dims);
	this->create_sampler(params);

	if (data != nullptr && data_size != 0) {
		// defer the upload until the swapchain is ready
		// convert the data to RGBA (4 bytes per pixel) for Vulkan
		const auto w = dims.x();
		const auto h = dims.y();
		const auto pixel_count = size_t(w) * size_t(h);
		this->deferred_data.reserve(pixel_count * 4);
		const auto data_span = utki::span<const uint8_t>(data, data_size);
		switch (type) {
			case rasterimage::format::rgba:
				this->deferred_data.assign(data_span.begin(), data_span.end());
				break;
			case rasterimage::format::rgb:
				for (size_t i = 0; i < pixel_count; ++i) {
					this->deferred_data.push_back(data_span[i * 3 + 0]);
					this->deferred_data.push_back(data_span[i * 3 + 1]);
					this->deferred_data.push_back(data_span[i * 3 + 2]);
					this->deferred_data.push_back(opaque_alpha);
				}
				break;
			case rasterimage::format::greya:
				for (size_t i = 0; i < pixel_count; ++i) {
					auto v = data_span[i * 2 + 0];
					auto a = data_span[i * 2 + 1];
					this->deferred_data.push_back(v);
					this->deferred_data.push_back(v);
					this->deferred_data.push_back(v);
					this->deferred_data.push_back(a);
				}
				break;
			case rasterimage::format::grey:
				for (size_t i = 0; i < pixel_count; ++i) {
					auto v = data_span[i];
					this->deferred_data.push_back(v);
					this->deferred_data.push_back(v);
					this->deferred_data.push_back(v);
					this->deferred_data.push_back(opaque_alpha);
				}
				break;
			default:
				this->deferred_data.assign(data_span.begin(), data_span.end());
				break;
		}
		// upload the texture to the GPU synchronously
		// NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast, "the factory is owned by the renderer; the base-class reference comes from the ruis API")
		static_cast<const ruis::render::vulkan::factory&>(this->factory.get()).upload_texture(this);
	} else {
		// no data: clear the image to transparent so that undefined GPU memory
		// does not produce garbage pixels
		// NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast, "the factory is owned by the renderer; the base-class reference comes from the ruis API")
		auto& vk_f = static_cast<const ruis::render::vulkan::factory&>(this->factory.get());
		vk_f.one_shot([&](VkCommandBuffer cmd) {
			const auto range = VkImageSubresourceRange{
				.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
				.baseMipLevel = 0,
				.levelCount = 1,
				.baseArrayLayer = 0,
				.layerCount = 1
			};
			const auto barrier = VkImageMemoryBarrier{
				.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
				.srcAccessMask = 0,
				.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
				.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
				.newLayout = VK_IMAGE_LAYOUT_GENERAL,
				.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				.image = this->image.get(),
				.subresourceRange = range
			};
			vkCmdPipelineBarrier(
				cmd,
				VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
				VK_PIPELINE_STAGE_TRANSFER_BIT,
				0,
				0,
				nullptr,
				0,
				nullptr,
				1,
				&barrier
			);
			const auto clear_color = VkClearColorValue{
				.float32 = {0.0f, 0.0f, 0.0f, 0.0f}
			};
			vkCmdClearColorImage(cmd, this->image.get(), VK_IMAGE_LAYOUT_GENERAL, &clear_color, 1, &range);
			const auto barrier2 = VkImageMemoryBarrier{
				.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
				.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
				.dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
				.oldLayout = VK_IMAGE_LAYOUT_GENERAL,
				.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
				.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				.image = this->image.get(),
				.subresourceRange = range
			};
			vkCmdPipelineBarrier(
				cmd,
				VK_PIPELINE_STAGE_TRANSFER_BIT,
				VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
				0,
				0,
				nullptr,
				0,
				nullptr,
				1,
				&barrier2
			);
		});
	}
}

VkDeviceSize texture_2d::staging_size() const
{
	if (this->deferred_data.empty()) {
		return 0;
	}
	const auto sz = this->deferred_data.size();
	return sz;
}

void texture_2d::record_upload_commands(VkCommandBuffer cmd, VkBuffer staging_buffer, VkDeviceSize offset)
{
	const auto w = static_cast<uint32_t>(this->dims().x());
	const auto h = static_cast<uint32_t>(this->dims().y());

	// transition to transfer dst
	const auto dst_barrier = VkImageMemoryBarrier{
		.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
		.srcAccessMask = 0,
		.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
		.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
		.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image = this->image.get(),
		.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}
	};
	vkCmdPipelineBarrier(
		cmd,
		VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
		VK_PIPELINE_STAGE_TRANSFER_BIT,
		0,
		0,
		nullptr,
		0,
		nullptr,
		1,
		&dst_barrier
	);

	// all textures use RGBA format (4 bytes per pixel), tightly packed
	const auto region = VkBufferImageCopy{
		.bufferOffset = offset,
		.bufferRowLength = 0, // 0 means tightly packed (use image width)
		.bufferImageHeight = h,
		.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
		.imageOffset = {0, 0, 0},
		.imageExtent = {w, h, 1}
	};
	vkCmdCopyBufferToImage(cmd, staging_buffer, this->image.get(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

	// transition to shader read-only
	const auto img_barrier = VkImageMemoryBarrier{
		.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
		.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
		.dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
		.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
		.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image = this->image.get(),
		.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}
	};
	vkCmdPipelineBarrier(
		cmd,
		VK_PIPELINE_STAGE_TRANSFER_BIT,
		VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
		0,
		0,
		nullptr,
		0,
		nullptr,
		1,
		&img_barrier
	);
}

texture_2d::~texture_2d()
{
	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast, "the factory is owned by the renderer; the base-class reference comes from the ruis API")
	const auto& f = static_cast<const ruis::render::vulkan::factory&>(this->factory.get());
	// defer the destruction: the sampler/image may still be referenced by a context's
	// recorded-but-not-submitted command buffer (the ownership of the handles is
	// moved into the deferred destruction)
	f.defer_destroy(
		{.sampler = std::move(this->sampler),
		 .image_view = std::move(this->image_view),
		 .image = std::move(this->image),
		 .memory = std::move(this->memory)}
	);
}

void texture_2d::create_image(rasterimage::dimensioned::dimensions_type dims)
{
	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast, "the factory is owned by the renderer; the base-class reference comes from the ruis API")
	const auto& ctx = static_cast<const ruis::render::vulkan::factory&>(this->factory.get());

	VkImageCreateInfo image_info{};
	image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	image_info.imageType = VK_IMAGE_TYPE_2D;
	image_info.format = this->format;
	image_info
		.extent = {.width = static_cast<uint32_t>(dims.x()), .height = static_cast<uint32_t>(dims.y()), .depth = 1};
	image_info.mipLevels = 1;
	image_info.arrayLayers = 1;
	image_info.samples = VK_SAMPLE_COUNT_1_BIT;
	image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
	image_info.usage =
		VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	VkImage raw_image = VK_NULL_HANDLE;
	check_vk_result(vkCreateImage(ctx.device, &image_info, nullptr, &raw_image), "vkCreateImage");
	this->image.reset(ctx.device, raw_image);

	VkMemoryRequirements mem_reqs{};
	vkGetImageMemoryRequirements(ctx.device, this->image.get(), &mem_reqs);
	const auto alloc_info = VkMemoryAllocateInfo{
		.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
		.allocationSize = mem_reqs.size,
		.memoryTypeIndex = pick_host_visible_memory_type(ctx.physical_device, mem_reqs)
	};
	VkDeviceMemory raw_memory = VK_NULL_HANDLE;
	check_vk_result(vkAllocateMemory(ctx.device, &alloc_info, nullptr, &raw_memory), "vkAllocateMemory");
	this->memory.reset(ctx.device, raw_memory);
	check_vk_result(vkBindImageMemory(ctx.device, this->image.get(), this->memory.get(), 0), "vkBindImageMemory");

	const auto view_info = VkImageViewCreateInfo{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = this->image.get(),
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = this->format,
		.components =
			{.r = VK_COMPONENT_SWIZZLE_IDENTITY,
						 .g = VK_COMPONENT_SWIZZLE_IDENTITY,
						 .b = VK_COMPONENT_SWIZZLE_IDENTITY,
						 .a = VK_COMPONENT_SWIZZLE_IDENTITY},
		.subresourceRange =
			{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
						 .baseMipLevel = 0,
						 .levelCount = 1,
						 .baseArrayLayer = 0,
						 .layerCount = 1}
	};
	VkImageView raw_view = VK_NULL_HANDLE;
	check_vk_result(vkCreateImageView(ctx.device, &view_info, nullptr, &raw_view), "vkCreateImageView");
	this->image_view.reset(ctx.device, raw_view);
}

void texture_2d::create_sampler(ruis::render::factory::texture_2d_parameters params)
{
	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast, "the factory is owned by the renderer; the base-class reference comes from the ruis API")
	const auto& ctx = static_cast<const ruis::render::vulkan::factory&>(this->factory.get());

	const auto sampler_info = VkSamplerCreateInfo{
		.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
		.magFilter =
			params.mag_filter == ruis::render::texture_2d::filter::linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST,
		.minFilter =
			params.min_filter == ruis::render::texture_2d::filter::linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST,
		.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
		.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
		.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
		.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
		.mipLodBias = 0.0f,
		.anisotropyEnable = VK_FALSE,
		.maxAnisotropy = 1.0f,
		.compareEnable = VK_FALSE,
		.compareOp = VK_COMPARE_OP_NEVER,
		.minLod = 0.0f,
		.maxLod = 0.0f,
		.borderColor = VK_BORDER_COLOR_INT_TRANSPARENT_BLACK,
		.unnormalizedCoordinates = VK_FALSE
	};
	VkSampler raw_sampler = VK_NULL_HANDLE;
	check_vk_result(vkCreateSampler(ctx.device, &sampler_info, nullptr, &raw_sampler), "vkCreateSampler");
	this->sampler.reset(ctx.device, raw_sampler);
}
