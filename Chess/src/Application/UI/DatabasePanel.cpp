// UIManager.cpp
#include "../UIManager.h"
#include "../Application.h" // Für Zugriff auf Application::Get() und m_chess_db
#include "../GameStateManager.h" // Für m_GameStateManager
// #include "Graphics/Renderer.h" // Falls benötigt
#include <imgui.h>
#include <sstream> // Für String-Formatierung

// (Diese g_List1 ist nicht mehr nötig, wenn du die DB verwendest)
// std::vector<std::string> g_List1 = { ... };

void UIManager::InitializeDatabasePanel() {
    // Diese Methode könnte beim Start aufgerufen werden oder wenn das Panel zum ersten Mal sichtbar wird,
    // um die Liste initial zu füllen.
    m_db_needs_list_refresh = true;
}

void UIManager::RenderDatabasePanel(bool* show) {
    if (!*show) {
        return;
    }

    ImGui::Begin("Database", show);

    Application& app = Application::Get(); // Hol dir die Application-Instanz
    ChessDatabase* db = app.m_chess_db.get(); // Hol dir den Zeiger zur Datenbank

    if (!db) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "FEHLER: Datenbankverbindung nicht verfügbar!");
        ImGui::End();
        return;
    }

    // --- Ansicht 1: Spiele suchen und auswählen ---
    if (!m_GameStateManager->GetDatabaseGame()) {
        ImGui::Text("Spiele suchen:");
        ImGui::Separator();

        // Filtereingaben
        bool search_triggered = false;
        ImGui::InputText("Weiß##DBFilter", m_db_filter_white, IM_ARRAYSIZE(m_db_filter_white));
        if (ImGui::IsItemDeactivatedAfterEdit()) search_triggered = true;
        ImGui::SameLine();
        ImGui::InputText("Schwarz##DBFilter", m_db_filter_black, IM_ARRAYSIZE(m_db_filter_black));
        if (ImGui::IsItemDeactivatedAfterEdit()) search_triggered = true;

        ImGui::InputText("Event##DBFilter", m_db_filter_event, IM_ARRAYSIZE(m_db_filter_event));
        if (ImGui::IsItemDeactivatedAfterEdit()) search_triggered = true;
        ImGui::SameLine();
        ImGui::InputText("ECO##DBFilter", m_db_filter_eco, IM_ARRAYSIZE(m_db_filter_eco));
        if (ImGui::IsItemDeactivatedAfterEdit()) search_triggered = true;

        if (ImGui::Button("Suchen##DBSearch") || m_db_needs_list_refresh) {
            search_triggered = true;
        }

        if (search_triggered) {
            m_db_game_list_cache = db->findGames(m_db_filter_white, m_db_filter_black, m_db_filter_event, m_db_filter_eco, 100); // Limit 100
            m_db_selected_game_idx = -1; // Auswahl zurücksetzen
            m_db_needs_list_refresh = false;
        }

        ImGui::Separator();
        ImGui::Text("Gefundene Spiele: %zu", m_db_game_list_cache.size());

        // Liste der Spiele
        float list_height = ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing() * 2.5f; // Platz für Button unten lassen
        if (list_height < ImGui::GetTextLineHeightWithSpacing() * 5) list_height = ImGui::GetTextLineHeightWithSpacing() * 5; // Mindesthöhe

        if (ImGui::BeginListBox("##DBGameList", ImVec2(-FLT_MIN, list_height))) {
            for (int i = 0; i < m_db_game_list_cache.size(); ++i) {
                const auto& header = m_db_game_list_cache[i];
                // Formatierung für die Anzeige in der Liste
                std::stringstream ss;
                ss << "#" << header.game_db_id << ": "
                   << header.white_player_name << " (" << (header.white_elo ? std::to_string(*header.white_elo) : "----") << ") vs "
                   << header.black_player_name << " (" << (header.black_elo ? std::to_string(*header.black_elo) : "----") << ") "
                   << "[" << header.result << "] "
                   << (header.event != "Unknown" && !header.event.empty() ? header.event : "")
                   << (!header.eco_code.empty() && header.eco_code != "?" ? " (" + header.eco_code + ")" : "");

                if (ImGui::Selectable(ss.str().c_str(), m_db_selected_game_idx == i)) {
                    m_db_selected_game_idx = i;
                }
                if (ImGui::IsItemHovered() && m_db_selected_game_idx == i) {
                    ImGui::BeginTooltip();
                    ImGui::Text("ID: %d", header.game_db_id);
                    ImGui::Text("Datum: %s", header.date.c_str());
                    ImGui::Text("Ort: %s", header.site.c_str());
                    ImGui::Text("Runde: %s", header.round.c_str());
                    ImGui::Text("ECO: %s", header.eco_code.c_str());
                    // Optional: Opening Name, wenn du ihn lädst
                    ImGui::EndTooltip();
                }
            }
            ImGui::EndListBox();
        }

        if (m_db_selected_game_idx != -1) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.6f, 0.2f, 1.0f)); // Grüner Button
            if (ImGui::Button("Ausgewähltes Spiel laden und abspielen", ImVec2(-FLT_MIN, 0))) {
                int game_to_load_id = m_db_game_list_cache[m_db_selected_game_idx].game_db_id;
                std::optional<FullGameData> game_data_opt = db->loadFullGame(game_to_load_id);

                if (game_data_opt) {
                    const FullGameData& full_game = *game_data_opt;
                    m_db_loaded_game_header = full_game.header; // Speichere Header für Anzeige

                    m_GameStateManager->Reset();

                    if (app.m_Engine) { // Zugriff auf Engine über Application
                        app.m_Engine->Stop();
                    }
                    m_GameStateManager->SetPlayAgainstEngine(false);
                    m_GameStateManager->SetEngineAnalyzing(false);
                    m_GameStateManager->SetDatabaseGame(true);

                    std::vector<std::string> fen_history_for_replay;
                    fen_history_for_replay.push_back(full_game.initial_fen);
                    for (const auto& move_data : full_game.moves) {
                        fen_history_for_replay.push_back(move_data.fen_after_move);
                    }
                    m_GameStateManager->SetMBoardFENprev(fen_history_for_replay);
                    
                    // TODO: Optional: SAN-Züge an GameStateManager übergeben, wenn benötigt für Anzeige
                    // std::vector<std::string> san_moves;
                    // for (const auto& move_data : full_game.moves) san_moves.push_back(move_data.san);
                    // m_GameStateManager->SetGameMovesSAN(san_moves); // Du bräuchtest so eine Methode

                    std::cout << "UIManager: Spiel ID " << full_game.header.game_db_id << " geladen (" << full_game.moves.size() << " Züge)." << std::endl;
                    // Das Replay-Panel (oder wo auch immer die Steuerung ist) kann nun loslegen.
                } else {
                    std::cerr << "UIManager: Fehler beim Laden von Spiel ID " << game_to_load_id << std::endl;
                    // TODO: Benutzerfeedback, z.B. ImGui::OpenPopup("ErrorLoadingGame");
                }
            }
            ImGui::PopStyleColor();
        } else {
            ImGui::BeginDisabled();
            ImGui::Button("Ausgewähltes Spiel laden und abspielen", ImVec2(-FLT_MIN, 0));
            ImGui::EndDisabled();
        }
    }
    // --- Ansicht 2: Spiel ist geladen ---
    else {
        ImGui::Text("Datenbankspiel geladen:");
        ImGui::Separator();
        if (m_db_loaded_game_header) {
            const auto& h = *m_db_loaded_game_header;
            ImGui::Text("ID: %d", h.game_db_id);
            ImGui::TextWrapped("Weiß: %s (%s)", h.white_player_name.c_str(), (h.white_elo ? std::to_string(*h.white_elo) : "N/A").c_str());
            ImGui::TextWrapped("Schwarz: %s (%s)", h.black_player_name.c_str(), (h.black_elo ? std::to_string(*h.black_elo) : "N/A").c_str());
            ImGui::Text("Event: %s, Runde: %s", h.event.c_str(), h.round.c_str());
            ImGui::Text("Datum: %s, Ort: %s", h.date.c_str(), h.site.c_str());
            ImGui::Text("Ergebnis: %s, ECO: %s", h.result.c_str(), h.eco_code.c_str());
        } else {
            ImGui::Text("Keine Header-Informationen für das geladene Spiel verfügbar.");
        }

        ImGui::Separator();
        ImGui::Text("Züge im Replay-Puffer: %zu", m_GameStateManager->GetMBoardFENprev().size());
        // Hier könnten die Replay-Steuerelemente (Vor, Zurück, etc.) sein,
        // oder sie sind in einem anderen Panel und dieses Panel zeigt nur Infos.

        ImGui::Spacing();
        if (ImGui::Button("Geladenes Spiel schließen / Zurück zur Liste", ImVec2(-FLT_MIN, 0))) {
            m_GameStateManager->Reset(); // Setzt DatabaseGame-Flag etc. zurück
            // m_GameStateManager->SetDatabaseGame(false); // Wird durch Reset() erledigt, wenn Reset() das so implementiert.
            m_db_needs_list_refresh = true; // Liste beim nächsten Mal neu laden
            m_db_loaded_game_header = std::nullopt; // Geladene Header-Infos löschen
            m_db_selected_game_idx = -1; // Auswahl in der Liste zurücksetzen
        }
    }

    ImGui::End();
}