#include "../Application.h"
#include "Utility/FileDialog.h"
#include "../../Chess/Move.h"

#include <imgui.h>

#include <sstream>


void UIManager::RenderEnginePanel(bool* show) {
    if (!*show)
        return;

    Application& application = Application::Get();

    ImGui::Begin("Engine", show);
    Engine* engine = application.m_Engine.get();
    if (engine != nullptr) {
        if(application.m_EngineAnalyzing){
            if (ImGui::Button("Stop engine")) {
                
                engine->Stop();
                //application.m_RunningEngine.reset();
                application.m_playAgainstEngine = false;
                application.m_EngineAnalyzing = false;
            } else {
                ImGui::Text("Depth: %i", application.m_BestContinuation.Depth);
    
                if (!application.m_BestContinuation.Mate) {
                    float score = (float)application.m_BestContinuation.Score * 0.01f;
                    if (m_GameStateManager->GetBoard().GetPlayerTurn() == Black) score *= -1.0f;
    
                    ImGui::Text("Score: %.2f", score);
                } else {
                    const char* text = (m_GameStateManager->GetBoard().GetPlayerTurn() == White) ? "Score: M%i" : "Score: -M%i";
                    if(application.m_botDepth <= 0) ImGui::Text(text, application.m_BestContinuation.Score);
                }
                
                if(!m_GameStateManager->GetPlayAgainstEngine()){
                    ImGui::Text("%s", application.m_BestContinuationAlgebraicMoves.c_str());
                    if (ImGui::Button("Copy to clipboard"))
                        ImGui::SetClipboardText(application.m_BestContinuationAlgebraicMoves.c_str());
                }
            }

        } else {
            if (ImGui::Button("Start engine")) {
                try {
                    int botDepth = 25;
                    m_GameStateManager->SetBotDepth(botDepth);
                    application.m_EngineAnalyzing = true;
                    engine->SetPosition(m_GameStateManager->GetCurrentFEN(),botDepth);
                }
                catch (int e) {
                    ImGui::OpenPopup("Engine error");
                }
            }            
            ImGui::SameLine();
            if (ImGui::Button("Play against engine")) {
                application.m_botDepth = 1;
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
                ImGui::SliderInt("Depth", &(application.m_botDepth), 1, 25);
                ImGui::Separator();
                if (ImGui::Button("Start Game", ImVec2(120, 0))) {
                    try {
                        m_GameStateManager->Reset();
                        m_rotate = (botColour == White);
                        application.m_Engine->SetPosition(m_GameStateManager->GetCurrentFEN(),application.m_botDepth);
                        application.m_EngineAnalyzing = true;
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