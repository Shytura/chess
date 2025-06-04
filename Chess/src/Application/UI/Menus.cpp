#include "../UIManager.h"
#include "../../Graphics/Renderer.h"
#include "../Application.h"

void UIManager::RenderMainMenu() {
    // Fullscreen docking window
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);
    
    // Modern window styling
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

    ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
    window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize;
    window_flags |= ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

    if (ImGui::Begin("MainMenu", nullptr, window_flags)) {
        // Submit the DockSpace
        static ImGuiDockNodeFlags dockspaceFlags = ImGuiDockNodeFlags_PassthruCentralNode;
        ImGuiID dockspaceID = ImGui::GetID("ChessDockSpace");
        ImGui::DockSpace(dockspaceID, ImVec2(0.0f, 0.0f), dockspaceFlags);
        
        // Modern menu bar
        if (ImGui::BeginMenuBar()) {
            // Apply modern styling for menu bar
            ImGui::PushStyleColor(ImGuiCol_MenuBarBg, ImVec4(0.12f, 0.12f, 0.14f, 1.00f));
            
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("New Game", "Ctrl+N")) { 
                    // Handle new game
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Load Game", "Ctrl+O")) {
                    // Handle load game
                }
                if (ImGui::MenuItem("Save Game", "Ctrl+S")) {
                    // Handle save game
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Exit", "Alt+F4")) {
                    Application::Get().m_Running = false;
                }
                ImGui::EndMenu();
            }
            
            if (ImGui::BeginMenu("View")) {
                if (ImGui::MenuItem("Settings", nullptr, s_ShowSettingsWindow)) { 
                    s_ShowSettingsWindow = !s_ShowSettingsWindow; 
                }
                if (ImGui::MenuItem("FEN Editor", nullptr, s_ShowFENWindow)) { 
                    s_ShowFENWindow = !s_ShowFENWindow; 
                }
                if (ImGui::MenuItem("Engine Analysis", nullptr, s_ShowEngineWindow)) { 
                    s_ShowEngineWindow = !s_ShowEngineWindow; 
                }
                if (ImGui::MenuItem("Game Control", nullptr, s_ShowGameControlWindow)) { 
                    s_ShowGameControlWindow = !s_ShowGameControlWindow; 
                }
                if (ImGui::MenuItem("Database", nullptr, s_ShowDatabaseWindow)) { 
                    s_ShowDatabaseWindow = !s_ShowDatabaseWindow; 
                }
                ImGui::EndMenu();
            }
            
            if (ImGui::BeginMenu("Help")) {
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Chess Application v1.0");
                ImGui::Separator();
                ImGui::Text("OpenGL Version: %s", Renderer::GetOpenGLVersion());
                if (ImGui::MenuItem("About")) {
                    // Show about dialog
                }
                ImGui::EndMenu();
            }
            
            ImGui::PopStyleColor();
            ImGui::EndMenuBar();
        }
        
        // Render the settings panels if they are shown
        if (s_ShowSettingsWindow) RenderSettingsPanel(&s_ShowSettingsWindow);
        if (s_ShowFENWindow) RenderFENPanel(&s_ShowFENWindow);
        if (s_ShowEngineWindow) RenderEnginePanel(&s_ShowEngineWindow);
        if (s_ShowGameControlWindow) RenderGameControlPanel(&s_ShowGameControlWindow);
        //if (s_ShowDatabaseWindow) RenderDatabasePanel(&s_ShowDatabaseWindow);
    }
    
    ImGui::End();
    ImGui::PopStyleVar(3);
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

