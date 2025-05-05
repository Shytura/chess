#include <imgui.h>
#include "../UIManager.h"
#include "../Application.h"


void UIManager::RenderHomeMenu(){
    ImGuiWindowFlags menu_flags =
        ImGuiWindowFlags_NoDecoration | // Hide title bar, borders, resize grip
        ImGuiWindowFlags_NoMove |       // Prevent user moving the window
        ImGuiWindowFlags_NoResize |     // Prevent user resizing the window
        ImGuiWindowFlags_NoScrollbar |  // Hide scrollbar
        ImGuiWindowFlags_NoSavedSettings; // Don't save window position/size in .ini file

    // Get the size and position of the main viewport (usually the application window)
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);

    // Begin the main menu window.
    // The 'nullptr' second argument means we don't provide a boolean to close the window.
    if (ImGui::Begin("##MainMenuWindow", nullptr, menu_flags)) // Using "##" makes the ID hidden in debug tools
    {
        // Get the current window size for centering calculations
        ImVec2 window_size = ImGui::GetWindowSize();

        // --- Space for Logo (Top Center) ---
        // Define the desired size for the logo area.
        float logo_width = 500.0f;  // Adjust as needed for your logo
        float logo_height = 250.0f; // Adjust as needed for your logo

        // Calculate the horizontal position to center the logo area.
        // (Window width - logo width) / 2
        float logo_pos_x = (window_size.x - logo_width) * 0.5f;

        // Set the cursor position for the logo area. We keep the current Y.
        ImGui::SetCursorPos(ImVec2(logo_pos_x, ImGui::GetCursorPosY()));

        // Use a Dummy element to reserve the space.
        // In a real application, you would use ImGui::Image() here to draw your logo texture.
        ImGui::Dummy(ImVec2(logo_width, logo_height));

        // Add some vertical space below the logo area before the buttons.
        ImGui::Spacing(); // Adds a standard vertical space
        ImGui::Spacing(); // Add another for more separation
        ImGui::Spacing();

        // --- Buttons (Centered Horizontally) ---
        // Define a consistent width and height for all buttons for easier centering.
        float button_width = 250.0f; // Adjust as needed
        float button_height = 60.0f;  // Adjust as needed

        // Calculate the horizontal position for the buttons.
        // (Window width - button width) / 2
        float button_pos_x = (window_size.x - button_width) * 0.5f;

        // Vertical spacing between buttons.
        float button_spacing_y = 15.0f; // Adjust as needed

        // Helper lambda/function to draw a button centered horizontally
        auto DrawCenteredButton = [&](const char* label, ImVec2 size) -> bool {
            // Set the cursor position for this button
            ImGui::SetCursorPosX(button_pos_x);
            // Draw the button and return true if it was clicked
            return ImGui::Button(label, size);
        };

        // --- Button 1 ---
        if (DrawCenteredButton("Start Game", ImVec2(button_width, button_height)))
        {
            // --- Action for "Start Game" Button ---
            // Put the code that runs when "Start Game" is clicked here.
            // Examples:
            // - Load game state and switch to gameplay screen.
            // - Signal the main application loop to change state.
            // printf("DEBUG: Start Game button pressed!\n"); // Example action
            // bool g_StartGame = true; // Example flag to set in your app state
            // ... Your game start logic here ...
        }

        // Add spacing after the button
        ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Use Dummy for precise vertical space

        // --- Button 2 ---
        if (DrawCenteredButton("Options", ImVec2(button_width, button_height)))
        {
            // --- Action for "Options" Button ---
            // Put the code that runs when "Options" is clicked here.
            // Examples:
            // - Open an options menu overlay window.
            // - Switch to an options screen state.
            // printf("DEBUG: Options button pressed!\n"); // Example action
            // bool g_ShowOptions = true; // Example flag
            // ... Your options logic here ...
        }

        // Add spacing after the button
        ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

        // --- Button 3 ---
        if (DrawCenteredButton("Credits", ImVec2(button_width, button_height)))
        {
            // --- Action for "Credits" Button ---
            // Put the code that runs when "Credits" is clicked here.
            // Examples:
            // - Show a credits screen or window.
            // - Load and display credits text.
            // printf("DEBUG: Credits button pressed!\n"); // Example action
            // bool g_ShowCredits = true; // Example flag
            // ... Your credits logic here ...
        }

        // Add spacing after the button
        ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

        // --- Button 4 ---
        if (DrawCenteredButton("Exit", ImVec2(button_width, button_height)))
        {
            // --- Action for "Exit" Button ---
            // Put the code that runs when "Exit" is clicked here.
            // Examples:
            // - Signal the application's main loop to terminate.
            // - Perform save operations before exiting.
            // printf("DEBUG: Exit button pressed!\n"); // Example action
            // bool g_ShouldExit = true; // Example flag to set in your app state
            // ... Your exit logic here ...
            Application &application = Application::Get();
            application.m_Running = false;
            
        }

        // --- End of Buttons ---

        ImGui::End(); // End the main menu window
    }
}