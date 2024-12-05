#include "Application.h"

#include <imgui.h>

#include <glm/gtc/type_ptr.hpp>

void Application::RenderGameControlPanel(bool* show) {
    if (!*show)
        return;

    
    ImGui::Begin("GameControl", show);

    if(ImGui::BeginTable("ControlsTable", 2, ImGuiTableFlags_SizingFixedFit)){
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (ImGui::Button("<-")){
            //m_Board.FromFEN("rnbqkbnr/ppp1p1pp/5p2/3p4/1P2P3/8/P1PP1PPP/RNBQKBNR w KQkq - 0 3\0");
            if(m_BoardFENidx > 0){
                m_Board.FromFEN(m_BoardFENprev[m_BoardFENidx-1]);
                m_BoardFENidx-=1;
            }
            
        }
        ImGui::TableNextColumn();
        if (ImGui::Button("->")) {
            if(m_BoardFENidx < m_BoardFENprev.size()-1){
                m_Board.FromFEN(m_BoardFENprev[m_BoardFENidx+1]);
                m_BoardFENidx+=1;
            }
        }
        ImGui::EndTable();
    }

    
    

    
    ImGui::End();
}
