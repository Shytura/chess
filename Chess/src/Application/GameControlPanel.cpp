#include "Application.h"

#include <imgui.h>

#include <glm/gtc/type_ptr.hpp>


std::string formatTime(std::chrono::milliseconds timeLeft) {
    int minutes = std::chrono::duration_cast<std::chrono::minutes>(timeLeft).count();
    int seconds = std::chrono::duration_cast<std::chrono::seconds>(timeLeft).count() % 60;
    std::ostringstream timeStream;
    timeStream << std::setfill('0') << std::setw(2) << minutes << ":"<< std::setfill('0') << std::setw(2) << seconds;
    return timeStream.str();
}


void Application::RenderGameControlPanel(bool* show) {
    if (!*show)
        return;

    ImGui::Begin("GameControl", show);

    if(m_mate) Mate();
    if(m_staleMate) Stalemate();

    if(ImGui::BeginTable("ControlsTable", 2, ImGuiTableFlags_SizingFixedFit)){
        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        if (ImGui::Button("<-")){
            //m_Board.FromFEN("rnbqkbnr/ppp1p1pp/5p2/3p4/1P2P3/8/P1PP1PPP/RNBQKBNR w KQkq - 0 3\0");
            if(m_BoardFENidx > 0){
                std::string prevFEN = m_BoardFENprev[m_BoardFENidx-1];
                m_Board.FromFEN(prevFEN);
                m_BoardFEN = prevFEN;
                m_BoardFENidx-=1;
            }
        }
        
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("backward");
            ImGui::EndTooltip();
        }
        ImGui::TableNextColumn();

        if (ImGui::Button("->")) {
            if(m_BoardFENidx < m_BoardFENprev.size()-1){
                m_Board.FromFEN(m_BoardFENprev[m_BoardFENidx+1]);
                m_BoardFENidx+=1;
            }
        }
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("forward");
            ImGui::EndTooltip();
        }
        ImGui::EndTable();
    }
    ImGui::Separator();
    ImGui::Text("Chess Clock");

    // Verbleibende Zeit für beide Spieler anzeigen
    
    ImGui::Text("White: %s", formatTime(m_WhiteTimeLeft).c_str());
    ImGui::Text("Black: %s", formatTime(m_BlackTimeLeft).c_str());

    ImGui::Separator();

    if(ImGui::BeginTable("Rotation", 2, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (ImGui::Button("rotate")) {
            rotate = rotate ? false : true;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("rotates the chessboard");
            ImGui::EndTooltip();
        }
        ImGui::TableNextColumn();
        if (ImGui::Button(lockRotate ? "    locked" : "unlocked")) {
           lockRotate = lockRotate ? false : true;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("automatic rotation");
            ImGui::EndTooltip();
        }
        ImGui::EndTable();
    }
    ImGui::End();
}

