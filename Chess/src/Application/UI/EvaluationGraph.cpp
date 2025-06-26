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
    
    
    m_EvaluationPoints.push_back({0, true, 0.0, "Start"});
    
    for (const auto& move : moves) {
        EvaluationPoint point;
        point.move_number = move.move_number_in_game;
        point.white_move = move.played_by_white;
        point.evaluation = move.eval_score_after_move;
        point.move_san = move.san;
        
        m_EvaluationPoints.push_back(point);
    }

    if (!m_EvaluationPoints.empty()) {
        auto [min_it, max_it] = std::minmax_element(
            m_EvaluationPoints.begin(), 
            m_EvaluationPoints.end(),
            [](const EvaluationPoint& a, const EvaluationPoint& b) {

                double eval_a = (std::abs(a.evaluation) >= 9500.0) ? 
                    (a.evaluation > 0 ? 10.0 : -10.0) : a.evaluation;
                double eval_b = (std::abs(b.evaluation) >= 9500.0) ? 
                    (b.evaluation > 0 ? 10.0 : -10.0) : b.evaluation;
                return eval_a < eval_b;
            }
        );
        
        double min_eval = min_it->evaluation;
        double max_eval = max_it->evaluation;
        
        // Matt-Werte auf +-10 begrenzen 
        min_eval = (std::abs(min_eval) >= 9500.0) ? 
            (min_eval > 0 ? 10.0 : -10.0) : min_eval;
        max_eval = (std::abs(max_eval) >= 9500.0) ? 
            (max_eval > 0 ? 10.0 : -10.0) : max_eval;
        
        double max_abs_eval = std::max(std::abs(min_eval), std::abs(max_eval));
        
        // Mindestbereich von ±2.0 sicherstellen
        max_abs_eval = std::max(2.0, max_abs_eval + 1.0); 
        
        // Auf ±15 begrenzen für extreme Spiele
        max_abs_eval = std::min(15.0, max_abs_eval);
        
        m_MinEval = -static_cast<float>(max_abs_eval);
        m_MaxEval = static_cast<float>(max_abs_eval);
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
    
    // Hintergrund zeichnen
    draw_list->AddRectFilled(canvas_pos, 
        ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y), 
        IM_COL32(30, 30, 30, 255));
    
    // Gitterlinien und Achsen zeichnen
    DrawGridLines(draw_list, canvas_pos, canvas_size);
    
    // Evaluationslinie zeichnen
    DrawEvaluationLine(draw_list, canvas_pos, canvas_size);
    
    // Mausinteraktion behandeln
    HandleMouseInteraction(canvas_pos, canvas_size);
    
    // Unsichtbares Item für Mausinteraktion
    ImGui::InvisibleButton("##eval_graph_canvas", canvas_size);
    
    ImGui::EndChild();
}

float EvaluationGraph::NormalizeEvaluation(double eval) const {
    // Matt-Werte auf ±10 begrenzen für die Darstellung
    if (std::abs(eval) >= 9500.0) {
        eval = eval > 0 ? 10.0 : -10.0;
    }
    
    // Auf den sichtbaren Bereich normalisieren
    eval = std::max(static_cast<double>(m_MinEval), std::min(static_cast<double>(m_MaxEval), eval));
    
    return (eval - m_MinEval) / (m_MaxEval - m_MinEval);
}

ImVec4 EvaluationGraph::GetEvaluationColor(double eval) const {
    if (std::abs(eval) >= 9500.0) {
        // Matt-Werte - Weiß/Schwarz
        return eval > 0 ? ImVec4(1.0f, 1.0f, 1.0f, 1.0f) : ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
    } else if (eval > 3.0) {
        // Großer Vorteil für Weiß - helles Weiß
        return ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
    } else if (eval > 1.0) {
        // Kleiner Vorteil für Weiß - Grau-Weiß
        return ImVec4(0.8f, 0.8f, 0.8f, 1.0f);
    } else if (eval > -1.0) {
        // Ausgeglichen - mittleres Grau
        return ImVec4(0.6f, 0.6f, 0.6f, 1.0f);
    } else if (eval > -3.0) {
        // Kleiner Vorteil für Schwarz - dunkles Grau
        return ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
    } else {
        // Großer Vorteil für Schwarz - fast Schwarz
        return ImVec4(0.2f, 0.2f, 0.2f, 1.0f);
    }
}

void EvaluationGraph::DrawGridLines(ImDrawList* draw_list, const ImVec2& canvas_pos, const ImVec2& canvas_size) const {
    // Horizontale Gitterlinien (Evaluation)
    const int h_lines = 10;
    for (int i = 0; i <= h_lines; i++) {
        float y = canvas_pos.y + (canvas_size.y * i / h_lines);
        float eval = m_MaxEval - (m_MaxEval - m_MinEval) * i / h_lines;
        
        // GEÄNDERT: 0-Linie hervorheben
        ImU32 color;
        float thickness = 1.0f;
        if (std::abs(eval) < 0.1f) { // 0-Linie (mit kleiner Toleranz)
            color = IM_COL32(150, 150, 150, 255); // Heller für 0-Linie
            thickness = 2.0f; // Dicker für 0-Linie
        } else if (i == 0 || i == h_lines) { // Rand-Linien
            color = IM_COL32(100, 100, 100, 255);
        } else { // Normale Gitterlinien
            color = IM_COL32(50, 50, 50, 255);
        }
        
        draw_list->AddLine(ImVec2(canvas_pos.x, y), ImVec2(canvas_pos.x + canvas_size.x, y), color, thickness);
        
        // Eval-Labels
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
        
        // Bestimme Füllfarbe basierend auf der durchschnittlichen Evaluation
        double avg_eval = (m_EvaluationPoints[i - 1].evaluation + m_EvaluationPoints[i].evaluation) / 2.0;
        ImVec4 fill_color = GetFillColor(avg_eval);
        
        ImVec2 quad_points[4] = {
            ImVec2(x1, zero_line_y),  // Punkt 1 auf 0-Linie
            ImVec2(x1, y1),           // Punkt 1 auf Graph
            ImVec2(x2, y2),           // Punkt 2 auf Graph
            ImVec2(x2, zero_line_y)   // Punkt 2 auf 0-Linie
        };
        
        draw_list->AddConvexPolyFilled(quad_points, 4, ImGui::ColorConvertFloat4ToU32(fill_color));
    }
    
    // Evaluationslinie darüber zeichnen (wie vorher)
    for (size_t i = 1; i < m_EvaluationPoints.size(); i++) {
        float x1 = canvas_pos.x + (canvas_size.x * (i - 1) / (m_EvaluationPoints.size() - 1));
        float y1 = canvas_pos.y + canvas_size.y * (1.0f - NormalizeEvaluation(m_EvaluationPoints[i - 1].evaluation));
        
        float x2 = canvas_pos.x + (canvas_size.x * i / (m_EvaluationPoints.size() - 1));
        float y2 = canvas_pos.y + canvas_size.y * (1.0f - NormalizeEvaluation(m_EvaluationPoints[i].evaluation));
        
        ImVec4 color = GetEvaluationColor(m_EvaluationPoints[i].evaluation);
        draw_list->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), ImGui::ColorConvertFloat4ToU32(color), 2.0f);
        
        // Punkte für Züge zeichnen (wie vorher)
        ImU32 point_color = m_EvaluationPoints[i].white_move ? IM_COL32(255, 255, 255, 255) : IM_COL32(50, 50, 50, 255);
        if (i == m_HoveredMoveIndex || i == m_SelectedMoveIndex) {
            draw_list->AddCircleFilled(ImVec2(x2, y2), 6.0f, IM_COL32(255, 255, 0, 255));
        } else {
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
        // Nächsten Punkt finden
        float relative_x = (mouse_pos.x - canvas_pos.x) / canvas_size.x;
        int closest_index = static_cast<int>(relative_x * (m_EvaluationPoints.size() - 1) + 0.5f);
        closest_index = std::max(0, std::min(static_cast<int>(m_EvaluationPoints.size() - 1), closest_index));
        
        m_HoveredMoveIndex = closest_index;
        
        // Tooltip anzeigen
        if (closest_index < m_EvaluationPoints.size()) {
            const auto& point = m_EvaluationPoints[closest_index];
            ImGui::SetTooltip("Move %d: %s\nEvaluation: %s", 
                point.move_number, 
                point.move_san.c_str(),
                FormatEvaluation(point.evaluation).c_str());
        }
        
        // Klick-Behandlung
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