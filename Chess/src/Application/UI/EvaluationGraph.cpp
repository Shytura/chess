#include "EvaluationGraph.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <iomanip>

EvaluationGraph::EvaluationGraph() {
    m_EvaluationPoints.reserve(200); 
}

void EvaluationGraph::LoadGameEvaluations(const std::vector<MoveData>& moves) {
    m_EvaluationPoints.clear();
    
    if (moves.empty()) return;
    
    // KORRIGIERT: Startposition mit Halbzug 0
    EvaluationPoint start_point;
    start_point.move_number = 0;  // Halbzug 0 = Startposition
    start_point.evaluation = 0.0;
    start_point.move_san = "Start";
    start_point.white_move = true;
    m_EvaluationPoints.push_back(start_point);
    
    // Füge alle Halbzüge hinzu
    for (size_t i = 0; i < moves.size(); i++) {
        const auto& move = moves[i];
        
        EvaluationPoint point;
        point.move_number = static_cast<int>(i + 1); // Halbzug 1, 2, 3, 4, 5, 6...
        point.evaluation = move.eval_score_after_move;
        point.move_san = move.san;
        point.white_move = move.played_by_white;  // Direkt aus der Datenbank
        
        m_EvaluationPoints.push_back(point);
    }
    
    // Rest der Berechnung bleibt gleich...
}

void EvaluationGraph::SetSelectedMoveIndex(int index, bool trigger_callback) {
    m_SelectedMoveIndex = index;
    
    // Nur Callback auslösen wenn explizit gewünscht
    if (trigger_callback && m_MoveClickCallback) {
        m_MoveClickCallback(index);
    }
}

void EvaluationGraph::RenderGraph(const ImVec2& size) {
    if (m_EvaluationPoints.empty()) return;
    
    ImGui::BeginChild("##EvalGraph", size, true);
    
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImGui::GetContentRegionAvail();
    
    if (canvas_size.x < 100 || canvas_size.y < 100) {
        ImGui::EndChild();
        return;
    }
    
    draw_list->AddRectFilled(canvas_pos, 
        ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y), 
        IM_COL32(30, 30, 30, 255));
    
    DrawGridLines(draw_list, canvas_pos, canvas_size);
    DrawEvaluationLine(draw_list, canvas_pos, canvas_size);
    HandleMouseInteraction(canvas_pos, canvas_size);
    ImGui::InvisibleButton("##eval_graph_canvas", canvas_size);
    ImGui::EndChild();
}

float EvaluationGraph::NormalizeEvaluation(double eval) const {
    // Clamp mate values to ±10 for display
    if (std::abs(eval) >= 9500.0) {
        eval = eval > 0 ? 10.0 : -10.0;
    }
    
    eval = std::max(static_cast<double>(m_MinEval), std::min(static_cast<double>(m_MaxEval), eval));
    return (eval - m_MinEval) / (m_MaxEval - m_MinEval);
}

ImVec4 EvaluationGraph::GetEvaluationColor(double eval) const {
    if (std::abs(eval) >= 9500.0) {
        // Mate values - white/black
        return eval > 0 ? ImVec4(1.0f, 1.0f, 1.0f, 1.0f) : ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
    } else if (eval > 3.0) {
        // Large advantage for White - bright white
        return ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
    } else if (eval > 1.0) {
        // Small advantage for White - gray-white
        return ImVec4(0.8f, 0.8f, 0.8f, 1.0f);
    } else if (eval > -1.0) {
        // Equal - medium gray
        return ImVec4(0.6f, 0.6f, 0.6f, 1.0f);
    } else if (eval > -3.0) {
        // Small advantage for Black - dark gray
        return ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
    } else {
        // Large advantage for Black - almost black
        return ImVec4(0.2f, 0.2f, 0.2f, 1.0f);
    }
}

void EvaluationGraph::DrawGridLines(ImDrawList* draw_list, const ImVec2& canvas_pos, const ImVec2& canvas_size) const {
    const int h_lines = 10;
    for (int i = 0; i <= h_lines; i++) {
        float y = canvas_pos.y + (canvas_size.y * i / h_lines);
        float eval = m_MaxEval - (m_MaxEval - m_MinEval) * i / h_lines;
        
        ImU32 color;
        float thickness = 1.0f;
        if (std::abs(eval) < 0.1f) {
            // Highlight 0-line
            color = IM_COL32(150, 150, 150, 255);
            thickness = 2.0f;
        } else if (i == 0 || i == h_lines) {
            color = IM_COL32(100, 100, 100, 255);
        } else {
            color = IM_COL32(50, 50, 50, 255);
        }
        
        draw_list->AddLine(ImVec2(canvas_pos.x, y), ImVec2(canvas_pos.x + canvas_size.x, y), color, thickness);
        
        std::string label = FormatEvaluation(eval);
        ImU32 text_color = (std::abs(eval) < 0.1f) ? IM_COL32(255, 255, 255, 255) : IM_COL32(200, 200, 200, 255);
        draw_list->AddText(ImVec2(canvas_pos.x + 5, y - 8), text_color, label.c_str());
    }
    
    const int v_lines = std::min(10, static_cast<int>(m_EvaluationPoints.size() / 5));
    if (v_lines > 0) {
        for (int i = 0; i <= v_lines; i++) {
            float x = canvas_pos.x + (canvas_size.x * i / v_lines);
            draw_list->AddLine(ImVec2(x, canvas_pos.y), ImVec2(x, canvas_pos.y + canvas_size.y), IM_COL32(50, 50, 50, 255));
            
            if (i < v_lines) {
                int move_idx = (m_EvaluationPoints.size() - 1) * i / v_lines;
                if (move_idx < m_EvaluationPoints.size()) {
                    std::string label = std::to_string(m_EvaluationPoints[move_idx].move_number);

                    float label_y = canvas_pos.y + canvas_size.y - 35;
                    
                    ImVec2 text_size = ImGui::CalcTextSize(label.c_str());
                    draw_list->AddRectFilled(
                        ImVec2(x - 2, label_y - 2), 
                        ImVec2(x + text_size.x + 2, label_y + text_size.y + 2), 
                        IM_COL32(30, 30, 30, 200)
                    );
                    
                    draw_list->AddText(ImVec2(x + 2, label_y), IM_COL32(200, 200, 200, 255), label.c_str());
                }
            }
        }
    }
}

ImVec4 EvaluationGraph::GetFillColor(double eval) const {
    if (eval > 0.0) {
        return ImVec4(1.0f, 1.0f, 1.0f, 0.6f);
    } else if (eval < 0.0) {
        return ImVec4(0.0f, 0.0f, 0.0f, 0.6f);
    } else {
        // transparent
        return ImVec4(0.5f, 0.5f, 0.5f, 0.05f);
    }
}

void EvaluationGraph::DrawEvaluationLine(ImDrawList* draw_list, const ImVec2& canvas_pos, const ImVec2& canvas_size) const {
    if (m_EvaluationPoints.size() < 2) return;
    
    float zero_line_y = canvas_pos.y + canvas_size.y * (1.0f - NormalizeEvaluation(0.0));

    std::vector<ImVec2> fill_points;
    fill_points.reserve(m_EvaluationPoints.size() * 2);
    
    for (size_t i = 0; i < m_EvaluationPoints.size(); i++) {
        float x = canvas_pos.x + (canvas_size.x * i / (m_EvaluationPoints.size() - 1));
        float y = canvas_pos.y + canvas_size.y * (1.0f - NormalizeEvaluation(m_EvaluationPoints[i].evaluation));
        fill_points.push_back(ImVec2(x, y));
    }

    for (size_t i = 1; i < m_EvaluationPoints.size(); i++) {
        float x1 = canvas_pos.x + (canvas_size.x * (i - 1) / (m_EvaluationPoints.size() - 1));
        float y1 = canvas_pos.y + canvas_size.y * (1.0f - NormalizeEvaluation(m_EvaluationPoints[i - 1].evaluation));
        
        float x2 = canvas_pos.x + (canvas_size.x * i / (m_EvaluationPoints.size() - 1));
        float y2 = canvas_pos.y + canvas_size.y * (1.0f - NormalizeEvaluation(m_EvaluationPoints[i].evaluation));
        
        // Fill color based on average evaluation
        double avg_eval = (m_EvaluationPoints[i - 1].evaluation + m_EvaluationPoints[i].evaluation) / 2.0;
        ImVec4 fill_color = GetFillColor(avg_eval);
        
        ImVec2 quad_points[4] = {
            ImVec2(x1, zero_line_y),
            ImVec2(x1, y1),
            ImVec2(x2, y2),
            ImVec2(x2, zero_line_y)
        };
        
        draw_list->AddConvexPolyFilled(quad_points, 4, ImGui::ColorConvertFloat4ToU32(fill_color));
    }
    
    // Draw evaluation line and move points
    for (size_t i = 1; i < m_EvaluationPoints.size(); i++) {
        float x1 = canvas_pos.x + (canvas_size.x * (i - 1) / (m_EvaluationPoints.size() - 1));
        float y1 = canvas_pos.y + canvas_size.y * (1.0f - NormalizeEvaluation(m_EvaluationPoints[i - 1].evaluation));
        
        float x2 = canvas_pos.x + (canvas_size.x * i / (m_EvaluationPoints.size() - 1));
        float y2 = canvas_pos.y + canvas_size.y * (1.0f - NormalizeEvaluation(m_EvaluationPoints[i].evaluation));
        
        ImVec4 color = GetEvaluationColor(m_EvaluationPoints[i].evaluation);
        draw_list->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), ImGui::ColorConvertFloat4ToU32(color), 2.0f);
        
        ImU32 point_color = m_EvaluationPoints[i].white_move ? IM_COL32(255, 255, 255, 255) : IM_COL32(50, 50, 50, 255);
        
        if (i == m_SelectedMoveIndex) {
            // Selected move - large yellow circle
            draw_list->AddCircleFilled(ImVec2(x2, y2), 8.0f, IM_COL32(255, 255, 0, 255));
            draw_list->AddCircle(ImVec2(x2, y2), 8.0f, IM_COL32(255, 255, 255, 255), 0, 2.0f);
        } else if (i == m_HoveredMoveIndex) {
            // Hovered move - medium orange circle
            draw_list->AddCircleFilled(ImVec2(x2, y2), 6.0f, IM_COL32(255, 165, 0, 255));
        } else {
            // Normal move
            draw_list->AddCircleFilled(ImVec2(x2, y2), 3.0f, point_color);
            draw_list->AddCircle(ImVec2(x2, y2), 3.0f, IM_COL32(100, 100, 100, 255));
        }
    }
}

void EvaluationGraph::HandleMouseInteraction(const ImVec2& canvas_pos, const ImVec2& canvas_size) {
    if (m_EvaluationPoints.empty()) return;
    
    ImVec2 mouse_pos = ImGui::GetMousePos();
    bool mouse_in_canvas = mouse_pos.x >= canvas_pos.x && mouse_pos.x <= canvas_pos.x + canvas_size.x &&
                          mouse_pos.y >= canvas_pos.y && mouse_pos.y <= canvas_pos.y + canvas_size.y;
    
    if (mouse_in_canvas) {
        float relative_x = (mouse_pos.x - canvas_pos.x) / canvas_size.x;
        int closest_index = static_cast<int>(relative_x * (m_EvaluationPoints.size() - 1) + 0.5f);
        closest_index = std::max(0, std::min(static_cast<int>(m_EvaluationPoints.size() - 1), closest_index));
        
        m_HoveredMoveIndex = closest_index;
        
        if (closest_index < m_EvaluationPoints.size()) {
            const auto& point = m_EvaluationPoints[closest_index];
            
            if (closest_index == 0) {
                ImGui::SetTooltip("Start position\nEvaluation: %s", 
                    FormatEvaluation(point.evaluation).c_str());
            } else {
                // KORRIGIERT: Zeige Halbzug-Information
                int full_move = (closest_index + 1) / 2;  // Halbzug 1,2 -> Zug 1; Halbzug 3,4 -> Zug 2
                std::string color = point.white_move ? "White" : "Black";
                
                ImGui::SetTooltip("Move %d%s: %s\nEvaluation: %s", 
                    full_move,
                    point.white_move ? "" : "...",  // 1. e4 vs 1...e5
                    point.move_san.c_str(),
                    FormatEvaluation(point.evaluation).c_str());
            }
        }
        
        if (ImGui::IsMouseClicked(0) && m_MoveClickCallback) {
            m_SelectedMoveIndex = closest_index;
            m_MoveClickCallback(closest_index);
        }
    } else {
        m_HoveredMoveIndex = -1;
    }
}

std::string EvaluationGraph::FormatEvaluation(double eval) const {
    if (std::abs(eval) >= 9500.0) {
        int mate_in = static_cast<int>(10000.0 - std::abs(eval));
        return eval > 0 ? ("M" + std::to_string(mate_in)) : ("-M" + std::to_string(mate_in));
    } else {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(1);
        if (eval >= 0) oss << "+";
        oss << eval;
        return oss.str();
    }
}

void EvaluationGraph::Clear() {
    m_EvaluationPoints.clear();
    m_HoveredMoveIndex = -1;
    m_SelectedMoveIndex = -1;
}
