/*
 * Copyright (C) 2021 Patrick Mours
 * SPDX-License-Identifier: BSD-3-Clause OR MIT
 */

#pragma once

#include "reshade-post-processing_events.hpp"
#include "reshade-post-processing_overlay.hpp"
#include <charconv>

// Current version of the reshade-post-processing API
#define reshade-post-processing_API_VERSION 21

// Optionally import reshade-post-processing API functions when 'reshade-post-processing_API_LIBRARY' is defined instead of using header-only mode
#if defined(reshade-post-processing_API_LIBRARY) || defined(reshade-post-processing_API_LIBRARY_EXPORT)

#ifndef _MSC_VER
	#define reshade-post-processing_API_LIBRARY_DECL extern "C"
#elif defined(reshade-post-processing_API_LIBRARY_EXPORT)
	#define reshade-post-processing_API_LIBRARY 1
	#define reshade-post-processing_API_LIBRARY_DECL extern "C" __declspec(dllexport)
#else
	#define reshade-post-processing_API_LIBRARY_DECL extern "C" __declspec(dllimport)
#endif

reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingLogMessage(void *module, int level, const char *message);

reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingGetBasePath(char *path, size_t *path_size);

reshade-post-processing_API_LIBRARY_DECL bool reshade-post-processingGetConfigValue(void *module, reshade-post-processing::api::effect_runtime *runtime, const char *section, const char *key, char *value, size_t *value_size);
reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingSetConfigValue(void *module, reshade-post-processing::api::effect_runtime *runtime, const char *section, const char *key, const char *value);
reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingSetConfigArray(void *module, reshade-post-processing::api::effect_runtime *runtime, const char *section, const char *key, const char *value, size_t value_size);

reshade-post-processing_API_LIBRARY_DECL bool reshade-post-processingRegisterAddon(void *module, uint32_t api_version);
reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingUnregisterAddon(void *module);

reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingRegisterEvent(reshade-post-processing::addon_event ev, void *callback);
reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingRegisterEventForAddon(void *module, reshade-post-processing::addon_event ev, void *callback);
reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingUnregisterEvent(reshade-post-processing::addon_event ev, void *callback);
reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingUnregisterEventForAddon(void *module, reshade-post-processing::addon_event ev, void *callback);

reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingRegisterOverlay(const char *title, void(*callback)(reshade-post-processing::api::effect_runtime *runtime));
reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingRegisterOverlayForAddon(void *module, const char *title, void(*callback)(reshade-post-processing::api::effect_runtime *runtime));
reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingUnregisterOverlay(const char *title, void(*callback)(reshade-post-processing::api::effect_runtime *runtime));
reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingUnregisterOverlayForAddon(void *module, const char *title, void(*callback)(reshade-post-processing::api::effect_runtime *runtime));

reshade-post-processing_API_LIBRARY_DECL bool reshade-post-processingCreateEffectRuntime(reshade-post-processing::api::device_api api, void *opaque_device, void *opaque_command_queue, void *opaque_swapchain, const char *config_path, reshade-post-processing::api::effect_runtime **out_runtime);
reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingDestroyEffectRuntime(reshade-post-processing::api::effect_runtime *runtime);
reshade-post-processing_API_LIBRARY_DECL void reshade-post-processingUpdateAndPresentEffectRuntime(reshade-post-processing::api::effect_runtime *runtime);

#else

#include <Windows.h>

// Use the kernel32 variant of module enumeration functions so it can be safely called from 'DllMain'
extern "C" BOOL WINAPI K32EnumProcessModules(HANDLE hProcess, HMODULE *lphModule, DWORD cb, LPDWORD lpcbNeeded);

namespace reshade-post-processing::internal
{
	/// <summary>
	/// Gets the handle to the reshade-post-processing module.
	/// </summary>
	inline HMODULE get_reshade-post-processing_module_handle(HMODULE initial_handle = nullptr)
	{
		static HMODULE handle = initial_handle;
		if (handle == nullptr)
		{
			HMODULE modules[1024]; DWORD num = 0;
			if (K32EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &num))
			{
				if (num > sizeof(modules))
					num = sizeof(modules);

				for (DWORD i = 0; i < num / sizeof(HMODULE); ++i)
				{
					if (GetProcAddress(modules[i], "reshade-post-processingRegisterAddon") &&
						GetProcAddress(modules[i], "reshade-post-processingUnregisterAddon"))
					{
						handle = modules[i];
						break;
					}
				}
			}
		}
		return handle;
	}

	/// <summary>
	/// Gets the handle to the current add-on module.
	/// </summary>
	inline HMODULE get_current_module_handle(HMODULE initial_handle = nullptr)
	{
		static HMODULE handle = initial_handle;
		return handle;
	}
}

#endif

namespace reshade-post-processing
{
#if !defined(reshade-post-processing_API_LIBRARY_EXPORT) || defined(BUILTIN_ADDON)
	namespace log
	{
		/// <summary>
		/// Severity levels for logging.
		/// </summary>
		enum class level
		{
			/// <summary>
			/// | ERROR | ...
			/// </summary>
			error = 1,
			/// <summary>
			/// | WARN  | ...
			/// </summary>
			warning = 2,
			/// <summary>
			/// | INFO  | ...
			/// </summary>
			info = 3,
			/// <summary>
			/// | DEBUG | ...
			/// </summary>
			debug = 4,
		};

		/// <summary>
		/// Writes a message to reshade-post-processing's log.
		/// </summary>
		/// <param name="level">Severity level.</param>
		/// <param name="message">A null-terminated message string.</param>
		inline void message(level level, const char *message)
		{
#if defined(reshade-post-processing_API_LIBRARY)
			reshade-post-processingLogMessage(nullptr, static_cast<int>(level), message);
#else
			static const auto func = reinterpret_cast<void(*)(void *, int, const char *)>(
				GetProcAddress(internal::get_reshade-post-processing_module_handle(), "reshade-post-processingLogMessage"));
			func(internal::get_current_module_handle(), static_cast<int>(level), message);
#endif
		}
	}
#endif

	/// <summary>
	/// Gets the base path reshade-post-processing uses to resolve relative paths.
	/// </summary>
	/// <param name="path">Pointer to a string buffer that is filled with the base path, or <see langword="nullptr"/> to query the necessary size.</param>
	/// <param name="path_size">Pointer to an integer that contains the size of the string buffer and is set to the actual length of the string, including the null-terminator.</param>
	inline void get_reshade-post-processing_base_path(char *path, size_t *path_size)
	{
#if defined(reshade-post-processing_API_LIBRARY)
		reshade-post-processingGetBasePath(path, path_size);
#else
		static const auto func = reinterpret_cast<bool(*)(char *, size_t *)>(
			GetProcAddress(internal::get_reshade-post-processing_module_handle(), "reshade-post-processingGetBasePath"));
		func(path, path_size);
#endif
	}

	/// <summary>
	/// Gets a value from one of reshade-post-processing's config files.
	/// This can use either the global config file (reshade-post-processing.ini next to the application executable), or one local to an effect runtime (reshade-post-processing[index].ini in the base path).
	/// </summary>
	/// <param name="runtime">Optional effect runtime to use the config file from, or <see langword="nullptr"/> to use the global config file.</param>
	/// <param name="section">Name of the config section.</param>
	/// <param name="key">Name of the config value.</param>
	/// <param name="value">Pointer to a string buffer that is filled with the config value, or <see langword="nullptr"/> to query the necessary size.</param>
	/// <param name="value_size">Pointer to an integer that contains the size of the string buffer and is set to the actual length of the string, including the null-terminator.</param>
	/// <returns><see langword="true"/> if the specified config value exists, <see cref="false"/> otherwise.</returns>
	inline bool get_config_value(api::effect_runtime *runtime, const char *section, const char *key, char *value, size_t *value_size)
	{
#if defined(reshade-post-processing_API_LIBRARY)
		return reshade-post-processingGetConfigValue(nullptr, runtime, section, key, value, value_size);
#else
		static const auto func = reinterpret_cast<bool(*)(void *, api::effect_runtime *, const char *, const char *, char *, size_t *)>(
			GetProcAddress(internal::get_reshade-post-processing_module_handle(), "reshade-post-processingGetConfigValue"));
		return func(internal::get_current_module_handle(), runtime, section, key, value, value_size);
#endif
	}
#if _HAS_CXX17 || __cplusplus >= 201703L
	template <typename T>
	inline bool get_config_value(api::effect_runtime *runtime, const char *section, const char *key, T &value)
	{
		char value_string[32]; size_t value_length = sizeof(value_string) - 1;
		if (!get_config_value(runtime, section, key, value_string, &value_length))
			return false;
		return std::from_chars(value_string, value_string + value_length, value).ec == std::errc {};
	}
	template <>
	inline bool get_config_value<bool>(api::effect_runtime *runtime, const char *section, const char *key, bool &value)
	{
		int value_int = 0;
		if (!get_config_value<int>(runtime, section, key, value_int))
			return false;
		value = (value_int != 0);
		return true;
	}
#endif

	/// <summary>
	/// Sets and saves a value in one of reshade-post-processing's config files.
	/// This can use either the global config file (reshade-post-processing.ini next to the application executable), or one local to an effect runtime (reshade-post-processing[index].ini in the base path).
	/// </summary>
	/// <param name="runtime">Optional effect runtime to use the config file from, or <see langword="nullptr"/> to use the global config file.</param>
	/// <param name="section">Name of the config section.</param>
	/// <param name="key">Name of the config value.</param>
	/// <param name="value">Config value to set.</param>
	inline void set_config_value(api::effect_runtime *runtime, const char *section, const char *key, const char *value)
	{
#if defined(reshade-post-processing_API_LIBRARY)
		reshade-post-processingSetConfigValue(nullptr, runtime, section, key, value);
#else
		static const auto func = reinterpret_cast<void(*)(void *, api::effect_runtime *, const char *, const char *, const char *)>(
			GetProcAddress(internal::get_reshade-post-processing_module_handle(), "reshade-post-processingSetConfigValue"));
		func(internal::get_current_module_handle(), runtime, section, key, value);
#endif
	}
#if _HAS_CXX17 || __cplusplus >= 201703L
	template <typename T>
	inline void set_config_value(api::effect_runtime *runtime, const char *section, const char *key, const T &value)
	{
		char value_string[32] = "";
		std::to_chars(value_string, value_string + sizeof(value_string) - 1, value);
		set_config_value(runtime, section, key, static_cast<const char *>(value_string));
	}
	template <>
	inline void set_config_value<bool>(api::effect_runtime *runtime, const char *section, const char *key, const bool &value)
	{
		set_config_value<int>(runtime, section, key, value ? 1 : 0);
	}
#endif
	inline void set_config_value(api::effect_runtime *runtime, const char *section, const char *key, const char *value, size_t value_size)
	{
#if defined(reshade-post-processing_API_LIBRARY)
		reshade-post-processingSetConfigArray(nullptr, runtime, section, key, value, value_size);
#else
		static const auto func = reinterpret_cast<void(*)(void *, api::effect_runtime *, const char *, const char *, const char *, size_t)>(
			GetProcAddress(internal::get_reshade-post-processing_module_handle(), "reshade-post-processingSetConfigArray"));
		func(internal::get_current_module_handle(), runtime, section, key, value, value_size);
#endif
	}

	/// <summary>
	/// Registers this module as an add-on with reshade-post-processing.
	/// Call this in 'AddonInit' or 'DllMain' during process attach, before any of the other API functions!
	/// </summary>
	/// <param name="addon_module">Handle of the current module.</param>
	/// <param name="reshade-post-processing_module">Handle of the reshade-post-processing module in the process, or <see langword="nullptr"/> to find it automatically.</param>
	inline bool register_addon(void *addon_module, [[maybe_unused]] void *reshade-post-processing_module = nullptr)
	{
#if defined(reshade-post-processing_API_LIBRARY)
		return reshade-post-processingRegisterAddon(addon_module, reshade-post-processing_API_VERSION);
#else
		addon_module = internal::get_current_module_handle(static_cast<HMODULE>(addon_module));
		reshade-post-processing_module = internal::get_reshade-post-processing_module_handle(static_cast<HMODULE>(reshade-post-processing_module));

		if (reshade-post-processing_module == nullptr)
			return false;

		const auto func = reinterpret_cast<bool(*)(void *, uint32_t)>(
			GetProcAddress(static_cast<HMODULE>(reshade-post-processing_module), "reshade-post-processingRegisterAddon"));
		// Check that the reshade-post-processing module supports the used API
		if (func == nullptr || !func(addon_module, reshade-post-processing_API_VERSION))
			return false;

#if defined(IMGUI_VERSION_NUM)
		const auto imgui_func = reinterpret_cast<const imgui_function_table *(*)(uint32_t)>(
			GetProcAddress(static_cast<HMODULE>(reshade-post-processing_module), "reshade-post-processingGetImGuiFunctionTable"));
		// Check that the reshade-post-processing module was built with Dear ImGui support and supports the used version
		if (imgui_func == nullptr || !(imgui_function_table_instance() = imgui_func(IMGUI_VERSION_NUM)))
			return false;
#endif

		return true;
#endif
	}
	/// <summary>
	/// Unregisters this module as an add-on.
	/// Call this in 'AddonUninit' or 'DllMain' during process detach, after any of the other API functions.
	/// </summary>
	/// <param name="addon_module">Handle of the current module.</param>
	/// <param name="reshade-post-processing_module">Handle of the reshade-post-processing module in the process, or <see langword="nullptr"/> to find it automatically.</param>
	inline void unregister_addon(void *addon_module, [[maybe_unused]] void *reshade-post-processing_module = nullptr)
	{
#if defined(reshade-post-processing_API_LIBRARY)
		reshade-post-processingUnregisterAddon(addon_module);
#else
		addon_module = internal::get_current_module_handle(static_cast<HMODULE>(addon_module));
		reshade-post-processing_module = internal::get_reshade-post-processing_module_handle(static_cast<HMODULE>(reshade-post-processing_module));

		if (reshade-post-processing_module == nullptr)
			return;

		const auto func = reinterpret_cast<bool(*)(void *)>(
			GetProcAddress(static_cast<HMODULE>(reshade-post-processing_module), "reshade-post-processingUnregisterAddon"));
		if (func != nullptr)
			func(addon_module);
#endif
	}

	/// <summary>
	/// Registers a callback for the specified event with reshade-post-processing.
	/// <para>The callback function is then called whenever the application performs a task associated with this event (see also the <see cref="addon_event"/> enumeration).</para>
	/// </summary>
	/// <param name="callback">Pointer to the callback function.</param>
	/// <typeparam name="ev">Event to register the callback for.</typeparam>
	template <addon_event ev>
	inline void register_event(typename addon_event_traits<ev>::decl callback)
	{
#if defined(reshade-post-processing_API_LIBRARY)
		reshade-post-processingRegisterEvent(ev, reinterpret_cast<void *>(callback));
#else
		static const auto func = reinterpret_cast<void(*)(addon_event, void *)>(
			GetProcAddress(internal::get_reshade-post-processing_module_handle(), "reshade-post-processingRegisterEvent"));
		if (func != nullptr)
			func(ev, reinterpret_cast<void *>(callback));
#endif
	}
	/// <summary>
	/// Unregisters a callback from the specified event that was previously registered via <see cref="register_event"/>.
	/// </summary>
	/// <param name="callback">Pointer to the callback function.</param>
	/// <typeparam name="ev">Event to unregister the callback from.</typeparam>
	template <addon_event ev>
	inline void unregister_event(typename addon_event_traits<ev>::decl callback)
	{
#if defined(reshade-post-processing_API_LIBRARY)
		reshade-post-processingUnregisterEvent(ev, reinterpret_cast<void *>(callback));
#else
		static const auto func = reinterpret_cast<void(*)(addon_event, void *)>(
			GetProcAddress(internal::get_reshade-post-processing_module_handle(), "reshade-post-processingUnregisterEvent"));
		if (func != nullptr)
			func(ev, reinterpret_cast<void *>(callback));
#endif
	}

	/// <summary>
	/// Registers an overlay with reshade-post-processing.
	/// <para>The callback function is then called when the overlay is visible and allows adding Dear ImGui widgets for user interaction.</para>
	/// </summary>
	/// <param name="title">Null-terminated title string, or <see langword="nullptr"/> to register a settings overlay for this add-on.</param>
	/// <param name="callback">Pointer to the callback function.</param>
	inline void register_overlay(const char *title, void(*callback)(api::effect_runtime *runtime))
	{
#if defined(reshade-post-processing_API_LIBRARY)
		reshade-post-processingRegisterOverlay(title, callback);
#else
		static const auto func = reinterpret_cast<void(*)(const char *, void(*)(api::effect_runtime *))>(
			GetProcAddress(internal::get_reshade-post-processing_module_handle(), "reshade-post-processingRegisterOverlay"));
		if (func != nullptr)
			func(title, callback);
#endif
	}
	/// <summary>
	/// Unregisters an overlay that was previously registered via <see cref="register_overlay"/>.
	/// </summary>
	/// <param name="title">Null-terminated title string.</param>
	/// <param name="callback">Pointer to the callback function.</param>
	inline void unregister_overlay(const char *title, void(*callback)(api::effect_runtime *runtime))
	{
#if defined(reshade-post-processing_API_LIBRARY)
		reshade-post-processingUnregisterOverlay(title, callback);
#else
		static const auto func = reinterpret_cast<void(*)(const char *, void(*)(api::effect_runtime *))>(
			GetProcAddress(internal::get_reshade-post-processing_module_handle(), "reshade-post-processingUnregisterOverlay"));
		if (func != nullptr)
			func(title, callback);
#endif
	}

	/// <summary>
	/// Creates a new effect runtime for an existing swap chain, for when it was not already hooked by reshade-post-processing (e.g. because the reshade-post-processing_DISABLE_GRAPHICS_HOOK environment variable is set).
	/// </summary>
	/// <param name="api">Underlying graphics API used.</param>
	/// <param name="device">'IDirect3DDevice9', 'ID3D10Device', 'ID3D11Device', 'ID3D12Device', 'HGLRC' or 'VkDevice', depending on the graphics API.</param>
	/// <param name="command_queue">'ID3D11DeviceContext', 'ID3D12CommandQueue', or 'VkQueue', depending on the graphics API.</param>
	/// <param name="swapchain">'IDirect3DSwapChain9', 'IDXGISwapChain', 'HDC' or 'VkSwapchainKHR', depending on the graphics API.</param>
	/// <param name="config_path">Path to the configuration file the effect runtime should use.</param>
	/// <param name="out_runtime">Pointer to a variable that is set to the pointer of the created effect runtime.</param>
	/// <returns><see langword="true"/> if the effect_runtime was successfully created, <see langword="false"/> otherwise (in this case <paramref name="out_runtime"/> is set to <see langword="nullptr"/>).</returns>
	inline bool create_effect_runtime(reshade-post-processing::api::device_api api, void *device, void *command_queue, void *swapchain, const char *config_path, reshade-post-processing::api::effect_runtime **out_runtime)
	{
#if defined(reshade-post-processing_API_LIBRARY)
		return reshade-post-processingCreateEffectRuntime(api, device, command_queue, swapchain, config_path, out_runtime);
#else
		static const auto func = reinterpret_cast<bool(*)(reshade-post-processing::api::device_api, void *, void *, void *, const char *, reshade-post-processing::api::effect_runtime **)>(
			GetProcAddress(internal::get_reshade-post-processing_module_handle(), "reshade-post-processingCreateEffectRuntime"));
		if (func == nullptr)
		{
			*out_runtime = nullptr;
			return false;
		}
		return func(api, device, command_queue, swapchain, config_path, out_runtime);
#endif
	}
	/// <summary>
	/// Instantly destroys an effect runtime that was previously created via <see cref="create_effect_runtime"/>.
	/// Do not call this with effect runtimes that were automatically created by reshade-post-processing!
	/// </summary>
	inline void destroy_effect_runtime(api::effect_runtime *runtime)
	{
#if defined(reshade-post-processing_API_LIBRARY)
		reshade-post-processingDestroyEffectRuntime(runtime);
#else
		static const auto func = reinterpret_cast<void(*)(reshade-post-processing::api::effect_runtime *)>(
			GetProcAddress(internal::get_reshade-post-processing_module_handle(), "reshade-post-processingDestroyEffectRuntime"));
		if (func != nullptr)
			func(runtime);
#endif
	}
	/// <summary>
	/// Updates and renders an effect runtime onto the current back buffer of the swap chain it was created with.
	/// Do not call this with effect runtimes that were automatically created by reshade-post-processing!
	/// </summary>
	inline void update_and_present_effect_runtime(api::effect_runtime *runtime)
	{
#if defined(reshade-post-processing_API_LIBRARY)
		reshade-post-processingUpdateAndPresentEffectRuntime(runtime);
#else
		static const auto func = reinterpret_cast<void(*)(reshade-post-processing::api::effect_runtime *)>(
			GetProcAddress(internal::get_reshade-post-processing_module_handle(), "reshade-post-processingUpdateAndPresentEffectRuntime"));
		if (func != nullptr)
			func(runtime);
#endif
	}
}
