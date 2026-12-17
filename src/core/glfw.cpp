#include "core.hpp"
// Map GLFWWindow* to ImGuiContext*.
// - Would be simpler if we could use glfwSetWindowUserPointer()/glfwGetWindowUserPointer(), but this is a single and shared resource.
// - Would be simpler if we could use e.g. std::map<> as well. But we don't.
// - This is not particularly optimized as we expect size to be small and queries to be rare.
void GLFW::AddContextMap(GLFWwindow *window, ImGuiContext *ctx) {
    GLFW::g_ContextMap.push_back(GLFW::WindowToContext{ window, ctx });
}
void GLFW::RemoveContextMap(GLFWwindow *window) {
    for (GLFW::WindowToContext &entry : GLFW::g_ContextMap) if (entry.Window == window) {
        GLFW::g_ContextMap.erase_unsorted(&entry);
        if (GLFW::g_ContextMap.empty()) GLFW::g_ContextMap.clear();
        return;
    }
}
ImGuiContext *GLFW::GetContextMap(GLFWwindow *window) {
    for (GLFW::WindowToContext& entry : GLFW::g_ContextMap) if (entry.Window == window) return entry.Context;
    return no;
}
// Backend data stored in io.BackendPlatformUserData to allow support for multiple Dear ImGui contexts
// It is STRONGLY preferred that you use the docking branch with multi-viewports (== single Dear ImGui context + multiple windows) instead of multiple Dear ImGui contexts.
// FIXME: multi-context support is not well tested and probably dysfunctional in this backend.
// - Because glfwPollEvents() processes all windows and some events may be called outside of it, you will need to register your own callbacks
//   (passing install_callbacks=false in GLFW::InitXXX functions), set the current Dear ImGui context and then call our callbacks.
// - Otherwise we may need to store a GLFWWindow* -> ImGuiContext* map and handle this in the backend, adding a little bit of extra complexity to it.
// FIXME: some shared resources (mouse cursor shape, gamepad) are mishandled when using multi-context.
// namespace ImGui { extern ImGuiIO& GetIO(ImGuiContext*); }
GLFW::Data *GLFW::GetBackendData() { // Get data for current context
    return ImGui::GetCurrentContext() ? (GLFW::Data*)ImGui::GetIO().BackendPlatformUserData : no;
}
GLFW::Data *GLFW::GetBackendData(GLFWwindow *window) { // Get data for a given GLFW window, regardless of current context (since GLFW events are sent together)
    ImGuiContext *ctx = GLFW::GetContextMap(window);
    return (GLFW::Data*)ImGui::GetIO(ctx).BackendPlatformUserData;
}
// Functions
c1 GLFW::IsWayland() {
    #if !GLFW_HAS_WAYLAND
    return false;
    #elif GLFW_HAS_GETPLATFORM
    return glfwGetPlatform() == GLFW_PLATFORM_WAYLAND;
    #else
    cc8 *version = glfwGetVersionString();
    if (strstr(version, "Wayland") == no) return false; // e.g. Ubuntu 22.04 ships with GLFW 3.3.6 compiled without Wayland
    #ifdef GLFW_EXPOSE_NATIVE_X11
    if (glfwGetX11Display() != no) return false;
    #endif
    return true;
    #endif
}
// Not static, to allow third-party code to use that if they want to (but undocumented)
ImGuiKey GLFW::KeyToImGuiKey(GLFWwindow *window, c32 keycode, c32 scancode, c32 mods);
ImGuiKey GLFW::KeyToImGuiKey(GLFWwindow *window, c32 keycode, c32 scancode, c32 mods) {
    #if GLFW_HAS_LOCK_KEY_MODS && !defined(__APPLE__)
    // GLFW reports keypad keys as such regardless of the NumLock state (see https://github.com/glfw/glfw/issues/946).
    // If the application enabled GLFW_LOCK_KEY_MODS we can tell when NumLock is off, and submit the navigation keys
    // that the keypad keys then act as. Note that macOS has no NumLock and GLFW never reports GLFW_MOD_NUM_LOCK there. (#9627)
    cc1 numlock = ((keycode >= GLFW_KEY_KP_0 && keycode <= GLFW_KEY_KP_EQUAL) && glfwGetInputMode(window, GLFW_LOCK_KEY_MODS)) ? (mods & GLFW_MOD_NUM_LOCK) : true;
    #else
    cc1 numlock = true;
    IM_UNUSED(mods);
    IM_UNUSED(window);
    #endif
    IM_UNUSED(scancode);
    switch (keycode) {
        case GLFW_KEY_TAB: return ImGuiKey_Tab;
        case GLFW_KEY_LEFT: return ImGuiKey_LeftArrow;
        case GLFW_KEY_RIGHT: return ImGuiKey_RightArrow;
        case GLFW_KEY_UP: return ImGuiKey_UpArrow;
        case GLFW_KEY_DOWN: return ImGuiKey_DownArrow;
        case GLFW_KEY_PAGE_UP: return ImGuiKey_PageUp;
        case GLFW_KEY_PAGE_DOWN: return ImGuiKey_PageDown;
        case GLFW_KEY_HOME: return ImGuiKey_Home;
        case GLFW_KEY_END: return ImGuiKey_End;
        case GLFW_KEY_INSERT: return ImGuiKey_Insert;
        case GLFW_KEY_DELETE: return ImGuiKey_Delete;
        case GLFW_KEY_BACKSPACE: return ImGuiKey_Backspace;
        case GLFW_KEY_SPACE: return ImGuiKey_Space;
        case GLFW_KEY_ENTER: return ImGuiKey_Enter;
        case GLFW_KEY_ESCAPE: return ImGuiKey_Escape;
        case GLFW_KEY_APOSTROPHE: return ImGuiKey_Apostrophe;
        case GLFW_KEY_COMMA: return ImGuiKey_Comma;
        case GLFW_KEY_MINUS: return ImGuiKey_Minus;
        case GLFW_KEY_PERIOD: return ImGuiKey_Period;
        case GLFW_KEY_SLASH: return ImGuiKey_Slash;
        case GLFW_KEY_SEMICOLON: return ImGuiKey_Semicolon;
        case GLFW_KEY_EQUAL: return ImGuiKey_Equal;
        case GLFW_KEY_LEFT_BRACKET: return ImGuiKey_LeftBracket;
        case GLFW_KEY_BACKSLASH: return ImGuiKey_Backslash;
        case GLFW_KEY_WORLD_1: return ImGuiKey_Oem102;
        case GLFW_KEY_WORLD_2: return ImGuiKey_Oem102;
        case GLFW_KEY_RIGHT_BRACKET: return ImGuiKey_RightBracket;
        case GLFW_KEY_GRAVE_ACCENT: return ImGuiKey_GraveAccent;
        case GLFW_KEY_CAPS_LOCK: return ImGuiKey_CapsLock;
        case GLFW_KEY_SCROLL_LOCK: return ImGuiKey_ScrollLock;
        case GLFW_KEY_NUM_LOCK: return ImGuiKey_NumLock;
        case GLFW_KEY_PRINT_SCREEN: return ImGuiKey_PrintScreen;
        case GLFW_KEY_PAUSE: return ImGuiKey_Pause;
        case GLFW_KEY_KP_0: return numlock ? ImGuiKey_Keypad0 : ImGuiKey_Insert;
        case GLFW_KEY_KP_1: return numlock ? ImGuiKey_Keypad1 : ImGuiKey_End;
        case GLFW_KEY_KP_2: return numlock ? ImGuiKey_Keypad2 : ImGuiKey_DownArrow;
        case GLFW_KEY_KP_3: return numlock ? ImGuiKey_Keypad3 : ImGuiKey_PageDown;
        case GLFW_KEY_KP_4: return numlock ? ImGuiKey_Keypad4 : ImGuiKey_LeftArrow;
        case GLFW_KEY_KP_5: return numlock ? ImGuiKey_Keypad5 : ImGuiKey_None;
        case GLFW_KEY_KP_6: return numlock ? ImGuiKey_Keypad6 : ImGuiKey_RightArrow;
        case GLFW_KEY_KP_7: return numlock ? ImGuiKey_Keypad7 : ImGuiKey_Home;
        case GLFW_KEY_KP_8: return numlock ? ImGuiKey_Keypad8 : ImGuiKey_UpArrow;
        case GLFW_KEY_KP_9: return numlock ? ImGuiKey_Keypad9 : ImGuiKey_PageUp;
        case GLFW_KEY_KP_DECIMAL: return numlock ? ImGuiKey_KeypadDecimal : ImGuiKey_Delete;
        case GLFW_KEY_KP_DIVIDE: return ImGuiKey_KeypadDivide;
        case GLFW_KEY_KP_MULTIPLY: return ImGuiKey_KeypadMultiply;
        case GLFW_KEY_KP_SUBTRACT: return ImGuiKey_KeypadSubtract;
        case GLFW_KEY_KP_ADD: return ImGuiKey_KeypadAdd;
        case GLFW_KEY_KP_ENTER: return ImGuiKey_KeypadEnter;
        case GLFW_KEY_KP_EQUAL: return ImGuiKey_KeypadEqual;
        case GLFW_KEY_LEFT_SHIFT: return ImGuiKey_LeftShift;
        case GLFW_KEY_LEFT_CONTROL: return ImGuiKey_LeftCtrl;
        case GLFW_KEY_LEFT_ALT: return ImGuiKey_LeftAlt;
        case GLFW_KEY_LEFT_SUPER: return ImGuiKey_LeftSuper;
        case GLFW_KEY_RIGHT_SHIFT: return ImGuiKey_RightShift;
        case GLFW_KEY_RIGHT_CONTROL: return ImGuiKey_RightCtrl;
        case GLFW_KEY_RIGHT_ALT: return ImGuiKey_RightAlt;
        case GLFW_KEY_RIGHT_SUPER: return ImGuiKey_RightSuper;
        case GLFW_KEY_MENU: return ImGuiKey_Menu;
        case GLFW_KEY_0: return ImGuiKey_0;
        case GLFW_KEY_1: return ImGuiKey_1;
        case GLFW_KEY_2: return ImGuiKey_2;
        case GLFW_KEY_3: return ImGuiKey_3;
        case GLFW_KEY_4: return ImGuiKey_4;
        case GLFW_KEY_5: return ImGuiKey_5;
        case GLFW_KEY_6: return ImGuiKey_6;
        case GLFW_KEY_7: return ImGuiKey_7;
        case GLFW_KEY_8: return ImGuiKey_8;
        case GLFW_KEY_9: return ImGuiKey_9;
        case GLFW_KEY_A: return ImGuiKey_A;
        case GLFW_KEY_B: return ImGuiKey_B;
        case GLFW_KEY_C: return ImGuiKey_C;
        case GLFW_KEY_D: return ImGuiKey_D;
        case GLFW_KEY_E: return ImGuiKey_E;
        case GLFW_KEY_F: return ImGuiKey_F;
        case GLFW_KEY_G: return ImGuiKey_G;
        case GLFW_KEY_H: return ImGuiKey_H;
        case GLFW_KEY_I: return ImGuiKey_I;
        case GLFW_KEY_J: return ImGuiKey_J;
        case GLFW_KEY_K: return ImGuiKey_K;
        case GLFW_KEY_L: return ImGuiKey_L;
        case GLFW_KEY_M: return ImGuiKey_M;
        case GLFW_KEY_N: return ImGuiKey_N;
        case GLFW_KEY_O: return ImGuiKey_O;
        case GLFW_KEY_P: return ImGuiKey_P;
        case GLFW_KEY_Q: return ImGuiKey_Q;
        case GLFW_KEY_R: return ImGuiKey_R;
        case GLFW_KEY_S: return ImGuiKey_S;
        case GLFW_KEY_T: return ImGuiKey_T;
        case GLFW_KEY_U: return ImGuiKey_U;
        case GLFW_KEY_V: return ImGuiKey_V;
        case GLFW_KEY_W: return ImGuiKey_W;
        case GLFW_KEY_X: return ImGuiKey_X;
        case GLFW_KEY_Y: return ImGuiKey_Y;
        case GLFW_KEY_Z: return ImGuiKey_Z;
        case GLFW_KEY_F1: return ImGuiKey_F1;
        case GLFW_KEY_F2: return ImGuiKey_F2;
        case GLFW_KEY_F3: return ImGuiKey_F3;
        case GLFW_KEY_F4: return ImGuiKey_F4;
        case GLFW_KEY_F5: return ImGuiKey_F5;
        case GLFW_KEY_F6: return ImGuiKey_F6;
        case GLFW_KEY_F7: return ImGuiKey_F7;
        case GLFW_KEY_F8: return ImGuiKey_F8;
        case GLFW_KEY_F9: return ImGuiKey_F9;
        case GLFW_KEY_F10: return ImGuiKey_F10;
        case GLFW_KEY_F11: return ImGuiKey_F11;
        case GLFW_KEY_F12: return ImGuiKey_F12;
        case GLFW_KEY_F13: return ImGuiKey_F13;
        case GLFW_KEY_F14: return ImGuiKey_F14;
        case GLFW_KEY_F15: return ImGuiKey_F15;
        case GLFW_KEY_F16: return ImGuiKey_F16;
        case GLFW_KEY_F17: return ImGuiKey_F17;
        case GLFW_KEY_F18: return ImGuiKey_F18;
        case GLFW_KEY_F19: return ImGuiKey_F19;
        case GLFW_KEY_F20: return ImGuiKey_F20;
        case GLFW_KEY_F21: return ImGuiKey_F21;
        case GLFW_KEY_F22: return ImGuiKey_F22;
        case GLFW_KEY_F23: return ImGuiKey_F23;
        case GLFW_KEY_F24: return ImGuiKey_F24;
        default: return ImGuiKey_None;
    }
}
// X11 does not include current pressed/released modifier key in 'mods' flags submitted by GLFW
// See https://github.com/ocornut/imgui/issues/6034 and https://github.com/glfw/glfw/issues/1630
void GLFW::UpdateKeyModifiers(ImGuiIO &io, GLFWwindow *window) {
    io.AddKeyEvent(ImGuiMod_Ctrl,  (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) || (glfwGetKey(window, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS));
    io.AddKeyEvent(ImGuiMod_Shift, (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT)   == GLFW_PRESS) || (glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT)   == GLFW_PRESS));
    io.AddKeyEvent(ImGuiMod_Alt,   (glfwGetKey(window, GLFW_KEY_LEFT_ALT)     == GLFW_PRESS) || (glfwGetKey(window, GLFW_KEY_RIGHT_ALT)     == GLFW_PRESS));
    io.AddKeyEvent(ImGuiMod_Super, (glfwGetKey(window, GLFW_KEY_LEFT_SUPER)   == GLFW_PRESS) || (glfwGetKey(window, GLFW_KEY_RIGHT_SUPER)   == GLFW_PRESS));
}
c1 GLFW::ShouldChainCallback(GLFW::Data *bd, GLFWwindow *window) {
    return bd->CallbacksChainForAllWindows ? true : (window == bd->Window);
}
void GLFW::MouseButtonCallback(GLFWwindow *window, c32 button, c32 action, c32 mods) {
    GLFW::Data *bd = GLFW::GetBackendData(window);
    if (bd->PrevUserCallbackMousebutton != no && GLFW::ShouldChainCallback(bd, window)) bd->PrevUserCallbackMousebutton(window, button, action, mods);
    ImGuiIO &io = ImGui::GetIO(bd->Context);
    GLFW::UpdateKeyModifiers(io, window);
    if (button >= 0 && button < ImGuiMouseButton_COUNT) io.AddMouseButtonEvent(button, action == GLFW_PRESS);
}
void GLFW::ScrollCallback(GLFWwindow *window, f64 xoffset, f64 yoffset) {
    GLFW::Data *bd = GLFW::GetBackendData(window);
    if (bd->PrevUserCallbackScroll != no && GLFW::ShouldChainCallback(bd, window)) bd->PrevUserCallbackScroll(window, xoffset, yoffset);
    ImGuiIO &io = ImGui::GetIO(bd->Context);
    io.AddMouseWheelEvent((f32)xoffset, (f32)yoffset);
}
// FIXME: should this be baked into GLFW::KeyToImGuiKey()? then what about the values passed to io.SetKeyEventNativeData()?
c32 GLFW::TranslateUntranslatedKey(c32 key, c32 scancode) {
    #if GLFW_HAS_GETKEYNAME
    // GLFW 3.1+ attempts to "untranslate" keys, which does the opposite of what every other framework does, making using lettered shortcuts difficult.
    // (It had reasons to do so: namely GLFW is/was more likely to be used for WASD-type game controls rather than lettered shortcuts, but IMHO the 3.1 change could have been done differently)
    // See https://github.com/glfw/glfw/issues/1502 for details.
    // Adding a workaround to undo this (so our keys are translated->untranslated->translated, likely a lossy process).
    // This won't cover edge cases but this is at least going to cover common cases.
    if (key >= GLFW_KEY_KP_0 && key <= GLFW_KEY_KP_EQUAL) return key;
    GLFWerrorfun prev_error_callback = glfwSetErrorCallback(no);
    cc8 *key_name = glfwGetKeyName(key, scancode);
    glfwSetErrorCallback(prev_error_callback);
    #if GLFW_HAS_GETERROR // Eat errors (see #5908)
    (void)glfwGetError(no);
    #endif
    if (key_name && key_name[0] != 0 && key_name[1] == 0) {
        cc8 char_names[] = "`-=[]\\,;\'./";
        cc32 char_keys[] = { GLFW_KEY_GRAVE_ACCENT, GLFW_KEY_MINUS, GLFW_KEY_EQUAL, GLFW_KEY_LEFT_BRACKET, GLFW_KEY_RIGHT_BRACKET, GLFW_KEY_BACKSLASH, GLFW_KEY_COMMA, GLFW_KEY_SEMICOLON, GLFW_KEY_APOSTROPHE, GLFW_KEY_PERIOD, GLFW_KEY_SLASH, 0 };
        assert(IM_COUNTOF(char_names) == IM_COUNTOF(char_keys));
        if (key_name[0] >= '0' && key_name[0] <= '9') { key = GLFW_KEY_0 + (key_name[0] - '0'); }
        else if (key_name[0] >= 'A' && key_name[0] <= 'Z') { key = GLFW_KEY_A + (key_name[0] - 'A'); }
        else if (key_name[0] >= 'a' && key_name[0] <= 'z') { key = GLFW_KEY_A + (key_name[0] - 'a'); }
        else if (cc8 *p = strchr(char_names, key_name[0])) { key = char_keys[p - char_names]; }
    }
    // if (action == GLFW_PRESS) printf("key %d scancode %d name '%s'\n", key, scancode, key_name);
    #else
    IM_UNUSED(scancode);
    #endif
    return key;
}
void GLFW::KeyCallback(GLFWwindow *window, c32 keycode, c32 scancode, c32 action, c32 mods) {
    GLFW::Data *bd = GLFW::GetBackendData(window);
    if (bd->PrevUserCallbackKey != no && GLFW::ShouldChainCallback(bd, window)) bd->PrevUserCallbackKey(window, keycode, scancode, action, mods);
    if (action != GLFW_PRESS && action != GLFW_RELEASE) return;
    ImGuiIO &io = ImGui::GetIO(bd->Context);
    GLFW::UpdateKeyModifiers(io, window);
    keycode = GLFW::TranslateUntranslatedKey(keycode, scancode);
    ImGuiKey imgui_key = GLFW::KeyToImGuiKey(window, keycode, scancode, mods);
    io.AddKeyEvent(imgui_key, (action == GLFW_PRESS));
    io.SetKeyEventNativeData(imgui_key, keycode, scancode); // To support legacy indexing (<1.87 user code)
}
void GLFW::WindowFocusCallback(GLFWwindow *window, c32 focused) {
    GLFW::Data *bd = GLFW::GetBackendData(window);
    if (bd->PrevUserCallbackWindowFocus != no && GLFW::ShouldChainCallback(bd, window)) bd->PrevUserCallbackWindowFocus(window, focused);
    ImGuiIO &io = ImGui::GetIO(bd->Context);
    io.AddFocusEvent(focused != 0);
}
void GLFW::CursorPosCallback(GLFWwindow *window, f64 x, f64 y) {
    GLFW::Data *bd = GLFW::GetBackendData(window);
    if (bd->PrevUserCallbackCursorPos != no && GLFW::ShouldChainCallback(bd, window)) bd->PrevUserCallbackCursorPos(window, x, y);
    ImGuiIO &io = ImGui::GetIO(bd->Context);
    io.AddMousePosEvent((f32)x, (f32)y);
    bd->LastValidMousePos = v2((f32)x, (f32)y);
}
// Workaround: X11 seems to send spurious Leave/Enter events which would make us lose our position,
// so we back it up and restore on Leave/Enter (see https://github.com/ocornut/imgui/issues/4984)
void GLFW::CursorEnterCallback(GLFWwindow *window, c32 entered) {
    GLFW::Data *bd = GLFW::GetBackendData(window);
    if (bd->PrevUserCallbackCursorEnter != no && GLFW::ShouldChainCallback(bd, window)) bd->PrevUserCallbackCursorEnter(window, entered);
    ImGuiIO &io = ImGui::GetIO(bd->Context);
    if (entered) { bd->MouseWindow = window; io.AddMousePosEvent(bd->LastValidMousePos.x, bd->LastValidMousePos.y); }
    else if (!entered && bd->MouseWindow == window) {
        bd->LastValidMousePos = io.MousePos;
        bd->MouseWindow = no;
        io.AddMousePosEvent(-f32_MAX, -f32_MAX);
    }
}
void GLFW::CharCallback(GLFWwindow *window, u32 c) {
    GLFW::Data *bd = GLFW::GetBackendData(window);
    if (bd->PrevUserCallbackChar != no && GLFW::ShouldChainCallback(bd, window)) bd->PrevUserCallbackChar(window, c);
    ImGuiIO &io = ImGui::GetIO(bd->Context);
    io.AddInputCharacter(c);
}
void GLFW::MonitorCallback(GLFWmonitor*, c32) {} // Unused in 'master' branch but 'docking' branch will use this, so we declare it ahead of it so if you have to install callbacks you can install this one too.
#ifdef _WIN32
// GLFW doesn't allow to distinguish Mouse vs TouchScreen vs Pen.
// Add support for Win32 (based on imgui_impl_win32), because we rely on _TouchScreen info to trickle inputs differently.
static ImGuiMouseSource GetMouseSourceFromMessageExtraInfo() {
    LPARAM extra_info = ::GetMessageExtraInfo();
    if ((extra_info & 0xFFFFFF80) == 0xFF515700) return ImGuiMouseSource_Pen;
    if ((extra_info & 0xFFFFFF80) == 0xFF515780) return ImGuiMouseSource_TouchScreen;
    return ImGuiMouseSource_Mouse;
}
static LRESULT CALLBACK GLFW::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    GLFW::Data *bd = (GLFW::Data*)::GetPropA(hWnd, "IMGUI_BACKEND_DATA");
    ImGuiIO& io = ImGui::GetIO(bd->Context);
    switch (msg) {
        case WM_MOUSEMOVE: case WM_NCMOUSEMOVE:
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_LBUTTONUP:
        case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: case WM_RBUTTONUP:
        case WM_MBUTTONDOWN: case WM_MBUTTONDBLCLK: case WM_MBUTTONUP:
        case WM_XBUTTONDOWN: case WM_XBUTTONDBLCLK: case WM_XBUTTONUP: io.AddMouseSourceEvent(GetMouseSourceFromMessageExtraInfo()); break;
        default: break;
    }
    return ::CallWindowProcW(bd->PrevWndProc, hWnd, msg, wParam, lParam);
}
#endif
void GLFW::InstallCallbacks(GLFWwindow *window) {
    GLFW::Data *bd = GLFW::GetBackendData(window);
    assert(bd->InstalledCallbacks == false && "Callbacks already installed!");
    assert(bd->Window == window);
    bd->PrevUserCallbackWindowFocus = glfwSetWindowFocusCallback(window, GLFW::WindowFocusCallback);
    bd->PrevUserCallbackCursorEnter = glfwSetCursorEnterCallback(window, GLFW::CursorEnterCallback);
    bd->PrevUserCallbackCursorPos = glfwSetCursorPosCallback(window, GLFW::CursorPosCallback);
    bd->PrevUserCallbackMousebutton = glfwSetMouseButtonCallback(window, GLFW::MouseButtonCallback);
    bd->PrevUserCallbackScroll = glfwSetScrollCallback(window, GLFW::ScrollCallback);
    bd->PrevUserCallbackKey = glfwSetKeyCallback(window, GLFW::KeyCallback);
    bd->PrevUserCallbackChar = glfwSetCharCallback(window, GLFW::CharCallback);
    bd->PrevUserCallbackMonitor = glfwSetMonitorCallback(GLFW::MonitorCallback);
    bd->InstalledCallbacks = true;
}
void GLFW::RestoreCallbacks(GLFWwindow *window) {
    GLFW::Data *bd = GLFW::GetBackendData(window);
    assert(bd->InstalledCallbacks == true && "Callbacks not installed!");
    assert(bd->Window == window);
    glfwSetWindowFocusCallback(window, bd->PrevUserCallbackWindowFocus);
    glfwSetCursorEnterCallback(window, bd->PrevUserCallbackCursorEnter);
    glfwSetCursorPosCallback(window, bd->PrevUserCallbackCursorPos);
    glfwSetMouseButtonCallback(window, bd->PrevUserCallbackMousebutton);
    glfwSetScrollCallback(window, bd->PrevUserCallbackScroll);
    glfwSetKeyCallback(window, bd->PrevUserCallbackKey);
    glfwSetCharCallback(window, bd->PrevUserCallbackChar);
    glfwSetMonitorCallback(bd->PrevUserCallbackMonitor);
    bd->InstalledCallbacks = false;
    bd->PrevUserCallbackWindowFocus = no;
    bd->PrevUserCallbackCursorEnter = no;
    bd->PrevUserCallbackCursorPos = no;
    bd->PrevUserCallbackMousebutton = no;
    bd->PrevUserCallbackScroll = no;
    bd->PrevUserCallbackKey = no;
    bd->PrevUserCallbackChar = no;
    bd->PrevUserCallbackMonitor = no;
}
// Set to 'true' to enable chaining installed callbacks for all windows (including secondary viewports created by backends or by the user).
// This is 'false' by default meaning we only chain callbacks for the main viewport.
// We cannot set this to 'true' by default because user callback code may not be testing the 'window' parameter of their callback.
// If you set this to 'true' your user callback code will need to make sure you are testing the 'window' parameter.
void GLFW::SetCallbacksChainForAllWindows(c1 chain_for_all_windows) {
    GLFW::Data *bd = GLFW::GetBackendData();
    bd->CallbacksChainForAllWindows = chain_for_all_windows;
}
c1 GLFW::Init(GLFWwindow *window, c1 install_callbacks) {
    ImGuiIO &io = ImGui::GetIO();
    IMGUI_CHECKVERSION();
    assert(io.BackendPlatformUserData == no && "Already initialized a platform backend!");
    //printf("GLFW_VERSION: %d.%d.%d (%d)", GLFW_VERSION_MAJOR, GLFW_VERSION_MINOR, GLFW_VERSION_REVISION, GLFW_VERSION_COMBINED);
    // Setup backend capabilities flags
    GLFW::Data *bd = IM_NEW(GLFW::Data)();
    bd->Context = ImGui::GetCurrentContext();
    bd->Window = window;
    bd->Time = 0.;
    bd->IsWayland = GLFW::IsWayland();
    GLFW::AddContextMap(window, bd->Context);
    snprintf(bd->BackendPlatformName, sizeof(bd->BackendPlatformName), "imgui_impl_glfw (%d)%s", GLFW_VERSION_COMBINED, bd->IsWayland ? " (Wayland)" : "");
    io.BackendPlatformUserData = (void*)bd;
    io.BackendPlatformName = bd->BackendPlatformName;
    #if GLFW_HAS_CREATECURSOR
    io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors; // We can honor GetMouseCursor() values (optional)
    #endif
    io.BackendFlags |= ImGuiBackendFlags_HasSetMousePos; // We can honor io.WantSetMousePos requests (optional, rarely used)
    ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();
    platform_io.Platform_SetClipboardTextFn = [](ImGuiContext*, cc8 *text) { glfwSetClipboardString(no, text); };
    platform_io.Platform_GetClipboardTextFn = [](ImGuiContext*) { return glfwGetClipboardString(no); };
    // Create mouse cursors
    // (By design, on X11 cursors are user configurable and some cursors may be missing. When a cursor doesn't exist,
    // GLFW will emit an error which will often be printed by the app, so we temporarily disable error reporting.
    // Missing cursors will return no and our _UpdateMouseCursor() function will use the Arrow cursor instead.)
    #if GLFW_HAS_CREATECURSOR
    GLFWerrorfun prev_error_callback = glfwSetErrorCallback(no);
    bd->MouseCursors[ImGuiMouseCursor_Arrow] = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_TextInput] = glfwCreateStandardCursor(GLFW_IBEAM_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_ResizeNS] = glfwCreateStandardCursor(GLFW_VRESIZE_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_ResizeEW] = glfwCreateStandardCursor(GLFW_HRESIZE_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_Hand] = glfwCreateStandardCursor(GLFW_HAND_CURSOR);
    #if GLFW_HAS_NEW_CURSORS
    bd->MouseCursors[ImGuiMouseCursor_ResizeAll] = glfwCreateStandardCursor(GLFW_RESIZE_ALL_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_ResizeNESW] = glfwCreateStandardCursor(GLFW_RESIZE_NESW_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_ResizeNWSE] = glfwCreateStandardCursor(GLFW_RESIZE_NWSE_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_NotAllowed] = glfwCreateStandardCursor(GLFW_NOT_ALLOWED_CURSOR);
    #else
    bd->MouseCursors[ImGuiMouseCursor_ResizeAll] = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_ResizeNESW] = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_ResizeNWSE] = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_NotAllowed] = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
    #endif
    glfwSetErrorCallback(prev_error_callback);
    #endif
    #if GLFW_HAS_GETERROR // Eat errors (see #5908)
    (void)glfwGetError(no);
    #endif
    // Chain GLFW callbacks: our callbacks will call the user's previously installed callbacks, if any.
    if (install_callbacks) GLFW::InstallCallbacks(window);
    // Set platform dependent data in viewport
    ImGuiViewport *main_viewport = ImGui::GetMainViewport();
    main_viewport->PlatformHandle = (void*)bd->Window;
    #ifdef _WIN32
    main_viewport->PlatformHandleRaw = glfwGetWin32Window(bd->Window);
    #elif defined(__APPLE__)
    main_viewport->PlatformHandleRaw = (void*)glfwGetCocoaWindow(bd->Window);
    #else
    IM_UNUSED(main_viewport);
    #endif
    // Windows: register a WndProc hook so we can intercept some messages.
    #ifdef _WIN32
    if (HWND hwnd = (HWND)main_viewport->PlatformHandleRaw) {
        ::SetPropA(hwnd, "IMGUI_BACKEND_DATA", bd);
        bd->PrevWndProc = (WNDPROC)::GetWindowLongPtrW(hwnd, GWLP_WNDPROC);
        assert(bd->PrevWndProc != no);
        ::SetWindowLongPtrW((HWND)main_viewport->PlatformHandleRaw, GWLP_WNDPROC, (LONG_PTR)GLFW::WndProc);
    }
    #endif
    return true;
}
void GLFW::Shutdown() {
    GLFW::Data *bd = GLFW::GetBackendData();
    assert(bd != no && "No platform backend to shutdown, or already shutdown?");
    ImGuiIO &io = ImGui::GetIO();
    ImGuiPlatformIO &platform_io = ImGui::GetPlatformIO();
    if (bd->InstalledCallbacks) GLFW::RestoreCallbacks(bd->Window);
    #if GLFW_HAS_CREATECURSOR
    for (ImGuiMouseCursor cursor_n = 0; cursor_n < ImGuiMouseCursor_COUNT; cursor_n++) glfwDestroyCursor(bd->MouseCursors[cursor_n]);
    #endif
    // Windows: restore our WndProc hook
    #ifdef _WIN32
    ImGuiViewport *main_viewport = ImGui::GetMainViewport();
    if (HWND hwnd = (HWND)main_viewport->PlatformHandleRaw) {
        ::SetPropA(hwnd, "IMGUI_BACKEND_DATA", no);
        ::SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)bd->PrevWndProc);
        bd->PrevWndProc = no;
    }
    #endif
    io.BackendPlatformName = no;
    io.BackendPlatformUserData = no;
    io.BackendFlags &= ~(ImGuiBackendFlags_HasMouseCursors | ImGuiBackendFlags_HasSetMousePos | ImGuiBackendFlags_HasGamepad);
    platform_io.ClearPlatformHandlers();
    GLFW::RemoveContextMap(bd->Window);
    IM_DELETE(bd);
}
void GLFW::UpdateMouseData() {
    GLFW::Data *bd = GLFW::GetBackendData();
    ImGuiIO &io = ImGui::GetIO();
    GLFWwindow *window = bd->Window;
    cc1 is_window_focused = glfwGetWindowAttrib(window, GLFW_FOCUSED) != 0;
    if (is_window_focused) {
        // (Optional) Set OS mouse position from Dear ImGui if requested (rarely used, only when io.ConfigNavMoveSetMousePos is enabled by user)
        if (io.WantSetMousePos) glfwSetCursorPos(window, (f64)io.MousePos.x, (f64)io.MousePos.y);
        // (Optional) Fallback to provide mouse position when focused (GLFW::CursorPosCallback already provides this when hovered or captured)
        if (bd->MouseWindow == no) {
            f64 mouse_x, mouse_y;
            glfwGetCursorPos(window, &mouse_x, &mouse_y);
            bd->LastValidMousePos = v2((f32)mouse_x, (f32)mouse_y);
            io.AddMousePosEvent((f32)mouse_x, (f32)mouse_y);
        }
    }
}
void GLFW::UpdateMouseCursor() {
    ImGuiIO &io = ImGui::GetIO();
    GLFW::Data *bd = GLFW::GetBackendData();
    if ((io.ConfigFlags & ImGuiConfigFlags_NoMouseCursorChange) || glfwGetInputMode(bd->Window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED) {
        bd->LastMouseCursor = no;  // Invalidate so that if user changes underlying cursor we will update it next time we can.
        return;
    }
    ImGuiMouseCursor imgui_cursor = ImGui::GetMouseCursor();
    GLFWwindow *window = bd->Window;
    if (imgui_cursor == ImGuiMouseCursor_None || io.MouseDrawCursor) {
        if (bd->LastMouseCursor != no) {
            // Hide OS mouse cursor if imgui is drawing it or if it wants no cursor
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
            bd->LastMouseCursor = no;
        }
    } else {
        // Show OS mouse cursor
        // FIXME-PLATFORM: Unfocused windows seems to fail changing the mouse cursor with GLFW 3.2, but 3.3 works here.
        #if GLFW_HAS_CREATECURSOR
        GLFWcursor *cursor = bd->MouseCursors[imgui_cursor] ? bd->MouseCursors[imgui_cursor] : bd->MouseCursors[ImGuiMouseCursor_Arrow];
        if (bd->LastMouseCursor != cursor) { glfwSetCursor(window, cursor); bd->LastMouseCursor = cursor; }
        #endif
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }
}
// Update gamepad inputs
static inline f32 Saturate(f32 v) { return v < 0.f ? 0.f : v  > 1.f ? 1.f : v; }
void GLFW::UpdateGamepads() {
    ImGuiIO &io = ImGui::GetIO();
    if ((io.ConfigFlags & ImGuiConfigFlags_NavEnableGamepad) == 0) return; // FIXME: Technically feeding gamepad shouldn't depend on this now that they are regular inputs, but see #8075
    io.BackendFlags &= ~ImGuiBackendFlags_HasGamepad;
    #if GLFW_HAS_GAMEPAD_API
    GLFWgamepadstate gamepad;
    if (!glfwGetGamepadState(GLFW_JOYSTICK_1, &gamepad)) return;
    #define MAP_BUTTON(KEY_NO, BUTTON_NO, _UNUSED) do { io.AddKeyEvent(KEY_NO, gamepad.buttons[BUTTON_NO] != 0); } while (0)
    #define MAP_ANALOG(KEY_NO, AXIS_NO, _UNUSED, V0, V1) do { f32 v = gamepad.axes[AXIS_NO]; v = (v - V0) / (V1 - V0); io.AddKeyAnalogEvent(KEY_NO, v > .10f, Saturate(v)); } while (0)
    #else
    c32 axes_count = 0, buttons_count = 0;
    cf32 *axes = glfwGetJoystickAxes(GLFW_JOYSTICK_1, &axes_count);
    cu8 *buttons = glfwGetJoystickButtons(GLFW_JOYSTICK_1, &buttons_count);
    if (axes_count == 0 || buttons_count == 0) return;
    #define MAP_BUTTON(KEY_NO, _UNUSED, BUTTON_NO) do { io.AddKeyEvent(KEY_NO, (buttons_count > BUTTON_NO && buttons[BUTTON_NO] == GLFW_PRESS)); } while (0)
    #define MAP_ANALOG(KEY_NO, _UNUSED, AXIS_NO, V0, V1) do { f32 v = (axes_count > AXIS_NO) ? axes[AXIS_NO] : V0; v = (v - V0) / (V1 - V0); io.AddKeyAnalogEvent(KEY_NO, v > .10f, Saturate(v)); } while (0)
    #endif
    io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
    MAP_BUTTON(ImGuiKey_GamepadStart,       GLFW_GAMEPAD_BUTTON_START,          7);
    MAP_BUTTON(ImGuiKey_GamepadBack,        GLFW_GAMEPAD_BUTTON_BACK,           6);
    MAP_BUTTON(ImGuiKey_GamepadFaceLeft,    GLFW_GAMEPAD_BUTTON_X,              2);     // Xbox X, PS Square
    MAP_BUTTON(ImGuiKey_GamepadFaceRight,   GLFW_GAMEPAD_BUTTON_B,              1);     // Xbox B, PS Circle
    MAP_BUTTON(ImGuiKey_GamepadFaceUp,      GLFW_GAMEPAD_BUTTON_Y,              3);     // Xbox Y, PS Triangle
    MAP_BUTTON(ImGuiKey_GamepadFaceDown,    GLFW_GAMEPAD_BUTTON_A,              0);     // Xbox A, PS Cross
    MAP_BUTTON(ImGuiKey_GamepadDpadLeft,    GLFW_GAMEPAD_BUTTON_DPAD_LEFT,      13);
    MAP_BUTTON(ImGuiKey_GamepadDpadRight,   GLFW_GAMEPAD_BUTTON_DPAD_RIGHT,     11);
    MAP_BUTTON(ImGuiKey_GamepadDpadUp,      GLFW_GAMEPAD_BUTTON_DPAD_UP,        10);
    MAP_BUTTON(ImGuiKey_GamepadDpadDown,    GLFW_GAMEPAD_BUTTON_DPAD_DOWN,      12);
    MAP_BUTTON(ImGuiKey_GamepadL1,          GLFW_GAMEPAD_BUTTON_LEFT_BUMPER,    4);
    MAP_BUTTON(ImGuiKey_GamepadR1,          GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER,   5);
    MAP_ANALOG(ImGuiKey_GamepadL2,          GLFW_GAMEPAD_AXIS_LEFT_TRIGGER,     4,      -0.75f,  +1.0f);
    MAP_ANALOG(ImGuiKey_GamepadR2,          GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER,    5,      -0.75f,  +1.0f);
    MAP_BUTTON(ImGuiKey_GamepadL3,          GLFW_GAMEPAD_BUTTON_LEFT_THUMB,     8);
    MAP_BUTTON(ImGuiKey_GamepadR3,          GLFW_GAMEPAD_BUTTON_RIGHT_THUMB,    9);
    MAP_ANALOG(ImGuiKey_GamepadLStickLeft,  GLFW_GAMEPAD_AXIS_LEFT_X,           0,      -0.25f,  -1.0f);
    MAP_ANALOG(ImGuiKey_GamepadLStickRight, GLFW_GAMEPAD_AXIS_LEFT_X,           0,      +0.25f,  +1.0f);
    MAP_ANALOG(ImGuiKey_GamepadLStickUp,    GLFW_GAMEPAD_AXIS_LEFT_Y,           1,      -0.25f,  -1.0f);
    MAP_ANALOG(ImGuiKey_GamepadLStickDown,  GLFW_GAMEPAD_AXIS_LEFT_Y,           1,      +0.25f,  +1.0f);
    MAP_ANALOG(ImGuiKey_GamepadRStickLeft,  GLFW_GAMEPAD_AXIS_RIGHT_X,          2,      -0.25f,  -1.0f);
    MAP_ANALOG(ImGuiKey_GamepadRStickRight, GLFW_GAMEPAD_AXIS_RIGHT_X,          2,      +0.25f,  +1.0f);
    MAP_ANALOG(ImGuiKey_GamepadRStickUp,    GLFW_GAMEPAD_AXIS_RIGHT_Y,          3,      -0.25f,  -1.0f);
    MAP_ANALOG(ImGuiKey_GamepadRStickDown,  GLFW_GAMEPAD_AXIS_RIGHT_Y,          3,      +0.25f,  +1.0f);
    #undef MAP_BUTTON
    #undef MAP_ANALOG
}
// For GFLW 3.2 + Windows: include a simplified non-monitor aware version of ImGui_ImplWin32_GetDpiScaleForMonitor().
// This is merely a band-aid to make using GLFW 3.2 a little bit nicer, but prefer to use GLFW 3.3+ or the full correct functions from the Win32 backend.
#if !GLFW_HAS_PER_MONITOR_DPI && defined(_WIN32) && !defined(NOGDI)
static f32   ImGui_ImplWin32_GetLegacyDpiScale()   { const HDC dc = ::GetDC(no); UINT xdpi = ::GetDeviceCaps(dc, LOGPIXELSX); ::ReleaseDC(no, dc); return (f32)xdpi / 96.0f; }
static void    glfwGetWindowContentScale(GLFWwindow*, f32* x_scale, f32* y_scale)   { *x_scale = *y_scale = ImGui_ImplWin32_GetLegacyDpiScale(); }
static void    glfwGetMonitorContentScale(GLFWmonitor*, f32* x_scale, f32* y_scale) { *x_scale = *y_scale = ImGui_ImplWin32_GetLegacyDpiScale(); }
#undef GLFW_HAS_PER_MONITOR_DPI
#define GLFW_HAS_PER_MONITOR_DPI 1
#endif
void GLFW::CheckResult(c32 error, cc8 *description) {
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}
// - On Windows the process needs to be marked DPI-aware!! SDL2 doesn't do it by default. You can call ::SetProcessDPIAware() or call ImGui_ImplWin32_EnableDpiAwareness() from Win32 backend.
// - Apple platforms use FramebufferScale so we always return 1.0f.
// - Some accessibility applications are declaring virtual monitors with a DPI of 0.0f, see #7902. We preserve this value for caller to handle.
f32 GLFW::GetContentScaleForWindow(GLFWwindow *window) {
    #if GLFW_HAS_WAYLAND
    if (GLFW::Data *bd = GLFW::GetBackendData(window)) if (bd->IsWayland) return 1.f;
    #endif
    #if GLFW_HAS_PER_MONITOR_DPI && !(defined(__APPLE__) || defined(__ANDROID__))
    f32 x_scale, y_scale;
    glfwGetWindowContentScale(window, &x_scale, &y_scale);
    return x_scale;
    #else
    IM_UNUSED(window);
    return 1.f;
    #endif
}
f32 GLFW::GetContentScaleForMonitor(GLFWmonitor *monitor) {
    #if GLFW_HAS_WAYLAND
    if (GLFW::IsWayland()) return 1.f; // We can't access our bd->IsWayland cache for a monitor.
    #endif
    #if GLFW_HAS_PER_MONITOR_DPI && !(defined(__APPLE__) || defined(__ANDROID__))
    f32 x_scale, y_scale;
    glfwGetMonitorContentScale(monitor, &x_scale, &y_scale);
    return x_scale;
    #else
    IM_UNUSED(monitor);
    return 1.f;
    #endif
}
void GLFW::GetWindowSizeAndFramebufferScale(GLFWwindow *window, v2 *out_size, v2 *out_framebuffer_scale) {
    c32 w, h;
    c32 display_w, display_h;
    glfwGetWindowSize(window, &w, &h);
    glfwGetFramebufferSize(window, &display_w, &display_h);
    f32 fb_scale_x = (w > 0) ? (f32)display_w / (f32)w : 1.f;
    f32 fb_scale_y = (h > 0) ? (f32)display_h / (f32)h : 1.f;
    #if GLFW_HAS_WAYLAND
    GLFW::Data *bd = GLFW::GetBackendData(window);
    if (!bd->IsWayland) fb_scale_x = fb_scale_y = 1.f;
    #endif
    if (out_size != no) *out_size = v2((f32)w, (f32)h);
    if (out_framebuffer_scale != no) *out_framebuffer_scale = v2(fb_scale_x, fb_scale_y);
}
void GLFW::NewFrame() {
    ImGuiIO &io = ImGui::GetIO();
    GLFW::Data *bd = GLFW::GetBackendData();
    assert(bd != no && "Context or backend not initialized! Did you call GLFW::InitForXXX()?");
    // Setup main viewport size (every frame to accommodate for window resizing)
    GLFW::GetWindowSizeAndFramebufferScale(bd->Window, &io.DisplaySize, &io.DisplayFramebufferScale);
    // Setup time step
    // (Accept glfwGetTime() not returning a monotonically increasing value. Seems to happens on disconnecting peripherals and probably on VMs and Emscripten, see #6491, #6189, #6114, #3644)
    f64 current_time = glfwGetTime();
    if (current_time <= bd->Time) current_time = bd->Time + .00001;
    io.DeltaTime = bd->Time > 0. ? (f32)(current_time - bd->Time) : (f32)(1.f / 60.f);
    bd->Time = current_time;
    GLFW::UpdateMouseData();
    GLFW::UpdateMouseCursor();
    // Update game controllers (if enabled and available)
    GLFW::UpdateGamepads();
}
// GLFW doesn't provide a portable sleep function
void GLFW::Sleep(c32 milliseconds) {
    #ifdef _WIN32
    ::Sleep(milliseconds);
    #else
    usleep(milliseconds * 1000);
    #endif
}
//-----------------------------------------------------------------------------
#if defined(__clang__)
#pragma clang diagnostic pop
#endif