#pragma once
#include <vector>
#include <imgui.h>
#include <string>
#include <functional>
#include "Database/database.h"

struct EvaluationPoint {
    int move_number;
    bool white_move;
    double evaluation;
    std::string move_san;
};

class EvaluationGraph {
public:
    EvaluationGraph();
    
    void LoadGameEvaluations(const std::vector<MoveData>& moves);
    void RenderGraph(const ImVec2& size);
    void Clear();
    
    void SetMoveClickCallback(std::function<void(int)> callback) { 
        m_MoveClickCallback = callback; 
    }
    void SetSelectedMoveIndex(int index) { 
        m_SelectedMoveIndex = index; 
    }
    
    int GetSelectedMoveIndex() const { 
        return m_SelectedMoveIndex; 
    }
    
private:
    std::vector<EvaluationPoint> m_EvaluationPoints;
    std::function<void(int)> m_MoveClickCallback;
    
    int m_HoveredMoveIndex = -1;
    int m_SelectedMoveIndex = -1;
    

    float m_MinEval = -10.0f;
    float m_MaxEval = 10.0f;
    
    // Hilfsfunktionen
    float NormalizeEvaluation(double eval) const;
    ImVec4 GetEvaluationColor(double eval) const;
    void DrawGridLines(ImDrawList* draw_list, const ImVec2& canvas_pos, const ImVec2& canvas_size) const;
    void DrawEvaluationLine(ImDrawList* draw_list, const ImVec2& canvas_pos, const ImVec2& canvas_size) const;
    void HandleMouseInteraction(const ImVec2& canvas_pos, const ImVec2& canvas_size);
    std::string FormatEvaluation(double eval) const;
    ImVec4 GetFillColor(double eval) const;
};