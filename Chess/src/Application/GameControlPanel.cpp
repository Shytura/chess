#include "Application.h"

#include <imgui.h>

#include <glm/gtc/type_ptr.hpp>

void Application::RenderGameControlPanel(bool* show) {
    if (!*show)
        return;

    
    ImGui::Begin("GameControl", show);


    if (ImGui::Button("->")) {
        //ImGui::OpenPopup("Create engine");
    }

    ImGui::End();
}
