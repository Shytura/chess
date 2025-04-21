#include "../UIManager.h"
#include "../../Graphics/Renderer.h"
#include "../Application.h"

void UIManager::RenderMainMenu() {
    //Fullscreen stuff
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    // We are using the ImGuiWindowFlags_NoDocking flag to make the parent window not dockable into,
    // because it would be confusing to have two docking targets within each others.
    ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
    window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize;
    window_flags |= ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

    // When using ImGuiDockNodeFlags_PassthruCentralNode, DockSpace() will render our background
    // and handle the pass-thru hole, so we ask Begin() to not render a background.
    window_flags |= ImGuiWindowFlags_NoBackground;

    // Important: note that we proceed even if Begin() returns false (aka window is collapsed).
    // This is because we want to keep our DockSpace() active. If a DockSpace() is inactive,
    // all active windows docked into it will lose their parent and become undocked.
    // We cannot preserve the docking relationship between an active window and an inactive docking, otherwise
    // any change of dockspace/settings would lead to windows being stuck in limbo and never being visible.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("DockSpace Demo", nullptr, window_flags);
    ImGui::PopStyleVar();
    ImGui::PopStyleVar(2);

    // Submit the DockSpace
    static ImGuiDockNodeFlags dockspaceFlags = ImGuiDockNodeFlags_PassthruCentralNode;
    ImGuiID dockspaceID = ImGui::GetID("MyDockSpace");
    ImGui::DockSpace(dockspaceID, ImVec2(0.0f, 0.0f), dockspaceFlags);
    
    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            ImGui::MenuItem("New");

            ImGui::Separator();

            if (ImGui::MenuItem("Quit")){
                Application::Get().m_Running = false;
            }
                //shouldquit

            ImGui::EndMenu();
        }
        else if (ImGui::BeginMenu("View")) {
            if (ImGui::MenuItem("Colours")) { s_ShowSettingsWindow = true; }
            if (ImGui::MenuItem("FEN"))     { s_ShowFENWindow     = true; }
            if (ImGui::MenuItem("Engine"))  { s_ShowEngineWindow  = true; }
            if (ImGui::MenuItem("GameControl")) { s_ShowGameControlWindow = true;}
            if (ImGui::MenuItem("Database")) { s_ShowDatabaseWindow = true;}
            
            ImGui::EndMenu();
        }
        else if (ImGui::BeginMenu("About")) {
            ImGui::Text("OpenGL Version: %s", Renderer::GetOpenGLVersion());
            ImGui::EndMenu();
        }
        
        ImGui::EndMenuBar();
    }
    ImGui::End();
}

void UIManager::RenderGameOverDialog() {
    if (m_GameStateManager->IsGameOver()) {
        ImGui::OpenPopup("Spiel beendet");
        
        ImVec2 center = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        
        if (ImGui::BeginPopupModal("Spiel beendet", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
            if (m_GameStateManager->IsMate()) {
                ImGui::Text("Schachmatt! %s hat gewonnen.", 
                           m_GameStateManager->GetBoard().GetPlayerTurn() == Colour::White ? "Schwarz" : "Weiß");
            } else {
                ImGui::Text("Patt! Das Spiel endet unentschieden.");
            }
            
            if (ImGui::Button("Neues Spiel")) {
                // Kann hier nicht direkt aufgerufen werden, da gameState const ist
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Schließen")) {
                ImGui::CloseCurrentPopup();
            }
            
            ImGui::EndPopup();
        }
    }
}

