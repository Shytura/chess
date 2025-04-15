#include "../Application.h"
#include "Utility/FileDialog.h"

#include <imgui.h>

#include <sstream>

#define GetCentre GetCenter

void UIManager::RenderEnginePanel(bool* show) {
    if (!*show)
        return;

    Application& application = Application::Get();

    ImGui::Begin("Engine", show);

    static auto s_SelectedEngine = application.m_Engines.end();

    if(!application.m_RunningEngine) s_SelectedEngine = application.m_Engines.end();

    if (s_SelectedEngine == application.m_Engines.end()) {
        if (ImGui::Button("Create engine")) {
            ImGui::OpenPopup("Create engine");
        }
        ImGui::SameLine();
        if (m_GameStateManager->IsGameStarted() && !application.m_Engines.empty()) ImGui::Text("To play against engine cancel database game.\n");
        

        // Always centre this window when appearing
        ImVec2 centre = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(centre, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

        if (ImGui::BeginPopupModal("Create engine", nullptr, ImGuiWindowFlags_None)) {
            static char path[255] = { 0 };
            static char name[64] = { 0 };

            ImGui::InputText("path", path, sizeof(path));
            if (ImGui::Button("Select executable")) {
                FileDialog::Open(path, sizeof(path));

                // If the 'name' field is empty, copy the executable name to it
                if (name[0] == '\0')
                    //strcpy_s(name, sizeof(name), std::filesystem::path(path).stem().u8string().c_str());
                    strcpy(name, std::filesystem::path(path).stem().u8string().c_str());
            }

            ImGui::InputText("name", name, sizeof(name));

            if (ImGui::Button("OK", ImVec2(120, 0))) {
                application.m_Engines.emplace_back(std::pair{ name, path });
                s_SelectedEngine = application.m_Engines.end();

                // "Reset" the strings for next time popup is opened
                path[0] = '\0';
                name[0] = '\0';
                ImGui::CloseCurrentPopup();
            }

            ImGui::SameLine();

            if (ImGui::Button("Cancel", ImVec2(120, 0))) {
                // "Reset" the strings for next time popup is opened
                path[0] = '\0';
                name[0] = '\0';
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        for (auto it = application.m_Engines.begin(); it != application.m_Engines.end();) {
            const std::string& name = it->first;
            const std::filesystem::path& path = it->second;

            ImGui::Separator();
            ImGui::Text("%s", name.c_str());
            ImGui::PushID((int)std::distance(application.m_Engines.begin(), it));

            if (ImGui::Button("Start engine")) {
                ImGui::PopID();

                try {
                    application.m_botDepth = 0;
                    //m_BoardFEN = "r1bqkb1r/pppp1ppp/2n2n2/3P4/3Qp3/2N2N2/PPP1PPPP/R1B1KB1R b KQkq - 1 5";
                    application.m_RunningEngine = Engine::Create(path);
                    application.m_RunningEngine->SetUpdateCallback([this](const Engine::BestContinuation& c) { EngineUpdate(c); });
                    application.m_RunningEngine->Init();
                    application.m_RunningEngine->SetPosition(m_GameStateManager->GetCurrentFEN(),0);

                    s_SelectedEngine = it;
                }
                catch (EngineCreationFailure&) {
                    ImGui::OpenPopup("Failed to create engine");
                }
                catch (EngineNotReady&) {
                    ImGui::OpenPopup("Engine not ready");
                }
            }
            else {
                ImGui::PopID();
            }

            
            if(!m_GameStateManager->IsGameStarted()){
                ImGui::SameLine();
                if (ImGui::Button("Play against engine")) {
                    ImGui::OpenPopup("playBot");
                    application.m_botDepth = 1;
                    
                }
            }
           
            ImGui::SameLine();
            if (ImGui::Button("Delete engine")) {
                it = application.m_Engines.erase(it);
                s_SelectedEngine = application.m_Engines.end();
            }
            else {
                ++it;
            }
            
        }
        //play against engine menue
        if (true) {
            
            if (ImGui::BeginPopupModal("playBot", nullptr, ImGuiWindowFlags_None)) {

                ImGui::Text("Select your color:");
                if (ImGui::RadioButton("White", application.m_botColour == 1)) application.m_botColour = 1; //bot spielt dann schwarz
                if (ImGui::RadioButton("Black", application.m_botColour == 0)) application.m_botColour = 0; 

                ImGui::Separator();
                ImGui::Text("Set bot search depth:");
                ImGui::SliderInt("Depth", &(application.m_botDepth), 1, 25);
                ImGui::Separator();

                if (ImGui::Button("Start Game", ImVec2(120, 0))) {
                    if (s_SelectedEngine == application.m_Engines.end()) {
                        try {
                            auto& selectedEngine = *(application.m_Engines.begin()); 
                            const std::string& path = selectedEngine.second.string();

                            m_GameStateManager->Reset();
                            m_rotate = (application.m_botColour == 0) ? true : false;
                    
                            
                            application.m_RunningEngine = Engine::Create(path);
                            application.m_RunningEngine->SetUpdateCallback([this](const Engine::BestContinuation& c) { EngineUpdate(c); });
                            application.m_RunningEngine->Init();
                            if(application.m_botColour == 0) application.m_RunningEngine->SetPosition(m_GameStateManager->GetCurrentFEN(),application.m_botDepth);
                            s_SelectedEngine = application.m_Engines.begin(); 
                        }
                        catch (EngineCreationFailure&) {
                            ImGui::OpenPopup("Failed to create engine");
                        }
                        catch (EngineNotReady&) {
                            ImGui::OpenPopup("Engine not ready");
                        }
                    }
                    m_GameStateManager->m_playAgainstEngine = true;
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
        if (application.m_RunningEngine->GetThreadException() != nullptr) {
            std::rethrow_exception(application.m_RunningEngine->GetThreadException());
        }
        ImGui::Text("%s", s_SelectedEngine->first.c_str());

        if (ImGui::Button("Stop engine")) {
            if (application.m_RunningEngine) {
                application.m_RunningEngine->Stop();
                application.m_RunningEngine.reset();
                application.m_RunningEngine = nullptr;
            } 
            s_SelectedEngine = application.m_Engines.end();
            application.m_playAgainstEngine = false;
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
            
            if(application.m_botDepth <= 0){
                ImGui::Text("%s", application.m_BestContinuationAlgebraicMoves.c_str());
                if (ImGui::Button("Copy to clipboard"))
                    ImGui::SetClipboardText(application.m_BestContinuationAlgebraicMoves.c_str());

            }
            
        }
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





































/*void Application::RenderEnginePanel(bool* show) {
    if (!*show)
        return;

    ImGui::Begin("Engine", show);

    static auto s_SelectedEngine = m_Engines.end();

    if(!m_RunningEngine) s_SelectedEngine = m_Engines.end();

    if (s_SelectedEngine == m_Engines.end()) {
        if (ImGui::Button("Create engine")) {
            ImGui::OpenPopup("Create engine");
        }
        ImGui::SameLine();
        if (m_gameStarted && !m_Engines.empty()) ImGui::Text("To play against engine cancel database game.\n");
        

        // Always centre this window when appearing
        ImVec2 centre = ImGui::GetMainViewport()->GetCentre();
        ImGui::SetNextWindowPos(centre, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

        if (ImGui::BeginPopupModal("Create engine", nullptr, ImGuiWindowFlags_None)) {
            static char path[255] = { 0 };
            static char name[64] = { 0 };

            ImGui::InputText("path", path, sizeof(path));
            if (ImGui::Button("Select executable")) {
                FileDialog::Open(path, sizeof(path));

                // If the 'name' field is empty, copy the executable name to it
                if (name[0] == '\0')
                    //strcpy_s(name, sizeof(name), std::filesystem::path(path).stem().u8string().c_str());
                    strcpy(name, std::filesystem::path(path).stem().u8string().c_str());
            }

            ImGui::InputText("name", name, sizeof(name));

            if (ImGui::Button("OK", ImVec2(120, 0))) {
                m_Engines.emplace_back(std::pair{ name, path });
                s_SelectedEngine = m_Engines.end();

                // "Reset" the strings for next time popup is opened
                path[0] = '\0';
                name[0] = '\0';
                ImGui::CloseCurrentPopup();
            }

            ImGui::SameLine();

            if (ImGui::Button("Cancel", ImVec2(120, 0))) {
                // "Reset" the strings for next time popup is opened
                path[0] = '\0';
                name[0] = '\0';
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        for (auto it = m_Engines.begin(); it != m_Engines.end();) {
            const std::string& name = it->first;
            const std::filesystem::path& path = it->second;

            ImGui::Separator();
            ImGui::Text("%s", name.c_str());
            ImGui::PushID((int)std::distance(m_Engines.begin(), it));

            if (ImGui::Button("Start engine")) {
                ImGui::PopID();

                try {
                    m_botDepth = 0;
                    //m_BoardFEN = "r1bqkb1r/pppp1ppp/2n2n2/3P4/3Qp3/2N2N2/PPP1PPPP/R1B1KB1R b KQkq - 1 5";
                    m_RunningEngine = Engine::Create(path);
                    m_RunningEngine->SetUpdateCallback([this](const Engine::BestContinuation& c) { OnEngineUpdate(c); });
                    m_RunningEngine->Init();
                    m_RunningEngine->SetPosition(m_BoardFEN,0);

                    s_SelectedEngine = it;
                }
                catch (EngineCreationFailure&) {
                    ImGui::OpenPopup("Failed to create engine");
                }
                catch (EngineNotReady&) {
                    ImGui::OpenPopup("Engine not ready");
                }
            }
            else {
                ImGui::PopID();
            }

            
            if(!m_gameStarted){
                ImGui::SameLine();
                if (ImGui::Button("Play against engine")) {
                    ImGui::OpenPopup("playBot");
                    m_botDepth = 1;
                    
                }
            }
           
            ImGui::SameLine();
            if (ImGui::Button("Delete engine")) {
                it = m_Engines.erase(it);
                s_SelectedEngine = m_Engines.end();
            }
            else {
                ++it;
            }
            
        }
        //play against engine menue
        if (true) {
            
            if (ImGui::BeginPopupModal("playBot", nullptr, ImGuiWindowFlags_None)) {

                ImGui::Text("Select your color:");
                if (ImGui::RadioButton("White", m_botColour == 1)) m_botColour = 1; //bot spielt dann schwarz
                if (ImGui::RadioButton("Black", m_botColour == 0)) m_botColour = 0; 

                ImGui::Separator();
                ImGui::Text("Set bot search depth:");
                ImGui::SliderInt("Depth", &m_botDepth, 1, 25);
                ImGui::Separator();

                if (ImGui::Button("Start Game", ImVec2(120, 0))) {
                    if (s_SelectedEngine == m_Engines.end()) {
                        try {
                            auto& selectedEngine = *m_Engines.begin(); 
                            const std::string& path = selectedEngine.second.string();

                            m_Board.Reset();  // Reset FEN string
                            m_BoardFEN = Board::StartFen;
                            rotate = (m_botColour == 0) ? true : false;
                    
                            
                            m_RunningEngine = Engine::Create(path);
                            m_RunningEngine->SetUpdateCallback([this](const Engine::BestContinuation& c) { OnEngineUpdate(c); });
                            m_RunningEngine->Init();
                            if(m_botColour == 0) m_RunningEngine->SetPosition(m_BoardFEN,m_botDepth);
                            s_SelectedEngine = m_Engines.begin(); 
                        }
                        catch (EngineCreationFailure&) {
                            ImGui::OpenPopup("Failed to create engine");
                        }
                        catch (EngineNotReady&) {
                            ImGui::OpenPopup("Engine not ready");
                        }
                    }
                    m_playAgainstEngine = true;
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
        if (m_RunningEngine->GetThreadException() != nullptr) {
            std::rethrow_exception(m_RunningEngine->GetThreadException());
        }
        ImGui::Text("%s", s_SelectedEngine->first.c_str());

        if (ImGui::Button("Stop engine")) {
            if (m_RunningEngine) {
                m_RunningEngine->Stop();
                m_RunningEngine.reset();
                m_RunningEngine = nullptr;
            } 
            s_SelectedEngine = m_Engines.end();
            m_playAgainstEngine = false;
        } else {
            ImGui::Text("Depth: %i", m_BestContinuation.Depth);

            if (!m_BestContinuation.Mate) {
                float score = (float)m_BestContinuation.Score * 0.01f;
                if (m_Board.GetPlayerTurn() == Black) score *= -1.0f;

                ImGui::Text("Score: %.2f", score);
            } else {
                const char* text = (m_Board.GetPlayerTurn() == White) ? "Score: M%i" : "Score: -M%i";
                if(m_botDepth <= 0) ImGui::Text(text, m_BestContinuation.Score);
            }
            
            if(m_botDepth <= 0){
                ImGui::Text("%s", m_BestContinuationAlgebraicMoves.c_str());
                if (ImGui::Button("Copy to clipboard"))
                    ImGui::SetClipboardText(m_BestContinuationAlgebraicMoves.c_str());

            }
            
        }
    }

    // TODO: ImGui Error message wrapper?
    ImVec2 centre = ImGui::GetMainViewport()->GetCentre();
    ImGui::SetNextWindowPos(centre, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal("Failed to create engine")) {
        if (ImGui::Button("OK"))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    centre = ImGui::GetMainViewport()->GetCentre();
    ImGui::SetNextWindowPos(centre, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal("Engine not ready")) {
        if (ImGui::Button("OK"))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::End();
}

void Application::OnEngineUpdate(const Engine::BestContinuation& bestContinuation) {
    m_BestContinuation = bestContinuation;

    Board moveTranslator(m_Board);

    std::ostringstream continuationText;
    for (LongAlgebraicMove m : m_BestContinuation.Continuation)
        continuationText << m.ToString() <<  " ";  

    m_BestContinuationAlgebraicMoves = continuationText.str();
}
*/