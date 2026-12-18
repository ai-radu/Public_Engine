#pragma once
#include "imgui.h"
#include "imgui_internal.h"
#define GLFW_INCLUDE_NONE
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
#include <slang.h>
#include <slang-com-ptr.h>
#include <ktx.h>
#include <ktxvulkan.h>
//
#include "util.hpp"

#if defined(__has_include)
#if !__has_include(<X11/Xlib.h>) || !__has_include(<X11/extensions/Xrandr.h>)
#define IMGUI_IMPL_GLFW_DISABLE_X11
#endif
#if !__has_include(<wayland-client.h>)
#define IMGUI_IMPL_GLFW_DISABLE_WAYLAND
#endif
#endif

namespace Vulkan {
    
}
namespace GLFW {
    
}
namespace Engine {

}
namespace Input {
}
namespace Game {
}
namespace Editor {
}
namespace Audio {
}