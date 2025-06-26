#include "../UIManager.h"

#include <imgui.h>

#include <glm/gtc/type_ptr.hpp>
#include <ctime>
#include <chrono>

std::string formatTimeOld(int timeLeft) {
    auto duration = std::chrono::milliseconds(timeLeft);
    int minutes = std::chrono::duration_cast<std::chrono::minutes>(duration).count();
    int seconds = std::chrono::duration_cast<std::chrono::seconds>(duration).count() % 60;
    std::ostringstream timeStream;
    timeStream << std::setfill('0') << std::setw(2) << minutes << ":"<< std::setfill('0') << std::setw(2) << seconds;
    return timeStream.str();
}

std::string formatEvaluation(double eval) {
    char evalText[16];
    
    if (eval >= 10000.0) {
        // Weiß hat gewonnen (KORRIGIERT)
        snprintf(evalText, sizeof(evalText), "1-0");
    } else if (eval >= 9500.0) {
        // Matt für Weiß in X Zügen (KORRIGIERT)
        int mateIn = (int)(10000.0 - eval);
        snprintf(evalText, sizeof(evalText), "M%d", mateIn);
    } else if (eval <= -10000.0) {
        // Schwarz hat gewonnen (KORRIGIERT)  
        snprintf(evalText, sizeof(evalText), "0-1");
    } else if (eval <= -9500.0) {
        // Matt für Schwarz in X Zügen (KORRIGIERT)
        int mateIn = (int)(10000.0 + eval);
        snprintf(evalText, sizeof(evalText), "-M%d", mateIn);
    } else {
        // Normale Eval-Werte
        if (eval > 0)
            snprintf(evalText, sizeof(evalText), "+%.2f", eval);
        else
            snprintf(evalText, sizeof(evalText), "%.2f", eval);
    }
    
    return std::string(evalText);
}

ImVec4 getEvalColor(double eval) {
    if (eval >= 9500.0) {
        return ImVec4(0.5f, 0.8f, 0.5f, 1.0f); // Grün für Weiß-Sieg/Vorteil (KORRIGIERT)
    } else if (eval <= -9500.0) {
        return ImVec4(0.8f, 0.5f, 0.5f, 1.0f); // Rot für Schwarz-Sieg/Vorteil (KORRIGIERT)
    } else {
        return ImVec4(0.9f, 0.9f, 0.9f, 1.0f); // Normal
    }
}

void UIManager::RenderNavigationRow(){
    // Apply the same styling context as the move list BEFORE creating the table
    ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);  // No rounding
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 6.0f));  // No horizontal padding
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));  // No spacing
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0.0f, 0.0f));  // No cell padding
    
    if(ImGui::BeginTable("ControlsTable", 4, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoHostExtendX)){
        // Set up column widths to match move history exactly: 20% for Rotate, 30% for Backward, 30% for Forward, and 20% for Graph
        ImGui::TableSetupColumn("Rotate", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.2f);
        ImGui::TableSetupColumn("Backward", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.3f);
        ImGui::TableSetupColumn("Forward", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.3f);
        ImGui::TableSetupColumn("Graph", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.2f);
        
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

        // Backward button (30% width) - uses default button colors
        ImGui::TableSetColumnIndex(1);
        bool canGoBackward = true;
        if (!m_DatabaseMoveList.empty()) {
            int currentIndex = m_GameStateManager->GetCurrentMoveIndexForGraph();
            canGoBackward = (currentIndex >= 0);
        }
        if (ImGui::Button("<-", ImVec2(-FLT_MIN, 0))) {
            if (!m_DatabaseMoveList.empty()) {
                // Database-Navigation
                int currentIndex = m_GameStateManager->GetCurrentMoveIndexForGraph();
                int prevIndex = currentIndex - 1;
                if (prevIndex >= -1) {  // -1 ist die Startposition
                    if (prevIndex == -1) {
                        m_GameStateManager->Reset();
                        m_GameStateManager->SetCurrentMoveIndex(-1);
                    } else {
                        JumpToDatabaseMove(prevIndex);
                    }
                    
                    // Graph-Synchronisation
                    if (m_EvaluationGraph) {
                        m_EvaluationGraph->SetSelectedMoveIndex(prevIndex);
                    }
                }
            } else {
                // Normale Navigation
                m_GameStateManager->StepBackwards();
            }
            m_RequestMoveListScroll = true;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 6));
            ImGui::BeginTooltip();
            ImGui::Text("backward");
            ImGui::EndTooltip();
            ImGui::PopStyleVar();
        }
        
        // Forward button (30% width) - uses default button colors
        ImGui::TableSetColumnIndex(2);
        bool canGoForward = true;
        if (!m_DatabaseMoveList.empty()) {
            int currentIndex = m_GameStateManager->GetCurrentMoveIndexForGraph();
            canGoForward = (currentIndex < (int)m_DatabaseMoveList.size() - 1);
        }
        if (ImGui::Button("->", ImVec2(-FLT_MIN, 0))) {
            if (!m_DatabaseMoveList.empty()) {
                int currentIndex = m_GameStateManager->GetCurrentMoveIndexForGraph();
                int nextIndex = currentIndex + 1;
                if (nextIndex < m_DatabaseMoveList.size()) {
                    JumpToDatabaseMove(nextIndex);
                    
                    // Graph-Synchronisation
                    if (m_EvaluationGraph) {
                        m_EvaluationGraph->SetSelectedMoveIndex(nextIndex);
                    }
                }
            } else {
                m_GameStateManager->StepForwards();
            }
            m_RequestMoveListScroll = true;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 6));
            ImGui::BeginTooltip();
            ImGui::Text("forward");
            ImGui::EndTooltip();
            ImGui::PopStyleVar();
        }
        ImGui::TableSetColumnIndex(3);
        if (ImGui::Button("Graph", ImVec2(-FLT_MIN, 0))) {
            ShowEvaluationGraph();
        }
        if (ImGui::IsItemHovered()) {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 6));
            ImGui::BeginTooltip();
            ImGui::Text("Show Evaluation Graph");
            ImGui::EndTooltip();
            ImGui::PopStyleVar();
        }
        
        ImGui::EndTable();
    }
    
    ImGui::PopStyleVar(5); // Pop button styling vars

    ImGui::Spacing(); // Add some space after the table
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
UIAction UIManager::RenderGameControlPanel(bool* show) {
    
    
    UIAction action = UIAction::None;
    if (!*show) return action;
    

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 windowSize = ImVec2(viewport->WorkSize.x/2, viewport->WorkSize.y);
    ImVec2 windowPos = ImVec2(viewport->WorkPos.x + viewport->WorkSize.x* (1.0f/2.0f), viewport->WorkPos.y);

    ImGui::SetNextWindowSize(windowSize, ImGuiCond_Always);
    ImGui::SetNextWindowPos(windowPos, ImGuiCond_Always);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(30, 60));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 4));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 8));

    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar;
    ImGui::Begin("GameControl", show, window_flags);
    
    // Add the game info at the top
    RenderGameInfo();
    ImGui::Spacing();

    // --- Navigation Controls (always visible, not scrollable) ---
    RenderNavigationRow();
    // --- Calculate heights for comment table and input field first ---
    int currentHistoryIdx = m_GameStateManager->GetCurrentMoveIndex();
    int currentMove = currentHistoryIdx - 1;
    /*std::vector<Comment>* commentsForCurrentMove = nullptr;
    if (currentMove >= 0 && currentMove < m_DatabaseMoveList.size()) {
        commentsForCurrentMove = &m_DatabaseMoveList[currentMove].comments;
    }*/
    //int commentCount = commentsForCurrentMove && !commentsForCurrentMove->empty() ? (int)commentsForCurrentMove->size() : 0;

    float inputFieldHeight = ImGui::GetFrameHeightWithSpacing(); // input + button + margin
    float minCommentTableHeight = ImGui::GetFrameHeightWithSpacing(); // minimal height for empty state
    float commentTableHeight = minCommentTableHeight; // Start with minimal height
    const std::vector<CommentData>* comments = nullptr;
    if(currentMove >= 0 && currentMove < m_DatabaseMoveList.size()) {
        comments = &m_DatabaseMoveList[currentMove].comments;
        if (comments && comments->size() > 0) {
            float rowHeight = ImGui::GetFrameHeightWithSpacing();
            commentTableHeight = rowHeight * comments->size(); // 8px padding
            float maxCommentHeight = (ImGui::GetContentRegionAvail().y - inputFieldHeight)* 0.5f;
            if (commentTableHeight > maxCommentHeight) commentTableHeight = maxCommentHeight;
        } 

    }
    
    // Now subtract both input field and comment area from availableHeight for move table
    float availableHeight = ImGui::GetContentRegionAvail().y - ImGui::GetStyle().ItemSpacing.y * 5 - inputFieldHeight;

    

    // --- Move Table (not scrollable) ---
    ImGui::BeginChild("MoveTableChild", ImVec2(0, availableHeight*0.5), true /* border */, ImGuiWindowFlags_NoScrollbar);
    RenderMoveList();
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // --- Comment Table (always present, minimal height if no comments) ---
 
    ImGui::BeginChild("CommentTableChild", ImVec2(0, availableHeight* 0.5), true, ImGuiWindowFlags_NoScrollbar);
    ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 6.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
    
    
    // Use SizingStretchProp to let columns automatically fill the available space proportionally.
    // This correctly accounts for the width taken by the vertical scrollbar.
    ImGuiTableFlags table_flags = ImGuiTableFlags_Borders |
                                ImGuiTableFlags_ScrollY | 
                                ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_SizingStretchProp; // <-- CHANGED

    if (ImGui::BeginTable("CommentsTable", 2, table_flags)) { // <-- CHANGED
        ImGui::TableSetupScrollFreeze(0, 1); // Freeze the header row

        // With a proportional sizing policy, the third parameter is a 'weight', not pixels.
        // We no longer need ImGuiTableColumnFlags_WidthFixed.
        // The tableSize variable is also no longer needed for this.
        ImGui::TableSetupColumn("Source",    ImGuiTableColumnFlags_None, 0.2f); // <-- CHANGED
        ImGui::TableSetupColumn("Comment", ImGuiTableColumnFlags_None, 0.8f); // <-- CHANGED

        
        ImGui::TableHeadersRow();
        
        if (comments && comments->size() > 0) {
            // ... the rest of your loop code is perfectly fine ...
            int commentIdx = 0;
            for (const auto& comment : *comments) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextWrapped("%s", comment.source.c_str());
                ImGui::TableSetColumnIndex(1);
                ImGui::TextWrapped("%s", comment.text.c_str());
                
                commentIdx++;
            }
        }
        ImGui::EndTable();
    }
    
    ImGui::PopStyleVar(4);
    ImGui::EndChild();
    
    // --- Input field fixed at the bottom ---
    ImGui::Spacing();
    
    static char commentInput[256] = "";
    ImGui::PushItemWidth(-100);
    ImGui::InputText("##CommentInput", commentInput, IM_ARRAYSIZE(commentInput));
    ImGui::PopItemWidth();
    ImGui::SameLine();
    if (ImGui::Button("Save")) {
        if (strlen(commentInput) > 0 && currentMove >= 0 && currentMove < m_DatabaseMoveList.size()) {
            CommentData newComment;
            newComment.text = std::string(commentInput);
            newComment.source = "Local"; // Use a proper source identifier
            newComment.move_db_id = m_DatabaseMoveList[currentMove].move_db_id; // Assuming move_db_id is available
            m_DatabaseMoveList[currentMove].comments.push_back(newComment); // Use current date or a proper date function
            commentInput[0] = '\0';
            action = UIAction::SaveComment;
        }
    }
    
    
    ImGui::End();
    ImGui::PopStyleVar(3);
    return action;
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
    

    ImGui::Separator();
 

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
    
  
    ImGui::Separator();
 
}

void UIManager::RenderMoveList() {
    // Only render if we have database moves
    if (m_DatabaseMoveList.empty()) {
        return;
    }
   
    // Calculate dynamic height - take all available space minus space for control buttons
    float availableHeight = ImGui::GetContentRegionAvail().y;
    
    float separatorHeight = ImGui::GetStyle().ItemSpacing.y * 2; // Spacing around separator
    float moveListHeight = availableHeight - separatorHeight; // 20px buffer
    
    // Ensure minimum height
    moveListHeight = std::max(moveListHeight, 100.0f);
    
    // Modern scrollable container with subtle styling
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.08f, 0.12f, 0.9f));
    
        int currentHistoryIdx = m_GameStateManager->GetCurrentMoveIndex();
        int currentMove = currentHistoryIdx - 1;
        
        // Set up modern button styling - edge to edge, no rounding, no padding
        ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.5f, 0.5f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);  // No rounding
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 6.0f));  // No horizontal padding
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));  // Minimal vertical spacing
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0.0f, 0.0f));  // No cell padding

        // --- Corrected Scroll Logic ---
        // Perform auto-scroll only when requested, and do it BEFORE rendering the table.
        
        
        // Use table for perfect alignment - 3 columns: 20% + 40% + 40%
        if (ImGui::BeginTable("MoveTable", 5, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoHostExtendX)) {
            // Set column widths
            ImGui::TableSetupColumn("Number", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.2f);
            ImGui::TableSetupColumn("White", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.2f);
            ImGui::TableSetupColumn("WhiteEval", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.2f);
            ImGui::TableSetupColumn("Black", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.2f);
            ImGui::TableSetupColumn("BlackEval", ImGuiTableColumnFlags_WidthFixed, ImGui::GetContentRegionAvail().x * 0.2f);
        
            auto renderMoveButton = [&](int moveIdx, bool isCurrentMove) {
                if (moveIdx >= m_DatabaseMoveList.size()) return;
                if (isCurrentMove && !m_RequestMoveListScroll) {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.5f, 0.8f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.55f, 0.85f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.2f, 0.45f, 0.75f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
                } else {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.15f, 0.18f, 0.8f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.1f, 0.1f, 0.15f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.9f, 0.9f, 0.9f, 1.0f));
                }
                if (ImGui::Button(m_DatabaseMoveList[moveIdx].san.c_str(), ImVec2(-FLT_MIN, 0))) {
                    m_GameStateManager->SetFENHistoryIndex(moveIdx + 1);
                    m_RequestMoveListScroll = true;
                }
                ImGui::PopStyleColor(4);
            };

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
                renderMoveButton(i, (i  == currentMove));

                // KORREKTUR: Eval-Anzeige für Weiß
                ImGui::TableSetColumnIndex(2);
                double eval = m_DatabaseMoveList[i].eval_score_after_move;
                std::string evalText = formatEvaluation(eval);
                
                float textWidth = ImGui::CalcTextSize(evalText.c_str()).x;
                float cellWidth = ImGui::GetColumnWidth();
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cellWidth - textWidth) * 0.5f);
                
                ImGui::PushStyleColor(ImGuiCol_Text, getEvalColor(eval));
                ImGui::Text("%s", evalText.c_str());
                ImGui::PopStyleColor();

                if (i + 1 < m_DatabaseMoveList.size()) {
                    ImGui::TableSetColumnIndex(3);
                    renderMoveButton(i + 1, (i + 1 == currentMove));
                    

                    // KORREKTUR: Eval-Anzeige für Schwarz
                    ImGui::TableSetColumnIndex(4);
                    double evalB = m_DatabaseMoveList[i+1].eval_score_after_move;
                    std::string evalTextB = formatEvaluation(evalB);
                    
                    textWidth = ImGui::CalcTextSize(evalTextB.c_str()).x;
                    cellWidth = ImGui::GetColumnWidth();
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cellWidth - textWidth) * 0.5f);
                    
                    ImGui::PushStyleColor(ImGuiCol_Text, getEvalColor(evalB));
                    ImGui::Text("%s", evalTextB.c_str());
                    ImGui::PopStyleColor();
                }
            }
            
            ImGui::EndTable();
        }

        if (m_RequestMoveListScroll) {
            // Calculate exact row height based on current style
            float rowHeight = ImGui::GetFrameHeight();
            
            // Calculate which row contains the current move
            //int currentMove = currentMoveIndex - 1; // Convert to 0-based index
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
    ImGui::PopStyleColor(1); // Pop child background
    ImGui::PopStyleVar(2); // Pop child styling vars
    
 
}

void UIManager::NotifyGameLoadedFromDatabase(const FullGameData& game_data) {
    // Store the game header information for display
    m_CurrentDatabaseGame = game_data.header;
    GameHeader& header = m_CurrentDatabaseGame.value();
    
    
    char* whitename = (char*)(header.white_player_name.c_str());
    char* blackname = (char*)(header.black_player_name.c_str());

    
    strncpy(m_PendingGameSettings.m_LocalPlayerName, whitename, strlen(whitename) - 1);
    m_PendingGameSettings.m_LocalPlayerName[strlen(whitename) - 1] = '\0';
    strncpy(m_PendingGameSettings.m_LocalOpponentName, blackname, strlen(blackname) - 1);
    m_PendingGameSettings.m_LocalOpponentName[strlen(blackname) - 1] = '\0';
    std::cout << m_PendingGameSettings.m_LocalPlayerName<< " vs " << m_PendingGameSettings.m_LocalOpponentName << std::endl;
    
    m_GameStateManager->Reset();
    
    // Database move list setzen
    m_DatabaseMoveList = game_data.moves;
    
    m_GameStateManager->SetCurrentMoveIndex(-1);
    m_CurrentDatabaseMoveIndex = -1;

    if (m_EvaluationGraph) {
        m_EvaluationGraph->LoadGameEvaluations(game_data.moves);
    }
    // Populate the move list from database moves
    //m_GameStateManager->ClearMoveList();
    //std::vector<MoveDisplayData> moveList;
    
    /*
    for (const auto& move : game_data.moves) {
        moveList.push_back({move.move_db_id, move.san, move.eval_difference});
    }*/
    
    // Set the move list in GameStateManager
    m_DatabaseMoveList = game_data.moves;;
}

void UIManager::EndDatabaseReplay() {
    // Clear the current database game info when ending replay
    m_CurrentDatabaseGame.reset();
}
