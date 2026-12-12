/*
 * Copyright (C) 2014 Patrick Mours
 * SPDX-License-Identifier: BSD-3-Clause OR MIT
 */

#include "vulkan_hooks.hpp"
#include "vulkan_impl_device.hpp"
#ifdef reshade-post-processing_TEST_APPLICATION
#include "hook_manager.hpp"
#endif
#include "lockfree_linear_map.hpp"
#include <cstring> // std::strcmp

extern lockfree_linear_map<void *, vulkan_instance, 16> g_vulkan_instances;
extern lockfree_linear_map<void *, reshade-post-processing::vulkan::device_impl *, 8> g_vulkan_devices;

PFN_vkVoidFunction VKAPI_CALL vkGetDeviceProcAddr(VkDevice device, const char *pName)
{
	if (pName == nullptr || pName[0] != 'v' || pName[1] != 'k')
		return nullptr;
	const char *name_without_prefix = pName + 2;

#define reshade-post-processing_VULKAN_HOOK_PROC(name) \
	if (0 == std::strcmp(name_without_prefix, #name)) \
		return reinterpret_cast<PFN_vkVoidFunction>(vk##name)
#define reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(name, suffix) \
	if (0 == std::strcmp(name_without_prefix, #name #suffix) && g_vulkan_devices.at(dispatch_key_from_handle(device))->_dispatch_table.name != nullptr) \
		return reinterpret_cast<PFN_vkVoidFunction>(vk##name)

	// The Vulkan loader gets the 'vkDestroyDevice' function from the device dispatch table
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyDevice);

#if VK_VERSION_1_0
#if reshade-post-processing_ADDON
	reshade-post-processing_VULKAN_HOOK_PROC(QueueSubmit);
	reshade-post-processing_VULKAN_HOOK_PROC(BindBufferMemory);
	reshade-post-processing_VULKAN_HOOK_PROC(BindImageMemory);
	reshade-post-processing_VULKAN_HOOK_PROC(CreateQueryPool);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyQueryPool);
#endif
#if reshade-post-processing_ADDON >= 2
	reshade-post-processing_VULKAN_HOOK_PROC(GetQueryPoolResults);
#endif
#if reshade-post-processing_ADDON
	reshade-post-processing_VULKAN_HOOK_PROC(CreateBuffer);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyBuffer);
	reshade-post-processing_VULKAN_HOOK_PROC(CreateBufferView);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyBufferView);
	reshade-post-processing_VULKAN_HOOK_PROC(CreateImage);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyImage);
	reshade-post-processing_VULKAN_HOOK_PROC(CreateImageView);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyImageView);
#endif
#if reshade-post-processing_ADDON >= 2
	reshade-post-processing_VULKAN_HOOK_PROC(CreateShaderModule);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyShaderModule);
	reshade-post-processing_VULKAN_HOOK_PROC(CreateGraphicsPipelines);
	reshade-post-processing_VULKAN_HOOK_PROC(CreateComputePipelines);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyPipeline);
	reshade-post-processing_VULKAN_HOOK_PROC(CreatePipelineLayout);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyPipelineLayout);
#endif
#if reshade-post-processing_ADDON
	reshade-post-processing_VULKAN_HOOK_PROC(CreateSampler);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroySampler);
#endif
#if reshade-post-processing_ADDON >= 2
	reshade-post-processing_VULKAN_HOOK_PROC(CreateDescriptorSetLayout);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyDescriptorSetLayout);
	reshade-post-processing_VULKAN_HOOK_PROC(CreateDescriptorPool);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyDescriptorPool);
	reshade-post-processing_VULKAN_HOOK_PROC(ResetDescriptorPool);
	reshade-post-processing_VULKAN_HOOK_PROC(AllocateDescriptorSets);
	reshade-post-processing_VULKAN_HOOK_PROC(FreeDescriptorSets);
	reshade-post-processing_VULKAN_HOOK_PROC(UpdateDescriptorSets);
#endif
#if reshade-post-processing_ADDON
	reshade-post-processing_VULKAN_HOOK_PROC(CreateFramebuffer);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyFramebuffer);
	reshade-post-processing_VULKAN_HOOK_PROC(CreateRenderPass);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyRenderPass);

	reshade-post-processing_VULKAN_HOOK_PROC(AllocateCommandBuffers);
	reshade-post-processing_VULKAN_HOOK_PROC(FreeCommandBuffers);
	reshade-post-processing_VULKAN_HOOK_PROC(BeginCommandBuffer);
	reshade-post-processing_VULKAN_HOOK_PROC(EndCommandBuffer);
#endif
#if reshade-post-processing_ADDON >= 2
	reshade-post-processing_VULKAN_HOOK_PROC(CmdBindPipeline);
#endif
#if reshade-post-processing_ADDON
	reshade-post-processing_VULKAN_HOOK_PROC(CmdSetViewport);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdSetScissor);
#endif
#if reshade-post-processing_ADDON >= 2
	reshade-post-processing_VULKAN_HOOK_PROC(CmdSetDepthBias);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdSetBlendConstants);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdSetStencilCompareMask);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdSetStencilWriteMask);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdSetStencilReference);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdBindDescriptorSets);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdBindIndexBuffer);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdBindVertexBuffers);
#endif
#if reshade-post-processing_ADDON
	reshade-post-processing_VULKAN_HOOK_PROC(CmdDraw);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdDrawIndexed);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdDrawIndirect);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdDrawIndexedIndirect);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdDispatch);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdDispatchIndirect);
#endif
#if reshade-post-processing_ADDON >= 2
	reshade-post-processing_VULKAN_HOOK_PROC(CmdCopyBuffer);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdCopyImage);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdBlitImage);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdCopyBufferToImage);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdCopyImageToBuffer);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdUpdateBuffer);
#endif
#if reshade-post-processing_ADDON
	reshade-post-processing_VULKAN_HOOK_PROC(CmdClearColorImage);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdClearDepthStencilImage);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdClearAttachments);
#endif
#if reshade-post-processing_ADDON >= 2
	reshade-post-processing_VULKAN_HOOK_PROC(CmdResolveImage);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdPipelineBarrier);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdBeginQuery);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdEndQuery);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdWriteTimestamp);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdCopyQueryPoolResults);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdPushConstants);
#endif
#if reshade-post-processing_ADDON
	reshade-post-processing_VULKAN_HOOK_PROC(CmdBeginRenderPass);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdNextSubpass);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdEndRenderPass);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdExecuteCommands);
#endif
#endif

#if VK_VERSION_1_1
#if reshade-post-processing_ADDON
	reshade-post-processing_VULKAN_HOOK_PROC(BindBufferMemory2);
	reshade-post-processing_VULKAN_HOOK_PROC(BindImageMemory2);
	reshade-post-processing_VULKAN_HOOK_PROC(CreateDescriptorUpdateTemplate);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyDescriptorUpdateTemplate);
	reshade-post-processing_VULKAN_HOOK_PROC(UpdateDescriptorSetWithTemplate);
#endif
#endif

#if VK_VERSION_1_2
#if reshade-post-processing_ADDON
	reshade-post-processing_VULKAN_HOOK_PROC(CmdDrawIndirectCount);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdDrawIndexedIndirectCount);
	reshade-post-processing_VULKAN_HOOK_PROC(CreateRenderPass2);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdBeginRenderPass2);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdNextSubpass2);
	reshade-post-processing_VULKAN_HOOK_PROC(CmdEndRenderPass2);
#endif
#endif

#if VK_VERSION_1_3
#if reshade-post-processing_ADDON >= 2
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdPipelineBarrier2, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdWriteTimestamp2, );
#endif
#if reshade-post-processing_ADDON
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(QueueSubmit2, );
#endif
#if reshade-post-processing_ADDON >= 2
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdCopyBuffer2, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdCopyImage2, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdCopyBufferToImage2, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdCopyImageToBuffer2, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdBlitImage2, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdResolveImage2, );
#endif
#if reshade-post-processing_ADDON
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdBeginRendering, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdEndRendering, );
#endif
#if reshade-post-processing_ADDON >= 2
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdBindVertexBuffers2, );
#endif
#endif

#if VK_VERSION_1_4
#if reshade-post-processing_ADDON >= 2
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdPushDescriptorSet, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdPushDescriptorSetWithTemplate, );
#endif
#endif

	reshade-post-processing_VULKAN_HOOK_PROC(CreateSwapchainKHR);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroySwapchainKHR);
	reshade-post-processing_VULKAN_HOOK_PROC(QueuePresentKHR);

#if reshade-post-processing_ADDON
#if VK_KHR_dynamic_rendering
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdBeginRendering, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdEndRendering, KHR);
#endif

#if VK_KHR_maintenance10
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdEndRendering2KHR, );
#endif
#endif

#if reshade-post-processing_ADDON >= 2
#if VK_KHR_push_descriptor
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdPushDescriptorSet, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdPushDescriptorSetWithTemplate, KHR);
#endif

#if VK_KHR_descriptor_update_template
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CreateDescriptorUpdateTemplate, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(DestroyDescriptorUpdateTemplate, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(UpdateDescriptorSetWithTemplate, KHR);
#endif
#endif

#if reshade-post-processing_ADDON
#if VK_KHR_create_renderpass2
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CreateRenderPass2, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdBeginRenderPass2, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdNextSubpass2, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdEndRenderPass2, KHR);
#endif

#if VK_KHR_bind_memory2
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(BindBufferMemory2, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(BindImageMemory2, KHR);
#endif

#if VK_KHR_draw_indirect_count
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdDrawIndirectCount, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdDrawIndexedIndirectCount, KHR);
#endif
#endif

#if VK_KHR_synchronization2
#if reshade-post-processing_ADDON >= 2
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdPipelineBarrier2, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdWriteTimestamp2, KHR);
#endif
#if reshade-post-processing_ADDON
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(QueueSubmit2, KHR);
#endif
#endif

#if reshade-post-processing_ADDON >= 2
#if VK_KHR_copy_commands2
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdCopyBuffer2, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdCopyImage2, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdCopyBufferToImage2, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdCopyImageToBuffer2, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdBlitImage2, KHR);
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdResolveImage2, KHR);
#endif

#if VK_EXT_transform_feedback
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdBindTransformFeedbackBuffersEXT, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdBeginQueryIndexedEXT, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdEndQueryIndexedEXT, );
#endif

#if VK_EXT_extended_dynamic_state
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdBindVertexBuffers2, EXT);
#endif
#endif

#if reshade-post-processing_ADDON
#if VK_EXT_full_screen_exclusive
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(AcquireFullScreenExclusiveModeEXT, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(ReleaseFullScreenExclusiveModeEXT, );
#endif

#if VK_EXT_multi_draw
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdDrawMultiEXT, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdDrawMultiIndexedEXT, );
#endif

#if VK_KHR_acceleration_structure
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CreateAccelerationStructureKHR, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(DestroyAccelerationStructureKHR, );
#endif
#endif
#if reshade-post-processing_ADDON >= 2
#if VK_KHR_acceleration_structure
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdBuildAccelerationStructuresKHR, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdBuildAccelerationStructuresIndirectKHR, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdCopyAccelerationStructureKHR, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdWriteAccelerationStructuresPropertiesKHR, );
#endif

#if VK_KHR_ray_tracing_pipeline
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdTraceRaysKHR, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CreateRayTracingPipelinesKHR, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdTraceRaysIndirectKHR, );
#endif

#if VK_KHR_ray_tracing_maintenance1
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdTraceRaysIndirect2KHR, );
#endif

#if VK_EXT_mesh_shader
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdDrawMeshTasksEXT, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdDrawMeshTasksIndirectEXT, );
	reshade-post-processing_VULKAN_HOOK_PROC_OPTIONAL(CmdDrawMeshTasksIndirectCountEXT, );
#endif
#endif

	// Need to self-intercept as well, since some layers rely on this (e.g. Steam overlay)
	// See https://github.com/KhronosGroup/Vulkan-Loader/blob/master/loader/LoaderAndLayerInterface.md#layer-conventions-and-rules
	reshade-post-processing_VULKAN_HOOK_PROC(GetDeviceProcAddr);

#ifdef reshade-post-processing_TEST_APPLICATION
	static const auto trampoline = reshade-post-processing::hooks::call(vkGetDeviceProcAddr);
#else
	if (device == VK_NULL_HANDLE)
		return nullptr;

	const auto trampoline = g_vulkan_devices.at(dispatch_key_from_handle(device))->_dispatch_table.GetDeviceProcAddr;
#endif
	return trampoline(device, pName);
}

PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance instance, const char *pName)
{
	if (pName == nullptr || pName[0] != 'v' || pName[1] != 'k')
		return nullptr;
	const char *name_without_prefix = pName + 2;

#if VK_VERSION_1_0
	reshade-post-processing_VULKAN_HOOK_PROC(CreateInstance);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyInstance);
	reshade-post-processing_VULKAN_HOOK_PROC(CreateDevice);
	reshade-post-processing_VULKAN_HOOK_PROC(DestroyDevice);
#endif

#if VK_VERSION_1_3
	reshade-post-processing_VULKAN_HOOK_PROC(GetPhysicalDeviceToolProperties);
#endif

#if VK_KHR_win32_surface
	reshade-post-processing_VULKAN_HOOK_PROC(CreateWin32SurfaceKHR);
#endif
	reshade-post-processing_VULKAN_HOOK_PROC(DestroySurfaceKHR);

#if VK_EXT_tooling_info
	reshade-post-processing_VULKAN_HOOK_PROC(GetPhysicalDeviceToolPropertiesEXT);
#endif

	// Self-intercept here as well to stay consistent with 'vkGetDeviceProcAddr' implementation
	reshade-post-processing_VULKAN_HOOK_PROC(GetInstanceProcAddr);

#ifdef reshade-post-processing_TEST_APPLICATION
	static const auto trampoline = reshade-post-processing::hooks::call(vkGetInstanceProcAddr);
#else
	if (instance == VK_NULL_HANDLE)
		return nullptr;

	const auto trampoline = g_vulkan_instances.at(dispatch_key_from_handle(instance)).dispatch_table.GetInstanceProcAddr;
#endif
	return trampoline(instance, pName);
}

enum VkNegotiateLayerStructType
{
	LAYER_NEGOTIATE_UNINTIALIZED = 0,
	LAYER_NEGOTIATE_INTERFACE_STRUCT = 1,
};

struct VkNegotiateLayerInterface
{
	VkNegotiateLayerStructType sType;
	void *pNext;
	uint32_t loaderLayerInterfaceVersion;
	PFN_vkGetInstanceProcAddr pfnGetInstanceProcAddr;
	PFN_vkGetDeviceProcAddr pfnGetDeviceProcAddr;
	PFN_vkGetInstanceProcAddr pfnGetPhysicalDeviceProcAddr;
};

extern "C" VkResult VKAPI_CALL vkNegotiateLoaderLayerInterfaceVersion(VkNegotiateLayerInterface *pVersionStruct)
{
	if (pVersionStruct == nullptr ||
		pVersionStruct->sType != LAYER_NEGOTIATE_INTERFACE_STRUCT)
		return VK_ERROR_INITIALIZATION_FAILED;

	pVersionStruct->loaderLayerInterfaceVersion = 2; // Version 2 added 'vkNegotiateLoaderLayerInterfaceVersion'
	pVersionStruct->pfnGetInstanceProcAddr = vkGetInstanceProcAddr;
	pVersionStruct->pfnGetDeviceProcAddr = vkGetDeviceProcAddr;
	pVersionStruct->pfnGetPhysicalDeviceProcAddr = nullptr;

	return VK_SUCCESS;
}
