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

#include <ruis/render/texture_depth.hpp>
#include <vulkan/vulkan.h>

#include "raii.hpp"
#include "vulkan.hpp"

namespace ruis::render::vulkan {

class texture_depth : public ruis::render::texture_depth
{
public:
	// the depth image, its image view and its device memory (RAII-owned)
	vk_image image;
	vk_device_memory memory;
	vk_image_view image_view;

	texture_depth(
		utki::shared_ref<const ruis::render::factory> factory, //
		r4::vector2<uint32_t> dims
	);
	texture_depth(const texture_depth&) = delete;
	texture_depth& operator=(const texture_depth&) = delete;
	texture_depth(texture_depth&&) = delete;
	texture_depth& operator=(texture_depth&&) = delete;
	~texture_depth() override;

private:
	void create_image();
};

} // namespace ruis::render::vulkan
