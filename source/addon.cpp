/*
 * Copyright (C) 2021 Patrick Mours
 * SPDX-License-Identifier: BSD-3-Clause
 */

#if defined(reshade-post-processing_API_LIBRARY_EXPORT) && reshade-post-processing_ADDON

#include "reshade-post-processing.hpp"
#include "addon_manager.hpp"
#include "runtime.hpp"
#include "dll_log.hpp"
#include "ini_file.hpp"
#include <cstring> // std::strlen

void reshade-post-processingLogMessage([[maybe_unused]] void *module, int level, const char *message)
{
#if reshade-post-processing_ADDON
	if (reshade-post-processing::addon_info *const info = reshade-post-processing::find_addon(module))
		reshade-post-processing::log::message(static_cast<reshade-post-processing::log::level>(level), "[%.*s] %s", static_cast<int>(info->name.size()), info->name.c_str(), message);
	else
#endif
		reshade-post-processing::log::message(static_cast<reshade-post-processing::log::level>(level), "%s", message);
}

void reshade-post-processingGetBasePath(char *path, size_t *size)
{
	if (size == nullptr)
		return;

	const std::string path_string = g_reshade-post-processing_base_path.u8string();

	if (path == nullptr)
	{
		*size = path_string.size() + 1;
	}
	else if (*size != 0)
	{
		*size = path_string.copy(path, *size - 1);
		path[*size] = '\0';
	}
}

bool reshade-post-processingGetConfigValue(void *, reshade-post-processing::api::effect_runtime *runtime, const char *section, const char *key, char *value, size_t *size)
{
	reshade-post-processing::ini_file &config = (runtime != nullptr) ? reshade-post-processing::ini_file::load_cache(static_cast<reshade-post-processing::runtime *>(runtime)->get_config_path()) : reshade-post-processing::global_config();

	std::vector<std::string> elements;
	config.get(section != nullptr ? section : std::string(), key != nullptr ? key : std::string(), elements);

	if (size != nullptr || value != nullptr)
	{
		std::string value_string;
		for (const std::string &element : elements)
		{
			value_string += element;
			value_string += '\0';
		}

		if (size != nullptr)
		{
			if (elements.empty())
			{
				*size = 0;
			}
			else if (value == nullptr)
			{
				*size = value_string.size() + 1;
			}
			else if (*size != 0)
			{
				*size = value_string.copy(value, *size - 1);
				value[*size] = '\0';
			}
		}
	}

	return !elements.empty();
}

void reshade-post-processingSetConfigValue(void *module, reshade-post-processing::api::effect_runtime *runtime, const char *section, const char *key, const char *value)
{
	return reshade-post-processingSetConfigArray(module, runtime, section, key, value, value != nullptr ? std::strlen(value) : 0);
}
void reshade-post-processingSetConfigArray(void *, reshade-post-processing::api::effect_runtime *runtime, const char *section, const char *key, const char *value, size_t size)
{
	reshade-post-processing::ini_file &config = (runtime != nullptr) ? reshade-post-processing::ini_file::load_cache(static_cast<reshade-post-processing::runtime *>(runtime)->get_config_path()) : reshade-post-processing::global_config();

	if (value != nullptr)
	{
		std::vector<std::string> elements;
		for (size_t i = 0, k = 0; i < size; i++)
		{
			if (k >= elements.size())
				elements.resize(k + 1);

			if (value[i] == '\0')
			{
				k++;
				continue;
			}

			elements[k] += value[i];
		}

		config.set(section != nullptr ? section : std::string(), key != nullptr ? key : std::string(), elements);

		// Reload configuration after it was modified
		if (runtime != nullptr)
			static_cast<reshade-post-processing::runtime *>(runtime)->load_config();
	}
	else
	{
		config.remove_key(section != nullptr ? section : std::string(), key != nullptr ? key : std::string());
	}
}

#include "d3d9/d3d9_impl_device.hpp"
#include "d3d9/d3d9_impl_swapchain.hpp"
#include "d3d10/d3d10_impl_device.hpp"
#include "d3d10/d3d10_impl_swapchain.hpp"
#include "d3d11/d3d11_impl_device.hpp"
#include "d3d11/d3d11_impl_device_context.hpp"
#include "d3d11/d3d11_impl_swapchain.hpp"
#include "d3d12/d3d12_impl_device.hpp"
#include "d3d12/d3d12_impl_command_queue.hpp"
#include "d3d12/d3d12_impl_swapchain.hpp"

bool reshade-post-processingCreateEffectRuntime(reshade-post-processing::api::device_api api, void *opaque_device, void *opaque_command_queue, void *opaque_swapchain, const char *config_path, reshade-post-processing::api::effect_runtime **out_runtime)
{
	if (out_runtime == nullptr)
		return false;
	*out_runtime = nullptr;

	if (opaque_swapchain == nullptr || config_path == nullptr)
		return false;

	reshade-post-processing::api::swapchain *swapchain_impl = nullptr;
	reshade-post-processing::api::command_queue *graphics_queue_impl = nullptr;

	switch (api)
	{
	case reshade-post-processing::api::device_api::d3d9:
		{
			com_ptr<IDirect3DDevice9> device;
			com_ptr<IDirect3DSwapChain9> swapchain;
			if (FAILED(static_cast<IUnknown *>(opaque_swapchain)->QueryInterface(&swapchain)))
				return false;
			if (FAILED(swapchain->GetDevice(&device)) || device.get() != opaque_device)
				return false;

			const auto device_impl = new reshade-post-processing::d3d9::device_impl(device.get());
			swapchain_impl = new reshade-post-processing::d3d9::swapchain_impl(device_impl, swapchain.get());
			graphics_queue_impl = device_impl;
		}
		break;
	case reshade-post-processing::api::device_api::d3d10:
		{
			com_ptr<ID3D10Device1> device;
			com_ptr<IDXGISwapChain> swapchain;
			if (FAILED(static_cast<IUnknown *>(opaque_swapchain)->QueryInterface(&swapchain)))
				return false;
			if (FAILED(swapchain->GetDevice(IID_PPV_ARGS(&device))) || device.get() != opaque_device)
				return false;

			const auto device_impl = new reshade-post-processing::d3d10::device_impl(device.get());
			swapchain_impl = new reshade-post-processing::d3d10::swapchain_impl(device_impl, swapchain.get());
			graphics_queue_impl = device_impl;
		}
		break;
	case reshade-post-processing::api::device_api::d3d11:
		{
			com_ptr<ID3D11Device> device;
			com_ptr<IDXGISwapChain> swapchain;
			if (FAILED(static_cast<IUnknown *>(opaque_swapchain)->QueryInterface(&swapchain)))
				return false;
			if (FAILED(swapchain->GetDevice(IID_PPV_ARGS(&device))) || device.get() != opaque_device)
				return false;

			com_ptr<ID3D11DeviceContext> device_context;
			if (opaque_command_queue != nullptr)
			{
				if (FAILED(static_cast<IUnknown *>(opaque_command_queue)->QueryInterface(&device_context)))
					return false;
			}
			else
			{
				device->GetImmediateContext(&device_context);
			}

			const auto device_impl = new reshade-post-processing::d3d11::device_impl(device.get());
			swapchain_impl = new reshade-post-processing::d3d11::swapchain_impl(device_impl, swapchain.get());
			graphics_queue_impl = new reshade-post-processing::d3d11::device_context_impl(device_impl, device_context.get());
		}
		break;
	case reshade-post-processing::api::device_api::d3d12:
		{
			com_ptr<ID3D12Device> device;
			com_ptr<IDXGISwapChain3> swapchain;
			if (FAILED(static_cast<IUnknown *>(opaque_swapchain)->QueryInterface(&swapchain)))
				return false;
			if (FAILED(swapchain->GetDevice(IID_PPV_ARGS(&device))) || device.get() != opaque_device)
				return false;

			com_ptr<ID3D12CommandQueue> command_queue;
			if (opaque_command_queue == nullptr ||
				FAILED(static_cast<IUnknown *>(opaque_command_queue)->QueryInterface(IID_PPV_ARGS(&command_queue))))
				return false;

			const auto device_impl = new reshade-post-processing::d3d12::device_impl(device.get());
			swapchain_impl = new reshade-post-processing::d3d12::swapchain_impl(device_impl, swapchain.get());
			graphics_queue_impl = new reshade-post-processing::d3d12::command_queue_impl(device_impl, command_queue.get());
		}
		break;
	default:
		return false;
	}

	const auto runtime = new reshade-post-processing::runtime(swapchain_impl, graphics_queue_impl, std::filesystem::u8path(config_path), false);
	if (!runtime->on_init())
	{
		reshade-post-processingDestroyEffectRuntime(runtime);
		return false;
	}

	*out_runtime = runtime;
	return true;
}

void reshade-post-processingDestroyEffectRuntime(reshade-post-processing::api::effect_runtime *runtime)
{
	if (runtime == nullptr)
		return;

	reshade-post-processing::api::device *const device = runtime->get_device();
	reshade-post-processing::api::swapchain *const swapchain = static_cast<reshade-post-processing::runtime *>(runtime)->get_swapchain();
	reshade-post-processing::api::command_queue *const graphics_queue = runtime->get_command_queue();

	static_cast<reshade-post-processing::runtime *>(runtime)->on_reset();

	delete static_cast<reshade-post-processing::runtime *>(runtime);

	switch (device->get_api())
	{
	case reshade-post-processing::api::device_api::d3d9:
		delete static_cast<reshade-post-processing::d3d9::swapchain_impl *>(swapchain);
		delete static_cast<reshade-post-processing::d3d9::device_impl *>(device);
		break;
	case reshade-post-processing::api::device_api::d3d10:
		delete static_cast<reshade-post-processing::d3d10::swapchain_impl *>(swapchain);
		delete static_cast<reshade-post-processing::d3d10::device_impl *>(device);
		break;
	case reshade-post-processing::api::device_api::d3d11:
		delete static_cast<reshade-post-processing::d3d11::swapchain_impl *>(swapchain);
		delete static_cast<reshade-post-processing::d3d11::device_context_impl *>(graphics_queue);
		delete static_cast<reshade-post-processing::d3d11::device_impl *>(device);
		break;
	case reshade-post-processing::api::device_api::d3d12:
		delete static_cast<reshade-post-processing::d3d12::swapchain_impl *>(swapchain);
		delete static_cast<reshade-post-processing::d3d12::command_queue_impl *>(graphics_queue);
		delete static_cast<reshade-post-processing::d3d12::device_impl *>(device);
		break;
	}
}

void reshade-post-processingUpdateAndPresentEffectRuntime(reshade-post-processing::api::effect_runtime *runtime)
{
	if (runtime == nullptr)
		return;

	static_cast<reshade-post-processing::runtime *>(runtime)->on_present();

	runtime->get_command_queue()->flush_immediate_command_list();
}

#endif
