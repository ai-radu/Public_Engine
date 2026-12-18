#include "core.hpp"
/*
void Editor::Display(TextureData texture_data, TextureData texture_data2) {
    ImGuiContext &g = *GImGui;
    ImGuiIO &io = g.IO;
    ImGui::Begin("Editor", no, ImGuiWindowFlags_AlwaysAutoResize);
    // TODO fix
    ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
    ImGui::Text("%d vertices, %d indices (%d triangles)", io.MetricsRenderVertices, io.MetricsRenderIndices, io.MetricsRenderIndices / 3);
    ImGui::Text("%d visible windows, %d current allocations", io.MetricsRenderWindows, g.DebugAllocInfo.TotalAllocCount - g.DebugAllocInfo.TotalFreeCount);
    //
    if (ImGui::RadioButton("MAILBOX", Video::ThisPresentMode == Video::PresentModes[0])) { Video::ThisPresentMode = Video::PresentModes[0]; SetupVulkanWindow(Video::VWindow, Video::KHRSurface, Video::Width, Video::Height); }
    ImGui::SetItemTooltip(
        "The presentation engine waits for the next vertical blanking period to update the current image.\n"
        "Tearing cannot be observed. An internal single-entry queue is used to hold pending presentation\n"
        "requests. If the queue is full when a new presentation request is received, the new request replaces\n"
        "the existing entry, and any images associated with the prior entry become available for reuse\n"
        "by the application. One request is removed from the queue and processed during each vertical blanking\n"
        "period in which the queue is non-empty."
    );
    ImGui::SameLine(); if (ImGui::RadioButton("IMMEDIATE", Video::ThisPresentMode == Video::PresentModes[1])) { Video::ThisPresentMode = Video::PresentModes[1]; SetupVulkanWindow(Video::VWindow, Video::KHRSurface, Video::Width, Video::Height); }
    ImGui::SetItemTooltip(
        "The presentation engine does not wait for a vertical blanking period to update the current image,\n"
        "meaning this mode may result in visible tearing. No internal queuing of presentation requests is needed,\n"
        "as the requests are applied immediately."
    );
    ImGui::SameLine(); if (ImGui::RadioButton("FIFO", Video::ThisPresentMode == Video::PresentModes[2])) { Video::ThisPresentMode = Video::PresentModes[2]; SetupVulkanWindow(Video::VWindow, Video::KHRSurface, Video::Width, Video::Height); }
    ImGui::SetItemTooltip(
        "The presentation engine waits for the next vertical blanking period to update the current image.\n"
        "Tearing cannot be observed. An internal queue is used to hold pending presentation requests.\n"
        "New requests are appended to the end of the queue, and one request is removed from the beginning of\n"
        "the queue and processed during each vertical blanking period in which the queue is non-empty.\n"
        "This is the only value of presentMode that is required to be supported."
    );
    ImGui::SameLine(); if (ImGui::RadioButton("FIFO_RELAXED", Video::ThisPresentMode == Video::PresentModes[3])) { Video::ThisPresentMode = Video::PresentModes[3]; SetupVulkanWindow(Video::VWindow, Video::KHRSurface, Video::Width, Video::Height); }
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
        DisplayImage(1, texture_data);
        DisplayImage(2, texture_data2);
    }
    ImGui::End();
}
*/