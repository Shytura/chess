#include "../Application.h"
#include "Utility/FileDialog.h"
#include "../../Chess/Move.h"

#include <imgui.h>

#include <sstream>


void UIManager::RenderEnginePanel(bool* show) {
    if (!*show)
        return;

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 windowSize = ImVec2(viewport->WorkSize.x, viewport->WorkSize.y / 3.0f);
    ImVec2 windowPos = ImVec2(viewport->WorkPos.x, viewport->WorkPos.y + viewport->WorkSize.y * (2.0f/3.0f)); // Position at bottom
    
    ImGui::SetNextWindowSize(windowSize, ImGuiCond_Always);
    ImGui::SetNextWindowPos(windowPos, ImGuiCond_Always);

    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar;

    ImGui::Begin("Engine", show, window_flags);
    
    if (m_Engine != nullptr) {
        if(true){
            ImGui::Separator();
    
            // Score berechnen
            float score = 0.0f;
            ImGui::Text("Depth: %i", m_BestContinuation.Depth);

            if (!m_BestContinuation.Mate) {
                float score = m_BestContinuation.Score * 0.01f;
                if (m_GameStateManager->GetBoard().GetPlayerTurn() == Black) score *= -1.0f;
                ImGui::Text("Score: %.2f", score);
            } else {
                int mate_in = abs(m_BestContinuation.Score);
                bool white_mates = (m_BestContinuation.Score > 0);
                
                if (m_GameStateManager->GetBoard().GetPlayerTurn() == Black) {
                    white_mates = !white_mates;  // Perspektive umkehren
                }
                
                if (white_mates) {
                    ImGui::Text("Score: M%d", mate_in);  // Matt für Weiß
                } else {
                    ImGui::Text("Score: -M%d", mate_in); // Matt für Schwarz
                }
            }
            
            ImGui::Text("%s", m_bestContinuationAlgebraicMoves.c_str());
            if (ImGui::Button("Copy to clipboard"))
                ImGui::SetClipboardText(m_bestContinuationAlgebraicMoves.c_str());
            
            // Einfache Score-Bar
            ImGui::Separator();
            
            // Score für Bar berechnen
            float barScore = 0.0f;
            if (!m_BestContinuation.Mate) {
                barScore = m_BestContinuation.Score * 0.01f;
                if (m_GameStateManager->GetBoard().GetPlayerTurn() == Black) barScore *= -1.0f;
                barScore = std::max(-15.0f, std::min(15.0f, barScore));  // Auf ±15 begrenzen
            } else {
                // Bei Matt: maximaler Ausschlag
                barScore = (m_BestContinuation.Score > 0) ? 15.0f : -15.0f;
                if (m_GameStateManager->GetBoard().GetPlayerTurn() == Black) barScore *= -1.0f;
            }
            
            // Score auf [-15, +15] begrenzen
            barScore = std::max(-15.0f, std::min(15.0f, barScore));
            
            // Bar zeichnen
            float barWidth = ImGui::GetContentRegionAvail().x;
            float barHeight = 20.0f;
            
            ImVec2 pos = ImGui::GetCursorScreenPos();
            ImDrawList* draw = ImGui::GetWindowDrawList();
            
            // Hintergrund (grau)
            draw->AddRectFilled(pos, ImVec2(pos.x + barWidth, pos.y + barHeight), IM_COL32(100, 100, 100, 255));
            
            // Score-Position (0 = Mitte)
            float centerX = pos.x + barWidth * 0.5f;
            float scorePos = centerX + (barScore / 15.0f) * (barWidth * 0.4f); // 40% der Breite für max score
            
            // Score-Balken
            if (barScore > 0) {
                // Weiß (rechts)
                draw->AddRectFilled(ImVec2(centerX, pos.y), ImVec2(scorePos, pos.y + barHeight), IM_COL32(220, 220, 220, 255));
            } else if (barScore < 0) {
                // Schwarz (links)
                draw->AddRectFilled(ImVec2(scorePos, pos.y), ImVec2(centerX, pos.y + barHeight), IM_COL32(50, 50, 50, 255));
            }
            
            // Mittellinie
            draw->AddLine(ImVec2(centerX, pos.y), ImVec2(centerX, pos.y + barHeight), IM_COL32(200, 200, 200, 255), 2.0f);
            
            ImGui::Dummy(ImVec2(barWidth, barHeight));

        } 
    } else {
        ImGui::Text("Engine could not be initialized!");
    }

    // TODO: ImGui Error message wrapper?
    ImVec2 centre = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(centre, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal("Failed to create engine")) {
        if (ImGui::Button("OK"))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    centre = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(centre, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal("Engine not ready")) {
        if (ImGui::Button("OK"))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    
    ImGui::End();
}