/*
 * Copyright (C) 2014 Hugh Bailey
 * Copyright (C) 2022 Patrick Mours
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * Adapted from https://github.com/obsproject/obs-studio/blob/master/plugins/win-capture/graphics-hook/d3d11-capture.cpp
 */

#include <imgui.h>
#include <reshade-post-processing.hpp>
#include "obs_hook_info.hpp"

struct capture_data
{
	uint32_t cx;
	uint32_t cy;
	reshade-post-processing::api::format format;
	bool using_shtex;
	bool multisampled;

	union
	{
		/* shared texture */
		struct
		{
			shtex_data *shtex_info;
			reshade-post-processing::api::resource texture;
			HANDLE handle;
		} shtex;
		/* shared memory */
		struct
		{
			reshade-post-processing::api::resource copy_surfaces[NUM_BUFFERS];
			bool texture_ready[NUM_BUFFERS];
			bool texture_mapped[NUM_BUFFERS];
			uint32_t pitch;
			shmem_data *shmem_info;
			int cur_tex;
			int copy_wait;
		} shmem;
	};
} data;

static bool s_before_effects = false;

static bool capture_impl_init(reshade-post-processing::api::device *device, const reshade-post-processing::api::resource_desc &desc, void *window)
{
	data.format = reshade-post-processing::api::format_to_default_typed(desc.texture.format, 0);
	data.multisampled = desc.texture.samples > 1;
	data.cx = desc.texture.width;
	data.cy = desc.texture.height;

	const reshade-post-processing::api::resource_usage copy_state = data.multisampled ? reshade-post-processing::api::resource_usage::resolve_dest : reshade-post-processing::api::resource_usage::copy_dest;

	// Using shared texture with OBS only works in Direct3D 10/11
	if ((device->get_api() == reshade-post-processing::api::device_api::d3d10 || device->get_api() == reshade-post-processing::api::device_api::d3d11) && !global_hook_info->force_shmem)
	{
		data.using_shtex = true;

		if (!device->create_resource(
				reshade-post-processing::api::resource_desc(data.cx, data.cy, 1, 1, data.format, 1, reshade-post-processing::api::memory_heap::default_, reshade-post-processing::api::resource_usage::shader_resource | copy_state, reshade-post-processing::api::resource_flags::shared),
				nullptr,
				copy_state,
				&data.shtex.texture,
				&data.shtex.handle))
			return false;

		data.format = device->get_resource_desc(data.shtex.texture).texture.format;

		if (!capture_init_shtex(data.shtex.shtex_info, window, data.cx, data.cy, static_cast<uint32_t>(data.format), false, (uintptr_t)data.shtex.handle))
			return false;
	}
	else
	{
		data.using_shtex = false;

		for (int i = 0; i < NUM_BUFFERS; i++)
		{
			if (!device->create_resource(
					reshade-post-processing::api::resource_desc(data.cx, data.cy, 1, 1, data.format, 1, reshade-post-processing::api::memory_heap::readback, copy_state),
					nullptr,
					copy_state,
					&data.shmem.copy_surfaces[i]))
				return false;
		}

		// It is possible for the device to fall back to a different underlying texture format, so fetch the one actually used by the created resource now
		data.format = device->get_resource_desc(data.shmem.copy_surfaces[0]).texture.format;

		reshade-post-processing::api::subresource_data mapped;
		if (device->map_texture_region(data.shmem.copy_surfaces[0], 0, nullptr, reshade-post-processing::api::map_access::read_only, &mapped))
		{
			data.shmem.pitch = mapped.row_pitch;
			device->unmap_texture_region(data.shmem.copy_surfaces[0], 0);
		}

		if (!capture_init_shmem(data.shmem.shmem_info, window, data.cx, data.cy, data.shmem.pitch, static_cast<uint32_t>(data.format), false))
			return false;
	}

	return true;
}
static void capture_impl_free(reshade-post-processing::api::device *device)
{
	capture_free();

	if (data.using_shtex)
	{
		device->destroy_resource(data.shtex.texture);
	}
	else
	{
		for (int i = 0; i < NUM_BUFFERS; i++)
		{
			if (data.shmem.copy_surfaces[i] == 0)
				continue;

			if (data.shmem.texture_mapped[i])
				device->unmap_texture_region(data.shmem.copy_surfaces[i], 0);

			device->destroy_resource(data.shmem.copy_surfaces[i]);
		}
	}

	memset(&data, 0, sizeof(data));
}

static void capture_impl_shtex(reshade-post-processing::api::command_queue *queue, reshade-post-processing::api::resource back_buffer, reshade-post-processing::api::resource_usage back_buffer_state)
{
	reshade-post-processing::api::command_list *cmd_list = queue->get_immediate_command_list();

	if (data.multisampled)
	{
		cmd_list->barrier(back_buffer, back_buffer_state, reshade-post-processing::api::resource_usage::resolve_source);
		cmd_list->resolve_texture_region(back_buffer, 0, nullptr, data.shtex.texture, 0, 0, 0, 0, data.format);
		cmd_list->barrier(back_buffer, reshade-post-processing::api::resource_usage::resolve_source, back_buffer_state);
	}
	else
	{
		cmd_list->barrier(back_buffer, back_buffer_state, reshade-post-processing::api::resource_usage::copy_source);
		cmd_list->copy_resource(back_buffer, data.shtex.texture);
		cmd_list->barrier(back_buffer, reshade-post-processing::api::resource_usage::copy_source, back_buffer_state);
	}
}
static void capture_impl_shmem(reshade-post-processing::api::command_queue *queue, reshade-post-processing::api::resource back_buffer, reshade-post-processing::api::resource_usage back_buffer_state)
{
	reshade-post-processing::api::device *device = queue->get_device();
	reshade-post-processing::api::command_list *cmd_list = queue->get_immediate_command_list();

	int next_tex = (data.shmem.cur_tex + 1) % NUM_BUFFERS;

	if (data.shmem.texture_ready[next_tex])
	{
		data.shmem.texture_ready[next_tex] = false;

		reshade-post-processing::api::subresource_data mapped;
		if (device->map_texture_region(data.shmem.copy_surfaces[next_tex], 0, nullptr, reshade-post-processing::api::map_access::read_only, &mapped))
		{
			data.shmem.texture_mapped[next_tex] = true;
			shmem_copy_data(next_tex, mapped.data);
		}
	}

	if (data.shmem.copy_wait < NUM_BUFFERS - 1)
	{
		data.shmem.copy_wait++;
	}
	else
	{
		if (shmem_texture_data_lock(data.shmem.cur_tex))
		{
			device->unmap_texture_region(data.shmem.copy_surfaces[data.shmem.cur_tex], 0);
			data.shmem.texture_mapped[data.shmem.cur_tex] = false;
			shmem_texture_data_unlock(data.shmem.cur_tex);
		}

		if (data.multisampled)
		{
			cmd_list->barrier(back_buffer, back_buffer_state, reshade-post-processing::api::resource_usage::resolve_source);
			cmd_list->resolve_texture_region(back_buffer, 0, nullptr, data.shmem.copy_surfaces[data.shmem.cur_tex], 0, 0, 0, 0, data.format);
			cmd_list->barrier(back_buffer, reshade-post-processing::api::resource_usage::resolve_source, back_buffer_state);
		}
		else
		{
			cmd_list->barrier(back_buffer, back_buffer_state, reshade-post-processing::api::resource_usage::copy_source);
			cmd_list->copy_resource(back_buffer, data.shmem.copy_surfaces[data.shmem.cur_tex]);
			cmd_list->barrier(back_buffer, reshade-post-processing::api::resource_usage::copy_source, back_buffer_state);
		}

		data.shmem.texture_ready[data.shmem.cur_tex] = true;
	}

	data.shmem.cur_tex = next_tex;
}

static void capture_impl_frame(reshade-post-processing::api::effect_runtime *runtime, reshade-post-processing::api::resource_usage back_buffer_state)
{
	if (capture_ready())
	{
		const reshade-post-processing::api::resource back_buffer = runtime->get_current_back_buffer();

		if (data.using_shtex)
			capture_impl_shtex(runtime->get_command_queue(), back_buffer, back_buffer_state);
		else
			capture_impl_shmem(runtime->get_command_queue(), back_buffer, back_buffer_state);
	}
}

static void on_reshade-post-processing_begin_effects(reshade-post-processing::api::effect_runtime *runtime, reshade-post-processing::api::command_list *, reshade-post-processing::api::resource_view, reshade-post-processing::api::resource_view)
{
	if (!s_before_effects)
		return;

	capture_impl_frame(runtime, reshade-post-processing::api::resource_usage::render_target);
}

static void on_present(reshade-post-processing::api::effect_runtime *runtime)
{
	if (global_hook_info == nullptr)
		return;

	if (capture_should_stop())
	{
		runtime->get_command_queue()->wait_idle();

		capture_impl_free(runtime->get_device());
	}

	if (capture_should_init())
		capture_impl_init(runtime->get_device(), runtime->get_device()->get_resource_desc(runtime->get_back_buffer(0)), runtime->get_hwnd());

	if (!s_before_effects)
		capture_impl_frame(runtime, reshade-post-processing::api::resource_usage::present);
}

static void on_destroy(reshade-post-processing::api::effect_runtime *runtime)
{
	if (global_hook_info == nullptr)
		return;

	capture_impl_free(runtime->get_device());
}

static void draw_settings(reshade-post-processing::api::effect_runtime *)
{
	ImGui::Checkbox("Send before effects", &s_before_effects);
}

extern "C" __declspec(dllexport) const char *NAME = "OBS Capture";
extern "C" __declspec(dllexport) const char *DESCRIPTION = "An OBS capture driver which overrides the one OBS ships with to be able to give more control over where in the frame to send images to OBS.";

extern "C" __declspec(dllexport) bool AddonInit(HMODULE addon_module, HMODULE reshade-post-processing_module)
{
	if (!reshade-post-processing::register_addon(addon_module, reshade-post-processing_module))
		return false;

	if (!hook_init())
	{
		reshade-post-processing::unregister_addon(addon_module, reshade-post-processing_module);
		return false;
	}

	reshade-post-processing::register_event<reshade-post-processing::addon_event::reshade-post-processing_begin_effects>(on_reshade-post-processing_begin_effects);
	reshade-post-processing::register_event<reshade-post-processing::addon_event::reshade-post-processing_present>(on_present);
	reshade-post-processing::register_event<reshade-post-processing::addon_event::destroy_effect_runtime>(on_destroy);

	reshade-post-processing::register_overlay(nullptr, draw_settings);

	return true;
}
extern "C" __declspec(dllexport) void AddonUninit(HMODULE addon_module, HMODULE reshade-post-processing_module)
{
	hook_free();

	reshade-post-processing::unregister_addon(addon_module, reshade-post-processing_module);
}
