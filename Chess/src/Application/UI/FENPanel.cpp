
#include "../UIManager.h"

void UIManager::RenderFENPanel(bool *show){
    ImGui::Begin("FEN", &s_ShowFENWindow); // Pushes window to stack 

    // Input field for FEN string. If Enter is pressed, update the board with the new FEN string.
    std::string fen = m_GameStateManager->GetCurrentFEN();
    if (ImGui::InputText("##FEN", fen.data(), fen.size(), ImGuiInputTextFlags_EnterReturnsTrue))
        m_GameStateManager->SetCurrentFEN(fen);

    // Wenn der "Copy FEN to clipboard"-Button in der ImGui-Benutzeroberfläche gedrückt wird setz den Inhalt der Zwischenablage auf den FEN-String des Schachbretts
    if (ImGui::Button("Copy FEN to clipboard"))
        m_WindowManager->CopyToClipboard(fen);

    // Überprüft, ob der "Reset board"-Button in der ImGui-Benutzeroberfläche gedrückt wurde.
    // Wenn der Button gedrückt wird:
    // 1. Setzt das Schachbrett zurück, indem die Reset-Methode von m_Board aufgerufen wird.
    // 2. Setzt die FEN-String-Darstellung des Schachbretts auf die Startposition zurück.
    // 3. Wenn eine Schach-Engine läuft, wird deren Position ebenfalls auf die Startposition gesetzt.
    if (ImGui::Button("Reset board")) {
        m_GameStateManager->Reset();
    }

    ImGui::End(); //Pops window from stack*/
}
