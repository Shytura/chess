#include "../UIManager.h"

#include <imgui.h>

#include <glm/gtc/type_ptr.hpp>

std::string formatTimeOld(int timeLeft) {
    auto duration = std::chrono::milliseconds(timeLeft);
    int minutes = std::chrono::duration_cast<std::chrono::minutes>(duration).count();
    int seconds = std::chrono::duration_cast<std::chrono::seconds>(duration).count() % 60;
    std::ostringstream timeStream;
    timeStream << std::setfill('0') << std::setw(2) << minutes << ":"<< std::setfill('0') << std::setw(2) << seconds;
    return timeStream.str();
}

void UIManager::RenderNavigationRow(){
    // Apply the same styling context as the move list BEFORE creating the table
    ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);  // No rounding
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 6.0f));  // No horizontal padding
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));  // No spacing
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0.0f, 0.0f));  // No cell padding
    
    if(ImGui::BeginTable("ControlsTable", 3, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoHostExtendX)){
        // Set up column widths to match move history exactly: 20% + 40% + 40%
        ImGui::TableSetupColumn("Rotate", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.2f);
        ImGui::TableSetupColumn("Backward", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.4f);
        ImGui::TableSetupColumn("Forward", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.4f);
        
        ImGui::TableNextRow();
        
        // Rotate button (20% width) - uses default button colors
        ImGui::TableSetColumnIndex(0);
        if (ImGui::Button("<->", ImVec2(-FLT_MIN, 0))) {
            m_rotate = !m_rotate;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 6));
            ImGui::BeginTooltip();
            ImGui::Text("rotate");
            ImGui::EndTooltip();
            ImGui::PopStyleVar();
        }

        // Backward button (40% width) - uses default button colors
        ImGui::TableSetColumnIndex(1);
        if (ImGui::Button("<-", ImVec2(-FLT_MIN, 0))) {
            m_GameStateManager->StepBackwards();
            m_RequestMoveListScroll = true;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 6));
            ImGui::BeginTooltip();
            ImGui::Text("backward");
            ImGui::EndTooltip();
            ImGui::PopStyleVar();
        }
        
        // Forward button (40% width) - uses default button colors
        ImGui::TableSetColumnIndex(2);
        if (ImGui::Button("->", ImVec2(-FLT_MIN, 0))) {
            m_GameStateManager->StepForwards();
            m_RequestMoveListScroll = true;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 6));
            ImGui::BeginTooltip();
            ImGui::Text("forward");
            ImGui::EndTooltip();
            ImGui::PopStyleVar();
        }
        
        ImGui::EndTable();
    }
    
    ImGui::PopStyleVar(5); // Pop button styling vars
}

void UIManager::RenderClockRow(){
    ImGui::Text("Chess Clock");

    // Verbleibende Zeit für beide Spieler anzeigen
    std::pair<int, int> remainingTimes =  m_GameStateManager->GetRemainingTimes();
    ImGui::Text("White: %s", formatTimeOld(remainingTimes.first).c_str());
    ImGui::Text("Black: %s", formatTimeOld(remainingTimes.second).c_str());

    ImGui::Separator();

}
void UIManager::RenderRotationRow(){
    if(ImGui::BeginTable("Rotation", 2, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (ImGui::Button("rotate")) {
            m_rotate = !m_rotate;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("rotates the chessboard");
            ImGui::EndTooltip();
        }
        ImGui::TableNextColumn();
        if (ImGui::Button(m_lockRotate ? "    locked" : "unlocked")) {
           m_lockRotate = !m_lockRotate;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("automatic rotation");
            ImGui::EndTooltip();
        }
        ImGui::EndTable();
    }
}
void UIManager::RenderGameControlPanel(bool* show) {
    if (!*show) return;

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 windowSize = ImVec2(viewport->WorkSize.x/3, viewport->WorkSize.y);
    ImVec2 windowPos = ImVec2(viewport->WorkPos.x + viewport->WorkSize.x* (2.0f/3.0f), viewport->WorkPos.y);
    
    ImGui::SetNextWindowSize(windowSize, ImGuiCond_Always);
    ImGui::SetNextWindowPos(windowPos, ImGuiCond_Always);

    // Increased window padding for better spacing throughout the panel
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(30, 60));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 4));
    // Add item spacing for better separation between elements
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 8));

    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar;
    ImGui::Begin("GameControl", show, window_flags);
    
    // Add the game info at the top
    RenderGameInfo();
    ImGui::Spacing();
    
    // Add the move list between game info and navigation
    RenderMoveList();
    ImGui::Spacing();
    
    RenderNavigationRow();
    //RenderClockRow();
    //RenderRotationRow();
    
    ImGui::End();
    
    ImGui::PopStyleVar(3); // Pop all three style vars
}


void UIManager::RenderGameInfo() {
    // Only render if we have database game info
    if (!m_CurrentDatabaseGame.has_value()) {
        return;
    }
    
    const auto& gameInfo = m_CurrentDatabaseGame.value();
    
    // Title with subtle styling
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.9f, 0.9f, 0.5f, 1.0f));
    ImGui::Text("Current Game");
    ImGui::PopStyleColor();
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Single table for all game information including players
    if (ImGui::BeginTable("GameInfoTable", 2, ImGuiTableFlags_SizingFixedFit)) {
        // White player row
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
        ImGui::Text("White:");
        ImGui::PopStyleColor();
        ImGui::TableNextColumn();
        ImGui::Text(" %s", gameInfo.white_player_name.c_str());
        if (gameInfo.white_elo.has_value()) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "(%d)", gameInfo.white_elo.value());
        }
        
        // Black player row
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
        ImGui::Text("Black:");
        ImGui::PopStyleColor();
        ImGui::TableNextColumn();
        ImGui::Text(" %s", gameInfo.black_player_name.c_str());
        if (gameInfo.black_elo.has_value()) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "(%d)", gameInfo.black_elo.value());
        }
        
        ImGui::EndTable();
    }
    
    ImGui::Spacing(); // Divider space between players and game details
    
    // Game details table
    if (ImGui::BeginTable("GameDetailsTable", 2, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
        ImGui::Text("Event:");
        ImGui::PopStyleColor();
        ImGui::TableNextColumn();
        ImGui::Text("%s", gameInfo.event.c_str());
        
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
        ImGui::Text("Date:");
        ImGui::PopStyleColor();
        ImGui::TableNextColumn();
        ImGui::Text("%s", gameInfo.date.c_str());
        
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
        ImGui::Text("Result:");
        ImGui::PopStyleColor();
        ImGui::TableNextColumn();
        // Color code the result
        if (gameInfo.result == "1-0") {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.8f, 0.5f, 1.0f));
        } else if (gameInfo.result == "0-1") {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.5f, 0.5f, 1.0f));
        } else {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.5f, 1.0f));
        }
        ImGui::Text("%s", gameInfo.result.c_str());
        ImGui::PopStyleColor();
        
        ImGui::EndTable();
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
}

void UIManager::RenderMoveList() {
    // Only render if we have database moves
    if (m_DatabaseMoveList.empty()) {
        return;
    }
   
    // Calculate dynamic height - take all available space minus space for control buttons
    float availableHeight = ImGui::GetContentRegionAvail().y;
    float controlButtonHeight = ImGui::GetFrameHeight() + ImGui::GetStyle().ItemSpacing.y * 2; // Button + spacing
    float separatorHeight = ImGui::GetStyle().ItemSpacing.y * 2; // Spacing around separator
    float moveListHeight = availableHeight - controlButtonHeight - separatorHeight - 20.0f; // 20px buffer
    
    // Ensure minimum height
    moveListHeight = std::max(moveListHeight, 100.0f);
    
    // Modern scrollable container with subtle styling
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.08f, 0.12f, 0.9f));
    
    if (ImGui::BeginChild("MoveListChild", ImVec2(0, moveListHeight), true, ImGuiWindowFlags_NoScrollbar)) {
        
        int currentMoveIndex = m_GameStateManager->GetCurrentMoveIndex();
        
        // Set up modern button styling - edge to edge, no rounding, no padding
        ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.5f, 0.5f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);  // No rounding
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 6.0f));  // No horizontal padding
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));  // Minimal vertical spacing
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0.0f, 0.0f));  // No cell padding

        // --- Corrected Scroll Logic ---
        // Perform auto-scroll only when requested, and do it BEFORE rendering the table.
        
        
        // Use table for perfect alignment - 3 columns: 20% + 40% + 40%
        if (ImGui::BeginTable("MoveTable", 3, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoHostExtendX)) {
            // Set column widths
            ImGui::TableSetupColumn("Number", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.2f);
            ImGui::TableSetupColumn("White", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.4f);
            ImGui::TableSetupColumn("Black", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.4f);
            
            for (int i = 0; i < m_DatabaseMoveList.size(); i += 2) {
                int moveNumber = (i / 2) + 1;
                
                ImGui::TableNextRow();
                
                // Move number column (20%)
                ImGui::TableSetColumnIndex(0);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6f, 0.6f, 0.7f, 1.0f));
                ImGui::Text("%2d.", moveNumber);
                ImGui::PopStyleColor();
                
                // White move column (40%)
                ImGui::TableSetColumnIndex(1);
                bool isCurrentWhiteMove = (i + 1 == currentMoveIndex);
                
                if (isCurrentWhiteMove && !m_RequestMoveListScroll) {
                    // Current move highlight
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.5f, 0.8f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.55f, 0.85f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.2f, 0.45f, 0.75f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
                } else {
                    // Normal move styling
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.15f, 0.18f, 0.8f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.1f, 0.1f, 0.15f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.9f, 0.9f, 0.9f, 1.0f));
                }
                
                // Button fills entire column width
                if (ImGui::Button(m_DatabaseMoveList[i].c_str(), ImVec2(-FLT_MIN, 0))) {
                    m_GameStateManager->SetFENHistoryIndex(i + 1);
                    m_RequestMoveListScroll = true; // Request scroll on click
                }
                ImGui::PopStyleColor(4);
                
                // Black move column (40%) - if exists
                if (i + 1 < m_DatabaseMoveList.size()) {
                    ImGui::TableSetColumnIndex(2);
                    bool isCurrentBlackMove = (i + 2 == currentMoveIndex);
                    
                    if (isCurrentBlackMove && !m_RequestMoveListScroll) {
                        // Current move highlight
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.5f, 0.8f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.55f, 0.85f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.2f, 0.45f, 0.75f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
                    } else {
                        // Normal styling
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.15f, 0.18f, 0.8f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.1f, 0.1f, 0.15f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.9f, 0.9f, 0.9f, 1.0f));
                    }
                    
                    // Button fills entire column width
                    if (ImGui::Button(m_DatabaseMoveList[i + 1].c_str(), ImVec2(-FLT_MIN, 0))) {
                        m_GameStateManager->SetFENHistoryIndex(i + 2);
                        m_RequestMoveListScroll = true; // Request scroll on click
                    }
                    ImGui::PopStyleColor(4);
                }
            }
            
            ImGui::EndTable();
        }

        if (m_RequestMoveListScroll) {
            // Calculate exact row height based on current style
            float rowHeight = ImGui::GetFrameHeight();
            
            // Calculate which row contains the current move
            int currentMove = currentMoveIndex - 1; // Convert to 0-based index
            int targetRowIndex = 0;
            
            if (currentMove >= 0) {
                targetRowIndex = currentMove / 2; // Each row contains 2 moves (white and black)
            }
            
            // Calculate the target scroll position to put the clicked move at the top
            float targetScrollY = targetRowIndex * rowHeight;
            
            // Get scroll limits
            float maxScrollY = ImGui::GetScrollMaxY();
            
            // Clamp to valid scroll range
            targetScrollY = std::max(0.0f, std::min(targetScrollY, maxScrollY));
            
            // Set scroll position to put clicked move at top
            ImGui::SetScrollY(targetScrollY);
            
            m_RequestMoveListScroll = false; // Reset the flag
        }
        
        ImGui::PopStyleVar(5); // Pop button styling vars
        ImGui::EndChild();
    }
    
    ImGui::PopStyleColor(1); // Pop child background
    ImGui::PopStyleVar(2); // Pop child styling vars
    
    ImGui::Spacing();
}

void UIManager::NotifyGameLoadedFromDatabase(const FullGameData& game_data) {
    // Store the game header information for display
    m_CurrentDatabaseGame = game_data.header;
    
    // Populate the move list from database moves
    m_GameStateManager->ClearMoveList();
    std::vector<std::string> moveList;
    
    for (const auto& move : game_data.moves) {
        moveList.push_back(move.san);
    }
    
    // Set the move list in GameStateManager
    m_DatabaseMoveList = moveList;
}

void UIManager::EndDatabaseReplay() {
    // Clear the current database game info when ending replay
    m_CurrentDatabaseGame.reset();
}
