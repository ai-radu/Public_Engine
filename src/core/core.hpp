#pragma once
#include "imgui.h"
#include "imgui_internal.h"
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#ifdef IMGUI_IMPL_VULKAN_USE_VOLK
#define VOLK_IMPLEMENTATION
#include <volk.h>
#endif
#include "stb_image.h"
#include <vulkan/vulkan_raii.hpp>
#include "vk_mem_alloc.h"
#include "tiny_obj_loader.h"
//
#include "util.hpp"

namespace Engine {
    inline v4 ClearColor = v4(.45f, .55f, .6f, 1.f);
    inline v2 WindowSize = v2(1024.f, 768.f);
};
namespace Editor {
    // void Display(TextureData texture_data, TextureData texture_data2);
};
#if defined(__has_include)
#if !__has_include(<X11/Xlib.h>) || !__has_include(<X11/extensions/Xrandr.h>)
#define IMGUI_IMPL_GLFW_DISABLE_X11
#endif
#if !__has_include(<wayland-client.h>)
#define IMGUI_IMPL_GLFW_DISABLE_WAYLAND
#endif
#endif
// GLFW
#if !defined(IMGUI_IMPL_GLFW_DISABLE_X11) && (defined(__linux__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__) || defined(__DragonFly__))
#define GLFW_HAS_X11        1
#else
#define GLFW_HAS_X11        0
#endif
#if !defined(IMGUI_IMPL_GLFW_DISABLE_WAYLAND) && (defined(__linux__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__) || defined(__DragonFly__))
#define GLFW_HAS_WAYLAND    1
#else
#define GLFW_HAS_WAYLAND    0
#endif
#ifdef _WIN32
#undef APIENTRY
#ifndef GLFW_EXPOSE_NATIVE_WIN32    // for glfwGetWin32Window()
#define GLFW_EXPOSE_NATIVE_WIN32
#endif
#include <GLFW/glfw3native.h>
#elif defined(__APPLE__)
#ifndef GLFW_EXPOSE_NATIVE_COCOA    // for glfwGetCocoaWindow()
#define GLFW_EXPOSE_NATIVE_COCOA
#endif
#include <GLFW/glfw3native.h>
#elif GLFW_HAS_X11
#ifndef GLFW_EXPOSE_NATIVE_X11      // for glfwGetX11Display(), glfwGetX11Window() on Freedesktop (Linux, BSD, etc.)
#define GLFW_EXPOSE_NATIVE_X11
#endif
#include <GLFW/glfw3native.h>
#endif
#undef Status                   // X11 headers are leaking this.
#ifndef _WIN32
#include <unistd.h>             // for usleep()
#endif
#include <stdio.h>              // for snprintf()
// We gather version tests as define in order to easily see which features are version-dependent.
#define GLFW_VERSION_COMBINED           (GLFW_VERSION_MAJOR * 1000 + GLFW_VERSION_MINOR * 100 + GLFW_VERSION_REVISION)
#define GLFW_HAS_CREATECURSOR           (GLFW_VERSION_COMBINED >= 3100) // 3.1+ glfwCreateCursor()
#define GLFW_HAS_PER_MONITOR_DPI        (GLFW_VERSION_COMBINED >= 3300) // 3.3+ glfwGetMonitorContentScale
#ifdef GLFW_RESIZE_NESW_CURSOR          // Let's be nice to people who pulled GLFW between 2019-04-16 (3.4 define) and 2019-11-29 (cursors defines) // FIXME: Remove when GLFW 3.4 is released?
#define GLFW_HAS_NEW_CURSORS            (GLFW_VERSION_COMBINED >= 3400) // 3.4+ GLFW_RESIZE_ALL_CURSOR, GLFW_RESIZE_NESW_CURSOR, GLFW_RESIZE_NWSE_CURSOR, GLFW_NOT_ALLOWED_CURSOR
#else
#define GLFW_HAS_NEW_CURSORS            (0)
#endif
#define GLFW_HAS_GAMEPAD_API            (GLFW_VERSION_COMBINED >= 3300) // 3.3+ glfwGetGamepadState() new api
#define GLFW_HAS_GETKEYNAME             (GLFW_VERSION_COMBINED >= 3200) // 3.2+ glfwGetKeyName()
#define GLFW_HAS_GETERROR               (GLFW_VERSION_COMBINED >= 3300) // 3.3+ glfwGetError()
#define GLFW_HAS_GETPLATFORM            (GLFW_VERSION_COMBINED >= 3400) // 3.4+ glfwGetPlatform()
#define GLFW_HAS_LOCK_KEY_MODS          (GLFW_VERSION_COMBINED >= 3300) // 3.3+ GLFW_LOCK_KEY_MODS, GLFW_MOD_NUM_LOCK
namespace GLFW {
    inline GLFWwindow *Window = no;
    struct WindowToContext {
        GLFWwindow *Window;
        ImGuiContext *Context;
    };
    inline ImVector<GLFW::WindowToContext> g_ContextMap;
    struct Data {
        ImGuiContext *Context;
        GLFWwindow *Window;
        f64 Time;
        GLFWwindow *MouseWindow;
        #if GLFW_HAS_CREATECURSOR
        GLFWcursor *MouseCursors[ImGuiMouseCursor_COUNT];
        GLFWcursor *LastMouseCursor;
        #endif
        c1 MouseIgnoreButtonUpWaitForFocusLoss;
        c1 MouseIgnoreButtonUp;
        v2 LastValidMousePos;
        GLFWwindow *KeyOwnerWindows[GLFW_KEY_LAST];
        c1 IsWayland;
        c1 IsLockKeyMods;
        c1 InstalledCallbacks;
        c1 WantUpdateMonitors;
        c1 CallbacksChainForAllWindows;
        c8 BackendPlatformName[40];
        // Chain GLFW callbacks: our callbacks will call the user's previously installed callbacks, if any.
        GLFWwindowfocusfun PrevUserCallbackWindowFocus;
        GLFWcursorposfun PrevUserCallbackCursorPos;
        GLFWcursorenterfun PrevUserCallbackCursorEnter;
        GLFWmousebuttonfun PrevUserCallbackMousebutton;
        GLFWscrollfun PrevUserCallbackScroll;
        GLFWkeyfun PrevUserCallbackKey;
        GLFWcharfun PrevUserCallbackChar;
        GLFWmonitorfun PrevUserCallbackMonitor;
        #ifdef _WIN32
        WNDPROC PrevWndProc;
        #endif
        Data() { memset((void*)this, 0, sizeof(*this)); }
    };
    struct ViewportData {
        GLFWwindow* Window; // Stored in ImGuiViewport::PlatformHandle
        c1 WindowOwned;
        c32 IgnoreWindowPosEventFrame;
        c32 IgnoreWindowSizeEventFrame;
        c32 LastMousePassthrough; // Last value given to GLFW_MOUSE_PASSTHROUGH, -1 = never set
        #ifdef _WIN32
        WNDPROC PrevWndProc;
        #endif
        ViewportData() { memset((void*)this, 0, sizeof(*this)); IgnoreWindowSizeEventFrame = IgnoreWindowPosEventFrame = LastMousePassthrough = -1; }
        ~ViewportData() { assert(Window == no); }
    };
    void CheckResult(c32 error, cc8 *description);
    c1 Init(GLFWwindow *window, c1 install_callbacks);
    c1 IsWayland();
    c1 ShouldChainCallback(GLFW::Data *bd, GLFWwindow *window);
    ImGuiContext* GetContextMap(GLFWwindow *window);
    void AddContextMap(GLFWwindow *window, ImGuiContext *ctx);
    void RemoveContextMap(GLFWwindow *window);
    GLFW::Data *GetBackendData();
    GLFW::Data *GetBackendData(GLFWwindow *window);
    void SetWindowMousePassthrough(ImGuiViewport *viewport, c1 enabled);
    void WindowCloseCallback(GLFWwindow *window);
    void WindowFocusCallback(GLFWwindow *window, c32 focused);
    c32 TranslateUntranslatedKey(c32 key, c32 scancode);
    ImGuiKey KeyToImGuiKey(GLFWwindow *window, c32 keycode, c32 scancode, c32 mods);
    void UpdateKeyModifiers(ImGuiIO &io, GLFWwindow *window);
    void UpdateMouseData();
    void UpdateMouseCursor();
    void UpdateGamepads();
    void GetWindowSizeAndFramebufferScale(GLFWwindow *window, v2 *out_size, v2 *out_framebuffer_scale);
    void Shutdown();
    void NewFrame();
    // Emscripten related initialization phase methods (call after ImGui_ImplGlfw_InitForOpenGL)
    #ifdef __EMSCRIPTEN__
    void InstallEmscriptenCallbacks(GLFWwindow *window, cc8 *canvas_selector);
    #endif
    // GLFW callbacks install
    // - When calling Init with 'install_callbacks=true': ImGui_ImplGlfw_InstallCallbacks() is called. GLFW callbacks will be installed for you. They will chain-call user's previously installed callbacks, if any.
    // - When calling Init with 'install_callbacks=false': GLFW callbacks won't be installed. You will need to call individual function yourself from your own GLFW callbacks.
    void InstallCallbacks(GLFWwindow *window);
    void RestoreCallbacks(GLFWwindow *window);
    // GLFW callbacks options: // - Set 'chain_for_all_windows=true' to enable chaining callbacks for all windows (including secondary viewports created by backends or by user)
    void SetCallbacksChainForAllWindows(c1 chain_for_all_windows);
    // allbacks (individual callbacks to call yourself if you didn't install callbacks)
    void CursorEnterCallback(GLFWwindow *window, c32 entered);
    void CursorPosCallback(GLFWwindow *window, f64 x, f64 y);
    void MouseButtonCallback(GLFWwindow *window, c32 button, c32 action, c32 mods);
    void ScrollCallback(GLFWwindow *window, f64 xoffset, f64 yoffset);
    void KeyCallback(GLFWwindow *window, c32 key, c32 scancode, c32 action, c32 mods);
    void CharCallback(GLFWwindow *window, u32 c);
    void MonitorCallback(GLFWmonitor *monitor, c32 event);
    // helpers
    void Sleep(c32 milliseconds);
    f32 GetContentScaleForWindow(GLFWwindow *window);
    f32 GetContentScaleForMonitor(GLFWmonitor *monitor);
};
// Backend uses a small number of descriptors per font atlas + as many as additional calls done to ImGui_ImplVulkan_AddTexture().
#define VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE (8) // Minimum per atlas
#define VULKAN_MINIMUM_SAMPLER_POOL_SIZE (2) // Minimum for linear + nearest
namespace Vulkan {
    inline str SelectedDevice = shh;
    inline PFN_vkCmdBeginRenderingKHR Funcs_vkCmdBeginRenderingKHR;
    inline PFN_vkCmdEndRenderingKHR Funcs_vkCmdEndRenderingKHR;
    inline VkAllocationCallbacks *AllocationCallbacks = no;
    inline VmaAllocator Allocator = VK_NULL_HANDLE;
    inline VkPhysicalDevice PhysicalDevice = VK_NULL_HANDLE;
    inline VkDevice Device = VK_NULL_HANDLE;
    inline u32 QueueFamily = (u32)-1;
    inline VkQueue Queue = VK_NULL_HANDLE;
    inline VkPipelineCache PipelineCache = VK_NULL_HANDLE;
    inline VkDescriptorPool DescriptorPool = VK_NULL_HANDLE;
    inline u32 MinImageCount = 2;
    inline c1 SwapChainRebuild = false;
    inline VkDebugReportCallbackEXT DebugReport = VK_NULL_HANDLE;
    inline VkInstance Instance = VK_NULL_HANDLE;
    struct Texture {
        std::filesystem::path Path;
        VkDescriptorSet DescriptorSet;
        c32 Width;
        c32 Height;
        c32 Channels;
        VkDeviceMemory Memory;
        VkImage Image;
        VkImageView ImageView;
        VkBuffer UploadBuffer;
        VkDeviceMemory UploadBufferMemory;
        Texture() { memset((void*)this, 0, sizeof(*this)); }
    };
    // Specify settings to create pipeline and swapchain
    struct PipelineInfo {
        // For Main viewport only
        VkRenderPass RenderPass; // Ignored if using dynamic rendering
        // For Main and Secondary viewports
        u32 Subpass;
        VkSampleCountFlagBits MSAASamples = {}; // 0 defaults to VK_SAMPLE_COUNT_1_BIT
        ImVector<VkDynamicState> ExtraDynamicStates; // Optional, allows to insert more dynamic states into our VkPipeline
        #ifdef IMGUI_IMPL_VULKAN_HAS_DYNAMIC_RENDERING
        VkPipelineRenderingCreateInfoKHR PipelineRenderingCreateInfo; // Optional, valid if .sType == VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR
        #endif
        // For Secondary viewports only (created/managed by backend)
        VkImageUsageFlags SwapChainImageUsage; // Extra flags for vkCreateSwapchainKHR() calls for secondary viewports. We automatically add VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT. You can add e.g. VK_IMAGE_USAGE_TRANSFER_SRC_BIT if you need to capture from viewports.
    };
    // Initialization data, for Vulkan_Init()
    // [Please zero-clear before use!]
    // - About descriptor pool:
    //   - A VkDescriptorPool should be created with VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
    //     and must contain a pool size large enough to hold a small number of VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER descriptors.
    //   - As a convenience, by setting DescriptorPoolSize > 0 the backend will create one for you.
    // - About dynamic rendering:
    //   - When using dynamic rendering, set UseDynamicRendering=true + fill PipelineInfoMain.PipelineRenderingCreateInfo structure.
    //   - PipelineRenderingCreateInfo may describe multiple color attachments: we render to the first one and leave the others untouched. This requires the 'independentBlend' device feature.
    struct InitInfo { // always latest currently 1.3
        VkInstance Instance;
        VkPhysicalDevice PhysicalDevice;
        VkDevice Device;
        u32 QueueFamily;
        VkQueue Queue;
        VkDescriptorPool DescriptorPool; // See requirements in note above; ignored if using DescriptorPoolSize > 0
        u32 DescriptorPoolSize; // Optional: set to create internal ImageView descriptor pool automatically instead of using DescriptorPool.
        u32 MinImageCount; // >= 2
        u32 ImageCount; // >= MinImageCount
        VkPipelineCache PipelineCache; // Optional
        // Pipeline
        Vulkan::PipelineInfo PipelineInfoMain; // Infos for Main Viewport (created by app/user)
        Vulkan::PipelineInfo PipelineInfoForViewports; // Infos for Secondary Viewports (created by backend)
        //VkPipelineRenderingCreateInfoKHR PipelineRenderingCreateInfo; // Since 2025/09/26: set 'PipelineInfoMain.PipelineRenderingCreateInfo' instead
        // (Optional) Dynamic Rendering
        // Need to explicitly enable VK_KHR_dynamic_rendering extension to use this, even for Vulkan 1.3 + setup PipelineInfoMain.PipelineRenderingCreateInfo and PipelineInfoViewports.PipelineRenderingCreateInfo.
        c1 UseDynamicRendering;
        // (Optional) Allocation, Debugging
        const VkAllocationCallbacks *Allocator;
        void (*CheckVkResultFn)(VkResult err);
        VkDeviceSize MinAllocationSize; // Minimum allocation size. Set to 1024*1024 to satisfy zealous best practices validation layer and waste a little memory.
        // (Optional) Customize default vertex/fragment shaders.
        // - if .sType == VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO we use specified structs, otherwise we use defaults.
        // - Shader inputs/outputs need to match ours. Code/data pointed to by the structure needs to survive for the whole duration of backend usage.
        VkShaderModuleCreateInfo CustomShaderVertCreateInfo;
        VkShaderModuleCreateInfo CustomShaderFragCreateInfo;
    };
    // [BETA] Selected render state data shared with callbacks.
    // This is temporarily stored in GetPlatformIO().Renderer_RenderState during the ImGui_ImplVulkan_RenderDrawData() call.
    //      ImGui_ImplVulkan_RenderState* render_state = (ImGui_ImplVulkan_RenderState*)ImGui::GetPlatformIO().Renderer_RenderState;
    struct RenderState {
        VkCommandBuffer CommandBuffer;
        VkPipeline Pipeline;
        VkPipelineLayout PipelineLayout;
    };
    inline VkSurfaceKHR KHRSurface;
    inline VkPresentModeKHR PresentModes[] = {
        VK_PRESENT_MODE_MAILBOX_KHR,
        VK_PRESENT_MODE_IMMEDIATE_KHR,
        VK_PRESENT_MODE_FIFO_KHR,
        VK_PRESENT_MODE_FIFO_RELAXED_KHR
    };
    inline c32 ThisPresentMode = 2;
    struct FrameRenderBuffers { // Reusable buffers used for rendering 1 current in-flight frame, for ImGui_ImplVulkan_RenderDrawData() [Please zero-clear before use!]
        VkDeviceMemory VertexBufferMemory;
        VkDeviceMemory IndexBufferMemory;
        VkDeviceSize VertexBufferSize;
        VkDeviceSize IndexBufferSize;
        VkBuffer VertexBuffer;
        VkBuffer IndexBuffer;
    };
    struct WindowRenderBuffers { // Each viewport will hold 1 ImGui_ImplVulkanH_WindowRenderBuffers [Please zero-clear before use!]
        u32 Index;
        u32 Count;
        ImVector<Vulkan::FrameRenderBuffers> FrameRenderBuffers;
    };
    struct Frame {
        VkCommandPool CommandPool;
        VkCommandBuffer CommandBuffer;
        VkFence Fence;
        VkImage Backbuffer;
        VkImageView BackbufferView;
        VkFramebuffer Framebuffer;
    };
    struct FrameSemaphores {
        VkSemaphore ImageAcquiredSemaphore;
        VkSemaphore RenderCompleteSemaphore;
    };
    struct Window {
        // Input
        static inline c1 UseDynamicRendering;
        static inline VkSurfaceKHR Surface; // Surface created and destroyed by caller.
        static inline VkSurfaceFormatKHR SurfaceFormat;
        static inline VkPresentModeKHR PresentMode;
        static inline VkAttachmentDescription AttachmentDesc; // RenderPass creation: main attachment description.
        static inline VkClearValue ClearValue; // RenderPass creation: clear value when using VK_ATTACHMENT_LOAD_OP_CLEAR.
        // Internal
        static inline c32 Width; // Generally same as passed to Vulkan_CreateOrResizeWindow()
        static inline c32 Height;
        static inline VkSwapchainKHR Swapchain;
        static inline VkRenderPass RenderPass;
        static inline u32 FrameIndex; // Current frame being rendered to (0 <= FrameIndex < FrameInFlightCount)
        static inline u32 ImageCount; // Number of simultaneous in-flight frames (returned by vkGetSwapchainImagesKHR, usually derived from min_image_count)
        static inline u32 SemaphoreCount; // Number of simultaneous in-flight frames + 1, to be able to use it in vkAcquireNextImageKHR
        static inline u32 SemaphoreIndex; // Current set of swapchain wait semaphores we're using (needs to be distinct from per frame data)
        static inline ImVector<Vulkan::Frame> Frames;
        static inline ImVector<Vulkan::FrameSemaphores> FrameSemaphores;
        Window() {
            memset((void*)this, 0, sizeof(*this));
            // Parameters to create SwapChain
            PresentMode = VK_PRESENT_MODE_MAX_ENUM_KHR; // Ensure we get an error if user doesn't set this.
            // Parameters to create RenderPass
            AttachmentDesc.format = VK_FORMAT_UNDEFINED; // Will automatically use wd->SurfaceFormat.format.
            AttachmentDesc.samples = VK_SAMPLE_COUNT_1_BIT;
            AttachmentDesc.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
            AttachmentDesc.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            AttachmentDesc.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            AttachmentDesc.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            AttachmentDesc.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            AttachmentDesc.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        }
    };
    inline Vulkan::Window *pWindow;
    struct Data {
        Vulkan::InitInfo VulkanInitInfo;
        Vulkan::RenderState *RenderState; // == ImGui::GetPlatformIO().Renderer_RenderState during rendering.
        VkDeviceSize BufferMemoryAlignment;
        VkDeviceSize NonCoherentAtomSize;
        VkPipelineCreateFlags PipelineCreateFlags;
        VkDescriptorSetLayout DescriptorSetLayoutTexture;
        VkDescriptorSetLayout DescriptorSetLayoutSampler;
        VkPipelineLayout PipelineLayout;
        VkPipeline Pipeline; // pipeline for main render pass (created by app)
        VkPipeline PipelineForViewports; // pipeline for secondary viewports (created by backend)
        VkShaderModule ShaderModuleVert;
        VkShaderModule ShaderModuleFrag;
        VkDescriptorPool DescriptorPool;
        ImVector<VkFormat> PipelineRenderingCreateInfoColorAttachmentFormats; // Deep copy of format array
        // Texture management
        VkSampler SamplerLinear;
        VkSampler SamplerNearest;
        VkDescriptorSet SamplerLinearDS;
        VkDescriptorSet SamplerNearestDS;
        VkCommandPool TexCommandPool;
        VkCommandBuffer TexCommandBuffer;
        // Render buffers for main window
        Vulkan::WindowRenderBuffers MainWindowRenderBuffers;
        // Vulkan function pointers loaded for this context
        #ifdef IMGUI_IMPL_VULKAN_USE_LOADER
        ImGui_ImplVulkan_Functions  Functions;
        #endif
        Data() {
            memset((void*)this, 0, sizeof(*this));
            BufferMemoryAlignment = 256;
            NonCoherentAtomSize = 64;
        }
    };
    struct ViewportData { // For multi-viewport support:  Helper structure we store in the void *RendererUserData field of each ImGuiViewport to easily retrieve our backend data.
        Vulkan::Window Window; // Used by secondary viewports only
        Vulkan::WindowRenderBuffers RenderBuffers; // Used by all viewports
        c1 WindowOwned;
        c1 SwapChainNeedRebuild; // Flag when viewport swapchain resized in the middle of processing a frame
        c1 SwapChainSuboptimal; // Flag when VK_SUBOPTIMAL_KHR was returned.
        ViewportData() { WindowOwned = SwapChainNeedRebuild = SwapChainSuboptimal = false; memset((void*)&RenderBuffers, 0, sizeof(RenderBuffers)); }
        ~ViewportData() { }
    };
    c1 Init(Vulkan::InitInfo *info);
    c1 CreateDeviceObjects();
    c1 LoadFunctions(PFN_vkVoidFunction(*loader_func)(cc8 *function_name, void *user_data), void *user_data);
    c32 GetMinImageCountFromPresentMode(VkPresentModeKHR present_mode);
    u32 MemoryType(VkMemoryPropertyFlags properties, u32 type_bits);
    u32 SelectQueueFamilyIndex(VkPhysicalDevice physical_device);
    Vulkan::RenderState *GetRenderState();
    Vulkan::Data *GetBackendData();
    Vulkan::Window *GetWindowDataFromViewport(ImGuiViewport *viewport); // Access to Vulkan objects associated with a viewport (e.g. to export a screenshot)
    VkPipeline CreatePipeline(VkDevice device, const VkAllocationCallbacks *allocator, VkPipelineCache pipelineCache, const Vulkan::PipelineInfo *info);
    VkDescriptorSet AddTexture(VkImageView image_view, VkImageLayout image_layout);
    VkDescriptorSet CreateSamplerDS(VkSampler sampler);
    VkPhysicalDevice SelectPhysicalDevice(VkInstance instance);
    VkSurfaceFormatKHR SelectSurfaceFormat(VkPhysicalDevice physical_device, VkSurfaceKHR surface, const VkFormat *request_formats, c32 request_formats_count, VkColorSpaceKHR request_color_space);
    VkPresentModeKHR SelectPresentMode(VkPhysicalDevice physical_device, VkSurfaceKHR surface, const VkPresentModeKHR *request_modes, c32 request_modes_count);

    // (Advanced) Use e.g. if you need to recreate pipeline without reinitializing the backend (see #8110, #8111)
    // The main window pipeline will be created by Vulkan_Init() if possible (== RenderPass xor (UseDynamicRendering && PipelineRenderingCreateInfo->sType == VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR))
    // Else, the pipeline can be created, or re-created, using ImGui_ImplVulkan_CreateMainPipeline() before rendering.
    
    void CheckResult(VkResult err);
    void LoadDynamicRenderingFunctions(PFN_vkVoidFunction(*loader_func)(cc8 *function_name, void *user_data), void *user_data);
    void CreateShaderModules(VkDevice device, const VkAllocationCallbacks *allocator);
    void DrawCallback_ResetRenderState(const ImDrawList*, const ImDrawCmd*);
    void DrawCallback_SetSamplerLinear(const ImDrawList*, const ImDrawCmd*);
    void DrawCallback_SetSamplerNearest(const ImDrawList*, const ImDrawCmd*);
    void SetupRenderState(ImDrawData *draw_data, VkPipeline pipeline, VkCommandBuffer command_buffer, Vulkan::FrameRenderBuffers *rb, c32 fb_width, c32 fb_height);
    void CreateOrResizeBuffer(VkBuffer &buffer, VkDeviceMemory &buffer_memory, VkDeviceSize &buffer_size, VkDeviceSize new_size, VkBufferUsageFlagBits usage);
    void CreateDescriptorSetLayout(VkDescriptorSetLayout *p_layout, VkDescriptorType descriptor_type);
    void CreateMainPipeline(const Vulkan::PipelineInfo *info);
    void SetMinImageCount(u32 min_image_count);
    void RemoveTexture(VkDescriptorSet descriptor_set);
    void DestroyTexture(ImTextureData *tex);
    void UpdateTexture(ImTextureData *tex);
    void NewFrame();
    void SwapBuffers(ImGuiViewport *viewport, void*);
    void CreateWindowSwapChain(VkPhysicalDevice physical_device, VkDevice device, Vulkan::Window *window, const VkAllocationCallbacks *allocator, c32 w, c32 h, u32 min_image_count, VkImageUsageFlags image_usage);
    void CreateWindowCommandBuffers(VkPhysicalDevice physical_device, VkDevice device, Vulkan::Window *window, u32 queue_family, const VkAllocationCallbacks *allocator);
    void CreateWindow(ImGuiViewport *viewport);
    void SetWindowSize(ImGuiViewport *viewport, v2 size);
    // void RenderWindow(ImGuiViewport *viewport, void*);
    void CreateOrResizeWindow(VkInstance instance, VkPhysicalDevice physical_device, VkDevice device, Vulkan::Window *window, u32 queue_family, const VkAllocationCallbacks *allocator, c32 w, c32 h, u32 min_image_count, VkImageUsageFlags image_usage);
    void RenderDrawData(ImDrawData *draw_data, VkCommandBuffer command_buffer, VkPipeline pipeline);
    void DestroyDeviceObjects();
    void DestroyWindow(ImGuiViewport *viewport);
    void DestroyFrame(VkDevice device, Vulkan::Frame *fd, const VkAllocationCallbacks *allocator);
    void DestroyFrameSemaphores(VkDevice device, Vulkan::FrameSemaphores *fsd, const VkAllocationCallbacks *allocator);
    void DestroyFrameRenderBuffers(VkDevice device, Vulkan::FrameRenderBuffers *buffers, const VkAllocationCallbacks *allocator);
    void DestroyWindowRenderBuffers(VkDevice device, Vulkan::WindowRenderBuffers *buffers, const VkAllocationCallbacks *allocator);
    void DestroyAllViewportsRenderBuffers(VkDevice device, const VkAllocationCallbacks *allocator);
    void DestroyWindow(VkInstance instance, VkDevice device, Vulkan::Window *window, const VkAllocationCallbacks *allocator);
    void Shutdown();
};
namespace Audio {
};
namespace Input {
};
namespace Game {
};