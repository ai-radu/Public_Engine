#include <core.hpp>
#include <util.hpp>
#define VMA_IMPLEMENTATION
#include "vk_mem_alloc.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>

static Vulkan::Window g_MainWindowData;
constexpr u32 maxFramesInFlight = 2;
VkImage depthImage;
VmaAllocator allocator = VK_NULL_HANDLE;
VmaAllocation depthImageAllocation;
VkImageView depthImageView;
std::vector<VkImage> swapchainImages;
std::vector<VkImageView> swapchainImageViews;
std::array<VkCommandBuffer, maxFramesInFlight> commandBuffers;
std::array<VkFence, maxFramesInFlight> fences;
std::array<VkSemaphore, maxFramesInFlight> imageAcquiredSemaphores;
std::vector<VkSemaphore> renderCompleteSemaphores;
VmaAllocation vBufferAllocation = VK_NULL_HANDLE;
VkBuffer vBuffer = VK_NULL_HANDLE;
struct ShaderData {
	m4 projection;
	m4 view;
	m4 model[3];
	v4 lightPos{ 0.f, -10.f, 10.f, 0.f };
	uint32_t selected{ 1 };
} shaderData{};
struct ShaderDataBuffer {
	VmaAllocation allocation = VK_NULL_HANDLE;
	VmaAllocationInfo allocationInfo = {};
	VkBuffer buffer = VK_NULL_HANDLE;
	VkDeviceAddress deviceAddress = {};
};
std::array<ShaderDataBuffer, maxFramesInFlight> shaderDataBuffers;
struct Texture {
	VmaAllocation allocation = VK_NULL_HANDLE;
	VkImage image = VK_NULL_HANDLE;
	VkImageView view = VK_NULL_HANDLE;
	VkSampler sampler = VK_NULL_HANDLE;
};
std::array<Texture, 3> textures{};
VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
VkDescriptorSetLayout descriptorSetLayoutTex = VK_NULL_HANDLE;
VkDescriptorSet descriptorSetTex = VK_NULL_HANDLE;
Slang::ComPtr<slang::IGlobalSession> slangGlobalSession;
v3 camPos = { 0.f, 0.f, -6.f };
v3 objectRotations[3]{};
struct Vertex {
	v3 pos;
	v3 normal;
	v2 uv;
};
// #ifdef APP_USE_VULKAN_DEBUG_REPORT
static VKAPI_ATTR VkBool32 VKAPI_CALL debug_report(VkDebugReportFlagsEXT flags, VkDebugReportObjectTypeEXT objectType, u64 object, size_t location, c32 messageCode, cc8 *pLayerPrefix, cc8 *pMessage, void *pUserData) {
    (void)flags; (void)object; (void)location; (void)messageCode; (void)pUserData; (void)pLayerPrefix; // Unused arguments
    fprintf(stderr, "[vulkan] Debug report from ObjectType: %i\nMessage: %s\n\n", objectType, pMessage);
    return VK_FALSE;
}
// #endif // APP_USE_VULKAN_DEBUG_REPORT
// Helper function to find Vulkan memory type bits. See ImGui_ImplVulkan_MemoryType() in imgui_impl_vulkan.cpp
u32 findMemoryType(u32 type_filter, VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties mem_properties;
    vkGetPhysicalDeviceMemoryProperties(Vulkan::PhysicalDevice, &mem_properties);
    for (u32 i = 0; i < mem_properties.memoryTypeCount; i++)
        if ((type_filter & (1 << i)) && (mem_properties.memoryTypes[i].propertyFlags & properties) == properties) return i;
    return 0xFFFFFFFF; // Unable to find memoryType
}
// TODO use the imgui one
// Helper function to load an image with common settings and return a Vulkan::Texture with a VkDescriptorSet as a sort of Vulkan pointer
c1 LoadTextureFromFile(cc8 *filename, Vulkan::Texture *tex_data) {
    tex_data->Channels = 4; // Specifying 4 channels forces stb to load the image in RGBA which is an easy format for Vulkan
    u8 *texture_data = stbi_load(filename, &tex_data->Width, &tex_data->Height, 0, tex_data->Channels);
    if (texture_data == NULL) return false;
    // Calculate allocation size (in number of bytes)
    size_t image_size = tex_data->Width * tex_data->Height * tex_data->Channels;
    VkResult err;
    { // Create the Vulkan image.
        VkImageCreateInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        info.imageType = VK_IMAGE_TYPE_2D;
        info.format = VK_FORMAT_R8G8B8A8_UNORM;
        info.extent.width = tex_data->Width;
        info.extent.height = tex_data->Height;
        info.extent.depth = 1;
        info.mipLevels = 1;
        info.arrayLayers = 1;
        info.samples = VK_SAMPLE_COUNT_1_BIT;
        info.tiling = VK_IMAGE_TILING_OPTIMAL;
        info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        err = vkCreateImage(Vulkan::Device, &info, Vulkan::AllocationCallbacks, &tex_data->Image);
        Vulkan::CheckResult(err);
        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(Vulkan::Device, tex_data->Image, &req);
        VkMemoryAllocateInfo alloc_info = {};
        alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        alloc_info.allocationSize = req.size;
        alloc_info.memoryTypeIndex = findMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        err = vkAllocateMemory(Vulkan::Device, &alloc_info, Vulkan::AllocationCallbacks, &tex_data->Memory);
        Vulkan::CheckResult(err);
        err = vkBindImageMemory(Vulkan::Device, tex_data->Image, tex_data->Memory, 0);
        Vulkan::CheckResult(err);
        tex_data->Path = filename;
    }
    { // Create the Image View
        VkImageViewCreateInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        info.image = tex_data->Image;
        info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        info.format = VK_FORMAT_R8G8B8A8_UNORM;
        info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        info.subresourceRange.levelCount = 1;
        info.subresourceRange.layerCount = 1;
        err = vkCreateImageView(Vulkan::Device, &info, Vulkan::AllocationCallbacks, &tex_data->ImageView);
        Vulkan::CheckResult(err);
    }
    // Create Image View Descriptor Set 
    tex_data->DescriptorSet = Vulkan::AddTexture(tex_data->ImageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    { // Create Upload Buffer
        VkBufferCreateInfo buffer_info = {};
        buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        buffer_info.size = image_size;
        buffer_info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        err = vkCreateBuffer(Vulkan::Device, &buffer_info, Vulkan::AllocationCallbacks, &tex_data->UploadBuffer);
        Vulkan::CheckResult(err);
        VkMemoryRequirements req;
        vkGetBufferMemoryRequirements(Vulkan::Device, tex_data->UploadBuffer, &req);
        VkMemoryAllocateInfo alloc_info = {};
        alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        alloc_info.allocationSize = req.size;
        alloc_info.memoryTypeIndex = findMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
        err = vkAllocateMemory(Vulkan::Device, &alloc_info, Vulkan::AllocationCallbacks, &tex_data->UploadBufferMemory);
        Vulkan::CheckResult(err);
        err = vkBindBufferMemory(Vulkan::Device, tex_data->UploadBuffer, tex_data->UploadBufferMemory, 0);
        Vulkan::CheckResult(err);
    }
    { // Upload to Buffer:
        void *map = NULL;
        err = vkMapMemory(Vulkan::Device, tex_data->UploadBufferMemory, 0, image_size, 0, &map);
        Vulkan::CheckResult(err);
        memcpy(map, texture_data, image_size);
        VkMappedMemoryRange range[1] = {};
        range[0].sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        range[0].memory = tex_data->UploadBufferMemory;
        range[0].size = image_size;
        err = vkFlushMappedMemoryRanges(Vulkan::Device, 1, range);
        Vulkan::CheckResult(err);
        vkUnmapMemory(Vulkan::Device, tex_data->UploadBufferMemory);
    }
    stbi_image_free(texture_data); // Release image memory using stb
    // Create a command buffer that will perform following steps when hit in the command queue.
    // TODO: this works in the example, but may need input if this is an acceptable way to access the pool/create the command buffer.
    VkCommandPool command_pool = g_MainWindowData.Frames[g_MainWindowData.FrameIndex].CommandPool;
    VkCommandBuffer command_buffer;
    {
        VkCommandBufferAllocateInfo alloc_info{};
        alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        alloc_info.commandPool = command_pool;
        alloc_info.commandBufferCount = 1;
        err = vkAllocateCommandBuffers(Vulkan::Device, &alloc_info, &command_buffer);
        Vulkan::CheckResult(err);
        VkCommandBufferBeginInfo begin_info = {};
        begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        begin_info.flags |= VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        err = vkBeginCommandBuffer(command_buffer, &begin_info);
        Vulkan::CheckResult(err);
    }
    { // Copy to Image
        VkImageMemoryBarrier copy_barrier[1] = {};
        copy_barrier[0].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        copy_barrier[0].dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        copy_barrier[0].oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        copy_barrier[0].newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        copy_barrier[0].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        copy_barrier[0].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        copy_barrier[0].image = tex_data->Image;
        copy_barrier[0].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        copy_barrier[0].subresourceRange.levelCount = 1;
        copy_barrier[0].subresourceRange.layerCount = 1;
        vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_HOST_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, copy_barrier);
        VkBufferImageCopy region = {};
        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        region.imageSubresource.layerCount = 1;
        region.imageExtent.width = tex_data->Width;
        region.imageExtent.height = tex_data->Height;
        region.imageExtent.depth = 1;
        vkCmdCopyBufferToImage(command_buffer, tex_data->UploadBuffer, tex_data->Image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
        VkImageMemoryBarrier use_barrier[1] = {};
        use_barrier[0].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        use_barrier[0].srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        use_barrier[0].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        use_barrier[0].oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        use_barrier[0].newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        use_barrier[0].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        use_barrier[0].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        use_barrier[0].image = tex_data->Image;
        use_barrier[0].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        use_barrier[0].subresourceRange.levelCount = 1;
        use_barrier[0].subresourceRange.layerCount = 1;
        vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0, NULL, 1, use_barrier);
    }
    { // End command buffer
        VkSubmitInfo end_info = {};
        end_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        end_info.commandBufferCount = 1;
        end_info.pCommandBuffers = &command_buffer;
        err = vkEndCommandBuffer(command_buffer);
        Vulkan::CheckResult(err);
        err = vkQueueSubmit(Vulkan::Queue, 1, &end_info, VK_NULL_HANDLE);
        Vulkan::CheckResult(err);
        err = vkDeviceWaitIdle(Vulkan::Device);
        Vulkan::CheckResult(err);
    }
    return true;
}
// Helper function to cleanup an image loaded with LoadTextureFromFile
void RemoveTexture(Vulkan::Texture *tex_data) {
    vkFreeMemory(Vulkan::Device, tex_data->UploadBufferMemory, no);
    vkDestroyBuffer(Vulkan::Device, tex_data->UploadBuffer, no);
    // vkDestroySampler(Vulkan::Device, tex_data->Sampler, no);
    vkDestroyImageView(Vulkan::Device, tex_data->ImageView, no);
    vkDestroyImage(Vulkan::Device, tex_data->Image, no);
    vkFreeMemory(Vulkan::Device, tex_data->Memory, no);
    Vulkan::RemoveTexture(tex_data->DescriptorSet);
}

static c1 IsExtensionAvailable(const ImVector<VkExtensionProperties> &properties, cc8 *extension) {
    for (const VkExtensionProperties& p : properties) if (strcmp(p.extensionName, extension) == 0) return true;
    return false;
}
static void SetupVulkan(ImVector<cc8*> instance_extensions) {
    VkResult err;
    #ifdef IMGUI_IMPL_VULKAN_USE_VOLK
    volkInitialize();
    #endif
    {  
        u32 instanceEC;
        VkApplicationInfo app_info = {};
        app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app_info.pApplicationName = "Public Engine";
        app_info.apiVersion = VK_API_VERSION_1_3;
        VkInstanceCreateInfo instanceCI = {};
        instanceCI.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        instanceCI.pApplicationInfo = &app_info;
        instanceCI.enabledExtensionCount = instanceEC;
        // Enumerate available extensions
        ImVector<VkExtensionProperties> properties;
        vkEnumerateInstanceExtensionProperties(no, &instanceEC, no);
        properties.resize(instanceEC);
        err = vkEnumerateInstanceExtensionProperties(no, &instanceEC, properties.Data);
        Vulkan::CheckResult(err);
        // Enable required extensions
        if (IsExtensionAvailable(properties, VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME))
        instance_extensions.push_back(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
        #ifdef VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME
        if (IsExtensionAvailable(properties, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME)) {
            instance_extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
            instanceCI.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
        }
        #endif
        // Enabling validation layers
        cc8 *layers[] = { "VK_LAYER_KHRONOS_validation" };
        instanceCI.enabledLayerCount = 1;
        instanceCI.ppEnabledLayerNames = layers;
        instance_extensions.push_back("VK_EXT_debug_report");
        // Create Vulkan Instance
        instanceCI.enabledExtensionCount = (uint32_t)instance_extensions.Size;
        instanceCI.ppEnabledExtensionNames = instance_extensions.Data;
        Vulkan::CheckResult(vkCreateInstance(&instanceCI, Vulkan::AllocationCallbacks, &Vulkan::Instance));
        VkPhysicalDeviceProperties2 deviceProperties{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 };
        std::cout << "Selected device: " << deviceProperties.properties.deviceName << "\n";
        #ifdef IMGUI_IMPL_VULKAN_USE_VOLK
        volkLoadInstance(Vulkan::Instance);
        #endif
        // Setup the debug report callback
        auto f_vkCreateDebugReportCallbackEXT = (PFN_vkCreateDebugReportCallbackEXT)vkGetInstanceProcAddr(Vulkan::Instance, "vkCreateDebugReportCallbackEXT");
        assert(f_vkCreateDebugReportCallbackEXT != no);
        VkDebugReportCallbackCreateInfoEXT debug_report_ci = {};
        debug_report_ci.sType = VK_STRUCTURE_TYPE_DEBUG_REPORT_CALLBACK_CREATE_INFO_EXT;
        debug_report_ci.flags = VK_DEBUG_REPORT_ERROR_BIT_EXT | VK_DEBUG_REPORT_WARNING_BIT_EXT | VK_DEBUG_REPORT_PERFORMANCE_WARNING_BIT_EXT;
        debug_report_ci.pfnCallback = debug_report;
        debug_report_ci.pUserData = no;
        err = f_vkCreateDebugReportCallbackEXT(Vulkan::Instance, &debug_report_ci, Vulkan::AllocationCallbacks, &Vulkan::DebugReport);
        Vulkan::CheckResult(err);
    }
    // Select Physical Device (GPU)
    Vulkan::PhysicalDevice = Vulkan::SelectPhysicalDevice(Vulkan::Instance);
    assert(Vulkan::PhysicalDevice != VK_NULL_HANDLE);
    // Select graphics queue family
    Vulkan::QueueFamily = Vulkan::SelectQueueFamilyIndex(Vulkan::PhysicalDevice);
    assert(Vulkan::QueueFamily != (u32)-1);
    //
    VkPhysicalDeviceVulkan12Features enabledVk12Features{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
        .descriptorIndexing = true,
        .shaderSampledImageArrayNonUniformIndexing = true,
        .descriptorBindingVariableDescriptorCount = true,
        .runtimeDescriptorArray = true,
        .bufferDeviceAddress = true
    };
    VkPhysicalDeviceVulkan13Features enabledVk13Features{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .pNext = &enabledVk12Features,
        .synchronization2 = true,
        .dynamicRendering = true,
    };
    VkPhysicalDeviceFeatures enabledVk10Features{
        .samplerAnisotropy = VK_TRUE
    };
    // Create Logical Device (with 1 queue)
    {
        ImVector<cc8*> device_extensions;
        device_extensions.push_back("VK_KHR_swapchain");
        // Enumerate physical device extension
        u32 extensions_count;
        ImVector<VkExtensionProperties> properties;
        vkEnumerateDeviceExtensionProperties(Vulkan::PhysicalDevice, no, &extensions_count, no);
        properties.resize(extensions_count);
        vkEnumerateDeviceExtensionProperties(Vulkan::PhysicalDevice, no, &extensions_count, properties.Data);
        #ifdef VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME
        if (IsExtensionAvailable(properties, VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME))
            device_extensions.push_back(VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME);
        #endif
        cf32 queue_priority[] = { 1.f };
        VkDeviceQueueCreateInfo queue_info[1] = {};
        queue_info[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue_info[0].queueFamilyIndex = Vulkan::QueueFamily;
        queue_info[0].queueCount = 1;
        queue_info[0].pQueuePriorities = queue_priority;
        //
        VkDeviceCreateInfo create_info = {};
        create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        create_info.pNext = &enabledVk13Features;
        create_info.queueCreateInfoCount = sizeof(queue_info) / sizeof(queue_info[0]);
        create_info.pQueueCreateInfos = queue_info;
        create_info.enabledExtensionCount = (u32)device_extensions.Size;
        create_info.ppEnabledExtensionNames = device_extensions.Data;
        create_info.pEnabledFeatures = &enabledVk10Features;
        err = vkCreateDevice(Vulkan::PhysicalDevice, &create_info, Vulkan::AllocationCallbacks, &Vulkan::Device);
        Vulkan::CheckResult(err);
        vkGetDeviceQueue(Vulkan::Device, Vulkan::QueueFamily, 0, &Vulkan::Queue);
    }
    // Create Descriptor Pool If you wish to load e.g. additional textures you may need to alter pool sizes and maxSets.
    {
        VkDescriptorPoolSize pool_sizes[] = {
            { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE },
            { VK_DESCRIPTOR_TYPE_SAMPLER, VULKAN_MINIMUM_SAMPLER_POOL_SIZE },
        };
        VkDescriptorPoolCreateInfo pool_info = {};
        pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        pool_info.maxSets = 0;
        for (VkDescriptorPoolSize& pool_size : pool_sizes) pool_info.maxSets += pool_size.descriptorCount;
        pool_info.poolSizeCount = (u32)IM_COUNTOF(pool_sizes);
        pool_info.pPoolSizes = pool_sizes;
        err = vkCreateDescriptorPool(Vulkan::Device, &pool_info, Vulkan::AllocationCallbacks, &Vulkan::DescriptorPool);
        Vulkan::CheckResult(err);
    }
}
// All the ImGui_ImplVulkanH_XXX structures/functions are optional helpers used by the demo.
static void SetupVulkanWindow(Vulkan::Window *window, VkSurfaceKHR surface, c32 width, c32 height) {
    VkBool32 res;
    vkGetPhysicalDeviceSurfaceSupportKHR(Vulkan::PhysicalDevice, Vulkan::QueueFamily, surface, &res);
    if (res != VK_TRUE) { fprintf(stderr, "Error no WSI support on physical device 0\n"); exit(-1); }
    // Select Surface Format
    const VkFormat requestSurfaceImageFormat[] = { VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_B8G8R8_UNORM, VK_FORMAT_R8G8B8_UNORM };
    const VkColorSpaceKHR requestSurfaceColorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR;
    window->Surface = surface;
    window->SurfaceFormat = Vulkan::SelectSurfaceFormat(Vulkan::PhysicalDevice, window->Surface, requestSurfaceImageFormat, (size_t)IM_COUNTOF(requestSurfaceImageFormat), requestSurfaceColorSpace);
    // Select Present Mode
    window->PresentMode = Vulkan::SelectPresentMode(Vulkan::PhysicalDevice, window->Surface, &Vulkan::PresentModes[Vulkan::ThisPresentMode], IM_COUNTOF(Vulkan::PresentModes));
    // Create SwapChain, RenderPass, Framebuffer, etc.
    assert(Vulkan::MinImageCount >= 2);
    Vulkan::CreateOrResizeWindow(Vulkan::Instance, Vulkan::PhysicalDevice, Vulkan::Device, window, Vulkan::QueueFamily, Vulkan::AllocationCallbacks, width, height, Vulkan::MinImageCount, 0);
}
static void CleanupVulkan() {
    vkDestroyDescriptorPool(Vulkan::Device, Vulkan::DescriptorPool, Vulkan::AllocationCallbacks);
    // Remove the debug report callback
    auto f_vkDestroyDebugReportCallbackEXT = (PFN_vkDestroyDebugReportCallbackEXT)vkGetInstanceProcAddr(Vulkan::Instance, "vkDestroyDebugReportCallbackEXT");
    f_vkDestroyDebugReportCallbackEXT(Vulkan::Instance, Vulkan::DebugReport, Vulkan::AllocationCallbacks);
    vkDestroyDevice(Vulkan::Device, Vulkan::AllocationCallbacks);
    vkDestroyInstance(Vulkan::Instance, Vulkan::AllocationCallbacks);
}
static void FrameRender(Vulkan::Window *window, ImDrawData *draw_data) {
    VkSemaphore image_acquired_semaphore  = window->FrameSemaphores[window->SemaphoreIndex].ImageAcquiredSemaphore;
    VkSemaphore render_complete_semaphore = window->FrameSemaphores[window->SemaphoreIndex].RenderCompleteSemaphore;
    VkResult err = vkAcquireNextImageKHR(Vulkan::Device, window->Swapchain, u64_MAX, image_acquired_semaphore, VK_NULL_HANDLE, &window->FrameIndex);
    if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR) Vulkan::SwapChainRebuild = true;
    if (err == VK_ERROR_OUT_OF_DATE_KHR) return;
    if (err != VK_SUBOPTIMAL_KHR) Vulkan::CheckResult(err);
    Vulkan::Frame *fd = &window->Frames[window->FrameIndex]; {
        err = vkWaitForFences(Vulkan::Device, 1, &fd->Fence, VK_TRUE, u64_MAX); // wait indefinitely instead of periodically checking
        Vulkan::CheckResult(err);
        err = vkResetFences(Vulkan::Device, 1, &fd->Fence);
        Vulkan::CheckResult(err);
    }
    {
        err = vkResetCommandPool(Vulkan::Device, fd->CommandPool, 0);
        Vulkan::CheckResult(err);
        VkCommandBufferBeginInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        info.flags |= VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        err = vkBeginCommandBuffer(fd->CommandBuffer, &info);
        Vulkan::CheckResult(err);
    }
    {
        VkRenderPassBeginInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        info.renderPass = window->RenderPass;
        info.framebuffer = fd->Framebuffer;
        info.renderArea.extent.width = window->Width;
        info.renderArea.extent.height = window->Height;
        info.clearValueCount = 1;
        info.pClearValues = &window->ClearValue;
        vkCmdBeginRenderPass(fd->CommandBuffer, &info, VK_SUBPASS_CONTENTS_INLINE);
    }
    // Record Dear ImGui primitives into command buffer
    Vulkan::RenderDrawData(draw_data, fd->CommandBuffer, no);
    // Submit command buffer
    vkCmdEndRenderPass(fd->CommandBuffer);
    {
        VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        info.waitSemaphoreCount = 1;
        info.pWaitSemaphores = &image_acquired_semaphore;
        info.pWaitDstStageMask = &wait_stage;
        info.commandBufferCount = 1;
        info.pCommandBuffers = &fd->CommandBuffer;
        info.signalSemaphoreCount = 1;
        info.pSignalSemaphores = &render_complete_semaphore;
        err = vkEndCommandBuffer(fd->CommandBuffer);
        Vulkan::CheckResult(err);
        err = vkQueueSubmit(Vulkan::Queue, 1, &info, fd->Fence);
        Vulkan::CheckResult(err);
    }
}
static void FramePresent(Vulkan::Window *window) {
    if (Vulkan::SwapChainRebuild) return;
    VkSemaphore render_complete_semaphore = window->FrameSemaphores[window->SemaphoreIndex].RenderCompleteSemaphore;
    VkPresentInfoKHR info = {};
    info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    info.waitSemaphoreCount = 1;
    info.pWaitSemaphores = &render_complete_semaphore;
    info.swapchainCount = 1;
    info.pSwapchains = &window->Swapchain;
    info.pImageIndices = &window->FrameIndex;
    VkResult err = vkQueuePresentKHR(Vulkan::Queue, &info);
    if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR) Vulkan::SwapChainRebuild = true;
    if (err == VK_ERROR_OUT_OF_DATE_KHR) return;
    if (err != VK_SUBOPTIMAL_KHR) Vulkan::CheckResult(err);
    window->SemaphoreIndex = (window->SemaphoreIndex + 1) % window->SemaphoreCount; // Now we can use the next set of semaphores
}
void DisplayImage(c32 id,Vulkan::Texture texture_data) {
    // TODO
    // static v2 display_min = v2(0.0f, 0.0f);
    // static v2 display_size = v2(texture_data.Width / 3, texture_data.Height / 3);
    // static v2 texture_size = v2(texture_data.Width, texture_data.Height);
    // static v2 uv0 = v2(display_min.x / texture_size.x, display_min.y / texture_size.y); // Normalized coordinates of pixel (10,10) in a 256x256 texture.
    // // static v2 uv1 = v2((display_min.x + display_size.x) / texture_size.x, (display_min.y + display_size.y) / texture_size.y); // Normalized coordinates of pixel (110,210) in a 256x256 texture.
    // static v2 uv1 = v2(1.f, 1.f);
    ImGui::PushID(id);
    // if (ImGui::CollapsingHeader("Settings")) {
    //     ImGui::SliderFloat("display_size.x", (f32*)&display_size.x, 0, texture_data.Width);
    //     ImGui::SliderFloat("display_size.y", (f32*)&display_size.y, 0, texture_data.Height);
    //     ImGui::SliderFloat("display_min.x", (f32*)&display_min.x, 0, texture_data.Width);
    //     ImGui::SliderFloat("display_min.y", (f32*)&display_min.y, 0, texture_data.Height);
    //     ImGui::SliderFloat("texture_size.x", (f32*)&texture_size.x, 0, texture_data.Width);
    //     ImGui::SliderFloat("texture_size.y", (f32*)&texture_size.y, 0, texture_data.Height);
    //     ImGui::SliderFloat2("uv0", (f32*)&uv0, 0.f, 1.f);
    //     ImGui::SliderFloat2("uv1", (f32*)&uv1, -1.f, 1.f);
    // }
    // ImGui::Image((ImTextureID)(intptr_t)texture_data.DS, v2(display_size.x, display_size.y), uv0, uv1); // TODO let user change img
    ImGui::Image((ImTextureID)(intptr_t)texture_data.DescriptorSet, v2(texture_data.Width / 3, texture_data.Height / 3)); // TODO let user change img
    ImGui::PopID(); // here ?
    if (ImGui::BeginItemTooltip()) {
        ImGui::Text("Name: %s", texture_data.Path.filename().c_str());
        ImGui::Text("Size: %d x %d", texture_data.Width, texture_data.Height);
        ImGui::Text("Channels: %d", texture_data.Channels);
        ImGui::Text("Allocation size: %d bytes", (texture_data.Width * texture_data.Height * texture_data.Channels));
        ImGui::Text("Pointer: %p", texture_data.DescriptorSet);
        ImGui::Text("Memory: %ld bytes", rcu64(texture_data.Memory));
        ImGui::Text("Buffer Memory: %ld bytes", rcu64(texture_data.UploadBufferMemory));
        ImGui::EndTooltip();
    };
}
// void Editor::Display(Vulkan::Texture texture_data, Vulkan::Texture texture_data2) {
void DDDDisplay() {
    ImGuiContext &g = *GImGui;
    ImGuiIO &io = g.IO;
    ImGui::Begin("Editor", no, ImGuiWindowFlags_AlwaysAutoResize);
    // TODO fix
    ImGui::Text("%s", Vulkan::SelectedDevice.c_str());
    ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.f / io.Framerate, io.Framerate);
    ImGui::Text("%d vertices, %d indices (%d triangles)", io.MetricsRenderVertices, io.MetricsRenderIndices, io.MetricsRenderIndices / 3);
    ImGui::Text("%d visible windows, %d current allocations", io.MetricsRenderWindows, g.DebugAllocInfo.TotalAllocCount - g.DebugAllocInfo.TotalFreeCount);
    //
    if (ImGui::RadioButton("MAILBOX", Vulkan::ThisPresentMode == Vulkan::PresentModes[0])) { Vulkan::ThisPresentMode = Vulkan::PresentModes[0]; SetupVulkanWindow(Vulkan::pWindow, Vulkan::KHRSurface, Engine::WindowSize.x, Engine::WindowSize.y); }
    ImGui::SetItemTooltip(
        "The presentation engine waits for the next vertical blanking period to update the current image.\n"
        "Tearing cannot be observed. An internal single-entry queue is used to hold pending presentation\n"
        "requests. If the queue is full when a new presentation request is received, the new request replaces\n"
        "the existing entry, and any images associated with the prior entry become available for reuse\n"
        "by the application. One request is removed from the queue and processed during each vertical blanking\n"
        "period in which the queue is non-empty."
    );
    ImGui::SameLine(); if (ImGui::RadioButton("IMMEDIATE", Vulkan::ThisPresentMode == Vulkan::PresentModes[1])) { Vulkan::ThisPresentMode = Vulkan::PresentModes[1]; SetupVulkanWindow(Vulkan::pWindow, Vulkan::KHRSurface, Engine::WindowSize.x, Engine::WindowSize.y); }
    ImGui::SetItemTooltip(
        "The presentation engine does not wait for a vertical blanking period to update the current image,\n"
        "meaning this mode may result in visible tearing. No internal queuing of presentation requests is needed,\n"
        "as the requests are applied immediately."
    );
    ImGui::SameLine(); if (ImGui::RadioButton("FIFO", Vulkan::ThisPresentMode == Vulkan::PresentModes[2])) { Vulkan::ThisPresentMode = Vulkan::PresentModes[2]; SetupVulkanWindow(Vulkan::pWindow, Vulkan::KHRSurface, Engine::WindowSize.x, Engine::WindowSize.y); }
    ImGui::SetItemTooltip(
        "The presentation engine waits for the next vertical blanking period to update the current image.\n"
        "Tearing cannot be observed. An internal queue is used to hold pending presentation requests.\n"
        "New requests are appended to the end of the queue, and one request is removed from the beginning of\n"
        "the queue and processed during each vertical blanking period in which the queue is non-empty.\n"
        "This is the only value of presentMode that is required to be supported."
    );
    ImGui::SameLine(); if (ImGui::RadioButton("FIFO_RELAXED", Vulkan::ThisPresentMode == Vulkan::PresentModes[3])) { Vulkan::ThisPresentMode = Vulkan::PresentModes[3]; SetupVulkanWindow(Vulkan::pWindow, Vulkan::KHRSurface, Engine::WindowSize.x, Engine::WindowSize.y); }
    ImGui::SetItemTooltip(
        "The presentation engine generally waits for the next vertical blanking period to update the current image.\n"
        "If a vertical blanking period has already passed since the last update of the current image then the presentation\n"
        "engine does not wait for another vertical blanking period for the update, meaning this mode may result in visible\n"
        "tearing in this case. This mode is useful for reducing visual stutter with an application that will mostly present\n"
        "a new image before the next vertical blanking period, but may occasionally be late, and present a new image just\n"
        "after the next vertical blanking period. An internal queue is used to hold pending presentation requests.\n"
        "New requests are appended to the end of the queue, and one request is removed from the beginning of the queue\n"
        "and processed during or after each vertical blanking period in which the queue is non-empty."
    );
    if (ImGui::CollapsingHeader("Image")) {
        // DisplayImage(1, texture_data);
        // DisplayImage(2, texture_data2);
        // TODO ?
        // for (i = 0; i < textures; i++) {
            // DisplayImage(i, data);
        // }
    }
    ImGui::End();
}
c32 main(c32 a, c8 *b[]) {
    std::cout << std::filesystem::current_path() << "\n";
    glfwSetErrorCallback(GLFW::CheckResult);
    if (!glfwInit()) return 1;
    // setup vulkan
    VkApplicationInfo appInfo = {};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "Public Engine";
    appInfo.apiVersion = VK_API_VERSION_1_3;
    //
    u32 instanceEC = 0;
    cc8 **instanceE = glfwGetRequiredInstanceExtensions(&instanceEC);
    //
    VkInstanceCreateInfo instanceCI = {};
    instanceCI.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instanceCI.pApplicationInfo = &appInfo;
    instanceCI.enabledExtensionCount = instanceEC;
    instanceCI.ppEnabledExtensionNames = instanceE;
    Vulkan::CheckResult(vkCreateInstance(&instanceCI, no, &Vulkan::Instance));
    //
    uint32_t deviceCount = 0;
    Vulkan::CheckResult(vkEnumeratePhysicalDevices(Vulkan::Instance, &deviceCount, no));
    std::vector<VkPhysicalDevice> devices(deviceCount);
    Vulkan::CheckResult(vkEnumeratePhysicalDevices(Vulkan::Instance, &deviceCount, devices.data()));
    //
    uint32_t deviceIndex = 0;
    if (a > 1) { deviceIndex = std::stoi(b[1]); assert(deviceIndex < deviceCount); }
    //
    VkPhysicalDeviceProperties2 deviceProperties = {};
    deviceProperties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    vkGetPhysicalDeviceProperties2(devices[deviceIndex], &deviceProperties);
    Vulkan::SelectedDevice = deviceProperties.properties.deviceName;
    //
    u32 queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceIndex], &queueFamilyCount, no);
    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceIndex], &queueFamilyCount, queueFamilies.data());
    u32 queueFamily = 0;
    for (size_t i = 0; i < queueFamilies.size(); i++) {
        if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            queueFamily = i;
            break;
        }
    }
    // idk Vulkan::CheckResult(glfwGetPhysicalDevicePresentationSupport(Vulkan::Instance, devices[deviceIndex], queueFamily));
    //
    cf32 qfpriorities = 1.f;
    VkDeviceQueueCreateInfo queueCI = {};
    queueCI.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueCI.queueFamilyIndex = queueFamily;
    queueCI.queueCount = 1;
    queueCI.pQueuePriorities = &qfpriorities;
    //
    const std::vector<cc8*> deviceExtensions{ VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    VkPhysicalDeviceVulkan12Features enabledVk12Features = {};
    enabledVk12Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    enabledVk12Features.descriptorIndexing = true;
    enabledVk12Features.shaderSampledImageArrayNonUniformIndexing = true;
    enabledVk12Features.descriptorBindingVariableDescriptorCount = true;
    enabledVk12Features.runtimeDescriptorArray = true;
    enabledVk12Features.bufferDeviceAddress = true;
    VkPhysicalDeviceVulkan13Features enabledVk13Features = {};
    enabledVk13Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    enabledVk13Features.pNext = &enabledVk12Features;
    enabledVk13Features.synchronization2 = true;
    enabledVk13Features.dynamicRendering = true;
    VkPhysicalDeviceFeatures enabledVk10Features = {};
    enabledVk10Features.samplerAnisotropy = VK_TRUE;
    //
    VkDeviceCreateInfo deviceCI = {};
    deviceCI.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceCI.pNext = &enabledVk13Features;
    deviceCI.queueCreateInfoCount = 1;
    deviceCI.pQueueCreateInfos = &queueCI;
    deviceCI.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
    deviceCI.ppEnabledExtensionNames = deviceExtensions.data();
    deviceCI.pEnabledFeatures = &enabledVk10Features;
    Vulkan::CheckResult(vkCreateDevice(devices[deviceIndex], &deviceCI, no, &Vulkan::Device));
    vkGetDeviceQueue(Vulkan::Device, queueFamily, 0, &Vulkan::Queue);
    //
    VmaVulkanFunctions vkFunctions{
        .vkGetInstanceProcAddr = vkGetInstanceProcAddr,
        .vkGetDeviceProcAddr = vkGetDeviceProcAddr,
        .vkCreateImage = vkCreateImage
    };
    VmaAllocatorCreateInfo allocatorCI = {};
    allocatorCI.flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT;
    allocatorCI.physicalDevice = devices[deviceIndex];
    allocatorCI.device = Vulkan::Device;
    allocatorCI.pVulkanFunctions = &vkFunctions;
    allocatorCI.instance = Vulkan::Instance;
    Vulkan::CheckResult(vmaCreateAllocator(&allocatorCI, &Vulkan::Allocator));
    // Create window with Vulkan context
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    f32 main_scale = GLFW::GetContentScaleForMonitor(glfwGetPrimaryMonitor());
    GLFW::Window = glfwCreateWindow((c32)(Engine::WindowSize.x * main_scale), (c32)(Engine::WindowSize.y * main_scale), "Public Engine 1", no, no);
    if (!glfwVulkanSupported()) { printf("GLFW: Vulkan Not Supported\n"); return 1; }
    VkSurfaceCapabilitiesKHR surfaceCaps{};
    Vulkan::CheckResult(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(devices[deviceIndex], Vulkan::Window::Surface, &surfaceCaps));
    //
    VkExtent2D swapchainExtent{ surfaceCaps.currentExtent };
    if (surfaceCaps.currentExtent.width == 0xFFFFFFFF) swapchainExtent = { .width = scu32(Engine::WindowSize.x), .height = scu32(Engine::WindowSize.y) };
    //
    // available everywhere
    // VK_FORMAT_B8G8R8A8_SRGB
    // VK_COLORSPACE_SRGB_NONLINEAR_KHR
    // VK_PRESENT_MODE_FIFO_KHR
    const VkFormat imageFormat{ VK_FORMAT_B8G8R8A8_SRGB };
    VkSwapchainCreateInfoKHR swapchainCI = {};
    swapchainCI.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swapchainCI.surface = Vulkan::Window::Surface;
    swapchainCI.minImageCount = surfaceCaps.minImageCount;
    swapchainCI.imageFormat = imageFormat;
    swapchainCI.imageColorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR;
    swapchainCI.imageExtent = { .width = swapchainExtent.width, .height = swapchainExtent.height };
    swapchainCI.imageArrayLayers = 1;
    swapchainCI.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    swapchainCI.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    swapchainCI.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    swapchainCI.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    Vulkan::CheckResult(vkCreateSwapchainKHR(Vulkan::Device, &swapchainCI, no, &Vulkan::Window::Swapchain));
    //
    u32 imageCount = 0;
    Vulkan::CheckResult(vkGetSwapchainImagesKHR(Vulkan::Device, Vulkan::Window::Swapchain, &imageCount, no));
    swapchainImages.resize(imageCount);
    Vulkan::CheckResult(vkGetSwapchainImagesKHR(Vulkan::Device, Vulkan::Window::Swapchain, &imageCount, swapchainImages.data()));
    swapchainImageViews.resize(imageCount);
    //
    // must be supported
    // VK_FORMAT_D32_SFLOAT_S8_UINT
    // VK_FORMAT_D24_UNORM_S8_UINT
    std::vector<VkFormat> depthFormatList{ VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT };
    VkFormat depthFormat{ VK_FORMAT_UNDEFINED };
    for (VkFormat &format : depthFormatList) {
        VkFormatProperties2 formatProperties{ .sType = VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2 };
        vkGetPhysicalDeviceFormatProperties2(devices[deviceIndex], format, &formatProperties);
        if (formatProperties.formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) {
            depthFormat = format;
            break;
        }
    }
    //
    VkImageCreateInfo depthImageCI = {};
    depthImageCI.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    depthImageCI.imageType = VK_IMAGE_TYPE_2D;
    depthImageCI.format = depthFormat;
    depthImageCI.extent = { .width = scu32(Engine::WindowSize.x), .height = scu32(Engine::WindowSize.y), .depth = 1 },
    depthImageCI.mipLevels = 1;
    depthImageCI.arrayLayers = 1;
    depthImageCI.samples = VK_SAMPLE_COUNT_1_BIT;
    depthImageCI.tiling = VK_IMAGE_TILING_OPTIMAL;
    depthImageCI.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    depthImageCI.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    //
    VmaAllocationCreateInfo allocCI = {};
    allocCI.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT;
    allocCI.usage = VMA_MEMORY_USAGE_AUTO;
    Vulkan::CheckResult(vmaCreateImage(Vulkan::Allocator, &depthImageCI, &allocCI, &depthImage, &depthImageAllocation, no));
    //
    VkImageViewCreateInfo depthViewCI = {};
    depthViewCI.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    depthViewCI.image = depthImage;
    depthViewCI.viewType = VK_IMAGE_VIEW_TYPE_2D;
    depthViewCI.format = depthFormat;
    depthViewCI.subresourceRange = { .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT, .levelCount = 1, .layerCount = 1 };
    Vulkan::CheckResult(vkCreateImageView(Vulkan::Device, &depthViewCI, no, &depthImageView));
    //
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    tinyobj::LoadObj(&attrib, &shapes, &materials, no, no, "../assets/suzanne.obj");
    //
    const VkDeviceSize indexCount{ shapes[0].mesh.indices.size() };   
    std::vector<Vertex> vertices{};
    std::vector<u16> indices{};
    // Load vertex and index data
    for (auto &index : shapes[0].mesh.indices) {
        Vertex v{
            .pos = { attrib.vertices[index.vertex_index * 3], -attrib.vertices[index.vertex_index * 3 + 1], attrib.vertices[index.vertex_index * 3 + 2] },
            .normal = { attrib.normals[index.normal_index * 3], -attrib.normals[index.normal_index * 3 + 1], attrib.normals[index.normal_index * 3 + 2] },
            .uv = { attrib.texcoords[index.texcoord_index * 2], 1.0 - attrib.texcoords[index.texcoord_index * 2 + 1] }
        };
        vertices.push_back(v);
        indices.push_back(indices.size());
    }
    //
    VkDeviceSize vBufSize{ sizeof(Vertex) * vertices.size() };
    VkDeviceSize iBufSize{ sizeof(uint16_t) * indices.size() };
    VkBufferCreateInfo bufferCI = {};
    bufferCI.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferCI.size = vBufSize + iBufSize;
    bufferCI.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    //
    VmaAllocationCreateInfo vBufferAllocCI = {};
    vBufferAllocCI.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    vBufferAllocCI.usage = VMA_MEMORY_USAGE_AUTO;
    VmaAllocationInfo vBufferAllocInfo{};
    Vulkan::CheckResult(vmaCreateBuffer(allocator, &bufferCI, &vBufferAllocCI, &vBuffer, &vBufferAllocation, &vBufferAllocInfo));
    //
    memcpy(vBufferAllocInfo.pMappedData, vertices.data(), vBufSize);
    memcpy(((c8*)vBufferAllocInfo.pMappedData) + vBufSize, indices.data(), iBufSize);
    //
    std::array<ShaderDataBuffer, maxFramesInFlight> shaderDataBuffers;
    std::array<VkCommandBuffer, maxFramesInFlight> commandBuffers;

    // ImVector<cc8*> extensions;
    // vkEnumerateInstanceExtensionProperties(no, &instanceEC, no);// ?
    // cc8 **glfw_extensions = glfwGetRequiredInstanceExtensions(&instanceEC);
    // for (u32 i = 0; i < instanceEC; i++) extensions.push_back(glfw_extensions[i]);
    // SetupVulkan(extensions);
    // Create Window Surface
    // VkResult err = glfwCreateWindowSurface(Vulkan::Instance, GLFW::Window, Vulkan::Allocator, &Vulkan::KHRSurface);
    // Vulkan::CheckResult(err);
    // Create Framebuffers
    // glfwGetFramebufferSize(GLFW::Window, (c32*)&Engine::WindowSize.x, (c32*)&Engine::WindowSize.y);
    // Vulkan::pWindow = &g_MainWindowData;
    SetupVulkanWindow(Vulkan::pWindow, Vulkan::KHRSurface, Engine::WindowSize.x, Engine::WindowSize.y);
    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    // Setup Dear ImGui style
    ImGuiStyle &style = ImGui::GetStyle();
    ImGui::StyleColorsDark();
    // Setup scaling
    style.ScaleAllSizes(main_scale); // Bake a fixed style scale. (until we have a solution for dynamic style scaling, changing this requires resetting Style + calling this again)
    style.FontScaleDpi = main_scale; // TODO Set initial font scale. (in docking branch: using io.ConfigDpiScaleFonts=true automatically overrides this for every window depending on the current monitor)
    // Setup Platform/Renderer backends
    // GLFW::Init(GLFW::Window, true);
    // Vulkan::InitInfo init_info = {};
    // init_info.Instance = Vulkan::Instance;
    // init_info.PhysicalDevice = Vulkan::PhysicalDevice;
    // init_info.Device = Vulkan::Device;
    // init_info.QueueFamily = Vulkan::QueueFamily;
    // init_info.Queue = Vulkan::Queue;
    // init_info.PipelineCache = Vulkan::PipelineCache;
    // init_info.DescriptorPool = Vulkan::DescriptorPool;
    // init_info.MinImageCount = Vulkan::MinImageCount;
    // init_info.ImageCount = Vulkan::pWindow->ImageCount;
    // init_info.Allocator = Vulkan::Allocator;
    // init_info.PipelineInfoMain.RenderPass = Vulkan::pWindow->RenderPass;
    // init_info.PipelineInfoMain.Subpass = 0;
    // init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    // init_info.CheckVkResultFn = Vulkan::CheckResult;
    // Vulkan::Init(&init_info);
    // Vulkan::Texture texture_data;
    // Vulkan::Texture texture_data2;
    // TODO file browser
    // c1 ret = LoadTextureFromFile("../assets/engine/Tristram, Henry Baker - Bethlehem (1872).jpg", &texture_data);
    // c1 ret2 = LoadTextureFromFile("../assets/engine/David Fairchild, Marian Fairchild - A solitary leaf-cutting bee (1914).jpg", &texture_data2);
    // assert(ret);
    // assert(ret2);
    // Load Fonts
    // - If fonts are not explicitly loaded, Dear ImGui will select an embedded font: either AddFontDefaultVector() or AddFontDefaultBitmap().
    //   This selection is based on (style.FontSizeBase * style.FontScaleMain * style.FontScaleDpi) reaching a threshold.
    // - You can load multiple fonts and use ImGui::PushFont()/PopFont() to select them.
    // - If a file cannot be loaded, AddFont functions will return a no. Please handle those errors in your code (e.g. use an assertion, display an error and quit).
    // - Read 'docs/FONTS.md' for more instructions and details.
    // - Use '#define IMGUI_ENABLE_FREETYPE' in your imconfig file to use FreeType for higher quality font rendering.
    // - Remember that in C/C++ if you want to include a backslash \ in a string literal you need to write a double backslash \\ !
    //io.Fonts->AddFontDefaultVector();
    //io.Fonts->AddFontDefaultBitmap();
    //io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\segoeui.ttf");
    //io.Fonts->AddFontFromFileTTF("../../misc/fonts/DroidSans.ttf");
    //io.Fonts->AddFontFromFileTTF("../../misc/fonts/Roboto-Medium.ttf");
    //io.Fonts->AddFontFromFileTTF("../../misc/fonts/Cousine-Regular.ttf");
    //ImFont* font = io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\ArialUni.ttf");
    //assert(font != no);
    // Main loop
    while (!glfwWindowShouldClose(GLFW::Window)) {
        // Poll and handle events (inputs, window resize, etc.)
        // You can read the io.WantCaptureMouse, io.WantCaptureKeyboard flags to tell if Dear ImGui wants to use your inputs.
        // - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application, or clear/overwrite your copy of the mouse data.
        // - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application, or clear/overwrite your copy of the keyboard data.
        // Generally you may always pass all inputs to Dear ImGui, and hide them from your application based on those two flags.
        glfwPollEvents();
        // Resize swap chain?
        c32 fb_width, fb_height;
        glfwGetFramebufferSize(GLFW::Window, &fb_width, &fb_height);
        if (fb_width > 0 && fb_height > 0 && (Vulkan::SwapChainRebuild || g_MainWindowData.Width != fb_width || g_MainWindowData.Height != fb_height)) {
            Vulkan::SetMinImageCount(Vulkan::MinImageCount);
            Vulkan::CreateOrResizeWindow(Vulkan::Instance, Vulkan::PhysicalDevice, Vulkan::Device, Vulkan::pWindow, Vulkan::QueueFamily, Vulkan::AllocationCallbacks, fb_width, fb_height, Vulkan::MinImageCount, 0);
            g_MainWindowData.FrameIndex = 0;
            Vulkan::SwapChainRebuild = false;
        }
        if (glfwGetWindowAttrib(GLFW::Window, GLFW_ICONIFIED) != 0) { GLFW::Sleep(10); continue; }
        // Start the Dear ImGui frame
        Vulkan::NewFrame();
        GLFW::NewFrame();
        ImGui::NewFrame();
        ImGui::ShowDemoWindow(no);
        DDDDisplay();
         // Rendering
        ImGui::Render();
        ImDrawData *draw_data = ImGui::GetDrawData();
        cc1 is_minimized = (draw_data->DisplaySize.x <= 0.f || draw_data->DisplaySize.y <= 0.f);
        if (!is_minimized) {
            Vulkan::pWindow->ClearValue.color.float32[0] = Engine::ClearColor.x * Engine::ClearColor.w;
            Vulkan::pWindow->ClearValue.color.float32[1] = Engine::ClearColor.y * Engine::ClearColor.w;
            Vulkan::pWindow->ClearValue.color.float32[2] = Engine::ClearColor.z * Engine::ClearColor.w;
            Vulkan::pWindow->ClearValue.color.float32[3] = Engine::ClearColor.w;
            FrameRender(Vulkan::pWindow, draw_data);
            FramePresent(Vulkan::pWindow);
        }
    }
    // err = vkDeviceWaitIdle(Vulkan::Device);
    // Vulkan::CheckResult(err);
    // RemoveTexture(&texture_data);
    // RemoveTexture(&texture_data2);
    Vulkan::Shutdown();
    GLFW::Shutdown();
    ImGui::DestroyContext();
    Vulkan::DestroyWindow(Vulkan::Instance, Vulkan::Device, &g_MainWindowData, Vulkan::AllocationCallbacks);
    vkDestroySurfaceKHR(Vulkan::Instance, g_MainWindowData.Surface, Vulkan::AllocationCallbacks);
    CleanupVulkan();
    glfwDestroyWindow(GLFW::Window);
    glfwTerminate();
    return 0;
}