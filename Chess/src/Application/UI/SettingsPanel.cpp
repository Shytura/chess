#include "../UIManager.h"

#include <imgui.h>

#include <glm/gtc/type_ptr.hpp>


static glm::vec4 HexToColour(uint32_t colour) {
    static constexpr float normalise = 1.0f / 255.0f;
    uint8_t r = (colour & 0xff000000) >> 24;
    uint8_t g = (colour & 0x00ff0000) >> 16;
    uint8_t b = (colour & 0x0000ff00) >> 8;
    uint8_t a = (colour & 0x000000ff);
    return glm::vec4{ r, g, b, a } * normalise;
}

void UIManager::RenderSettingsPanel(bool* show) {
    if (!*show)
        return;

    // Modern window styling
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20.0f, 20.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.08f, 0.08f, 0.10f, 0.95f));

    ImGuiColorEditFlags colourEditFlags = ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar;

    ImGui::Begin("⚙️ Settings", show, ImGuiWindowFlags_AlwaysAutoResize);

    // Header section
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 0.70f, 0.95f, 1.00f));
    ImGui::TextUnformatted("Appearance & Themes");
    ImGui::PopStyleColor();
    ImGui::Separator();
    ImGui::Spacing();

    static int currentTheme = 0;
    static const char* themes[] = { "🌙 Dark", "☀️ Light", "🎨 Classic" };

    // Theme selection with modern styling
    ImGui::Text("Interface Theme:");
    ImGui::SameLine(150);
    ImGui::SetNextItemWidth(200);
    if (ImGui::Combo("##Theme", &currentTheme, themes, sizeof(themes) / sizeof(const char*))) {
        switch (currentTheme) {
            case 0: ImGui::StyleColorsDark(); break;
            case 1: ImGui::StyleColorsLight(); break;
            case 2: ImGui::StyleColorsClassic(); break;
        }
        // Reapply our custom styling after theme change
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 12.0f;
        style.FrameRounding = 8.0f;
        style.GrabRounding = 6.0f;
        style.PopupRounding = 10.0f;
        style.ScrollbarRounding = 8.0f;
        style.TabRounding = 6.0f;
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Board colors section
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 0.70f, 0.95f, 1.00f));
    ImGui::TextUnformatted("Board Appearance");
    ImGui::PopStyleColor();
    ImGui::Spacing();

    if (ImGui::BeginTable("ColorsTable", 2, ImGuiTableFlags_SizingFixedSame | ImGuiTableFlags_PadOuterX)) {
        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, 180.0f);
        ImGui::TableSetupColumn("Color", ImGuiTableColumnFlags_WidthFixed, 80.0f);

        // Modern color picker rows
        auto RenderColorRow = [&](const char* label, const char* icon, glm::vec4& color) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%s %s", icon, label);
            ImGui::TableNextColumn();
            ImGui::ColorEdit4(("##" + std::string(label)).c_str(), glm::value_ptr(color), colourEditFlags);
        };

        RenderColorRow("Background", "🎨", m_BackgroundColour);
        RenderColorRow("Dark Squares", "⬛", m_DarkSquareColour);
        RenderColorRow("Light Squares", "⬜", m_LightSquareColour);
        RenderColorRow("Legal Moves", "🎯", m_LegalMoveColour);
        RenderColorRow("King in Check", "👑", m_KingCheckColour);

        ImGui::EndTable();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Action buttons with modern styling
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.60f, 0.20f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.70f, 0.25f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.30f, 0.80f, 0.30f, 1.00f));
    
    if (ImGui::Button("✅ Apply Settings", ImVec2(140, 35))) {
        // Apply settings logic here
    }
    
    ImGui::PopStyleColor(3);
    
    ImGui::SameLine();
    
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.60f, 0.20f, 0.20f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.70f, 0.25f, 0.25f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.80f, 0.30f, 0.30f, 1.00f));
    
    if (ImGui::Button("🔄 Reset", ImVec2(80, 35))) {
        // Reset to defaults
        m_DarkSquareColour = HexToColour(0x532A00FF);
        m_LightSquareColour = HexToColour(0xFFB160FF);
        m_LegalMoveColour = { 1.0f, 0.0f, 1.0f, 0.5f };
        m_BackgroundColour = { 0.06f, 0.06f, 0.08f, 1.0f };
        m_KingCheckColour = { 1.0f, 0.0f, 0.0f, 0.5f };
    }
    
    ImGui::PopStyleColor(3);

    ImGui::End();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
}




/*
void Application::RenderSettingsPanel(bool* show) {
    if (!*show)
        return;

    ImGuiColorEditFlags colourEditFlags = ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar;

    ImGui::Begin("Settings", show);

    static int currentTheme;
    static const char* themes[] = { "Dark", "Light" };

    if (ImGui::BeginTable("ColoursTable", 2, ImGuiTableFlags_SizingFixedSame)) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Theme");
        ImGui::TableNextColumn();
        if (ImGui::Combo("##Theme", &currentTheme, themes, sizeof(themes) / sizeof(const char*))) {
            if (currentTheme == 0)
                ImGui::StyleColorsDark();
            else
                ImGui::StyleColorsLight();
        }

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Background colour");
        ImGui::TableNextColumn();
        ImGui::ColorEdit4("##Background colour", glm::value_ptr(m_BackgroundColour), colourEditFlags);

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Dark square colour");
        ImGui::TableNextColumn();
        ImGui::ColorEdit4("##Dark square colour", glm::value_ptr(m_DarkSquareColour), colourEditFlags);

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Light square colour");
        ImGui::TableNextColumn();
        ImGui::ColorEdit4("##Light square colour", glm::value_ptr(m_LightSquareColour), colourEditFlags);

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Legal move colour");
        ImGui::TableNextColumn();
        ImGui::ColorEdit4("##Legal move colour", glm::value_ptr(m_LegalMoveColour), colourEditFlags);

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("King check colour");
        ImGui::TableNextColumn();
        ImGui::ColorEdit4("##King check colour", glm::value_ptr(m_KingCheckColour), colourEditFlags);

        ImGui::EndTable();
    }
    ImGui::End();
}*/
