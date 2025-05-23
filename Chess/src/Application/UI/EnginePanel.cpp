#include "../Application.h"
#include "Utility/FileDialog.h"
#include "../../Chess/Move.h"

#include <imgui.h>

#include <sstream>


void UIManager::RenderEnginePanel(bool* show) {
    if (!*show)
        return;

   


    ImGui::Begin("Engine", show);
    
    if (m_Engine != nullptr) {
        if(m_GameStateManager->GetEngineAnalyzing()){
            if (ImGui::Button("Stop engine")) {
                
                m_Engine->Stop();
                m_GameStateManager->SetBotDepth(0);
                //application.m_RunningEngine.reset();
                m_GameStateManager->SetEngineAnalyzing(false);
                m_GameStateManager->SetPlayAgainstEngine(false);
            } else {
                ImGui::Text("Depth: %i", m_BestContinuation.Depth);
    
                if (!m_BestContinuation.Mate) {
                    float score = m_BestContinuation.Score * 0.01f;
                    if (m_GameStateManager->GetBoard().GetPlayerTurn() == Black) score *= -1.0f;
    
                    ImGui::Text("Score: %.2f", score);
                } else {
                    const char* text = (m_GameStateManager->GetBoard().GetPlayerTurn() == White) ? "Score: M%i" : "Score: -M%i";
                    if(m_GameStateManager->GetBotDepth() <= 0) ImGui::Text(text, m_BestContinuation.Score);
                }
                
                if(!m_GameStateManager->GetPlayAgainstEngine()){
                    ImGui::Text("%s", m_bestContinuationAlgebraicMoves.c_str());
                    if (ImGui::Button("Copy to clipboard"))
                        ImGui::SetClipboardText(m_bestContinuationAlgebraicMoves.c_str());
                }
            }

        } else {
            if (ImGui::Button("Start engine")) {
                try {
                    int botDepth = 25;
                    m_GameStateManager->SetBotDepth(botDepth);
                    m_GameStateManager->SetEngineAnalyzing(true);
                    m_Engine->SetPosition(m_GameStateManager->GetCurrentFEN(),botDepth);
                }
                catch (int e) {
                    ImGui::OpenPopup("Engine error");
                }
            }            
            ImGui::SameLine();
            if (ImGui::Button("Play against engine")) {
                m_GameStateManager->SetBotDepth(1);
                ImGui::OpenPopup("playBot");
                
            }
            //play against engine menue
            
                
            if (ImGui::BeginPopupModal("playBot", nullptr, ImGuiWindowFlags_None)) {

                Colour botColour = m_GameStateManager->GetBotColour();
                ImGui::Text("Select your color:");
                if (ImGui::RadioButton("White", botColour == Black)) m_GameStateManager->SetBotColour(Black);//bot spielt dann schwarz
                if (ImGui::RadioButton("Black", botColour == White)) m_GameStateManager->SetBotColour(White);//bot spielt dann weiss
                ImGui::Separator();
                ImGui::Text("Set bot search depth:");

                int botDepth = m_GameStateManager->GetBotDepth();
                if(ImGui::SliderInt("Depth", &botDepth, 1, 25)){
                    m_GameStateManager->SetBotDepth(botDepth);
                }
                ImGui::Separator();
                if (ImGui::Button("Start Game", ImVec2(120, 0))) {
                    try {
                        m_GameStateManager->Reset();
                        m_rotate = (botColour == White);
                        m_Engine->SetPosition(m_GameStateManager->GetCurrentFEN(),m_GameStateManager->GetBotDepth());
                        m_GameStateManager->SetPlayAgainstEngine(true);
                        m_GameStateManager->SetEngineAnalyzing(true);
                        m_GameStateManager->SetGameStarted(true); // FIX: Enable game logic to run
                    }
                    catch (EngineCreationFailure&) {
                        ImGui::OpenPopup("Failed to create engine");
                    }
                    catch (EngineNotReady&) {
                        ImGui::OpenPopup("Engine not ready");
                    }
                    
                    m_GameStateManager->SetPlayAgainstEngine(true);
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();

                if (ImGui::Button("Cancel", ImVec2(120, 0))) {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }
            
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