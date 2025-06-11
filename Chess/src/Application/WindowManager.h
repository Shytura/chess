#pragma once
#include <string>
#include <functional>
#include <unistd.h>
#include <cstdint>



struct GLFWwindow;


class Application; // Forward declaration

class WindowManager {
public:
    

    WindowManager() = delete;
    WindowManager(uint32_t width, uint32_t height, const std::string& title);
    ~WindowManager();
    
    GLFWwindow* GetGLFWWindow() const { return m_Window; }
    bool ShouldClose() const;
    void SwapBuffers();
    void PollEvents();
    
    //void SetResizeCallback(std::function<void(int, int)> callback);
    
    using MouseButtonCallback = std::function<void(int button, int action)>;
    using KeyCallback = std::function<void(int key, int scancode, int action, int mods)>;
    void SetMouseButtonCallback(MouseButtonCallback callback);
    void SetKeyCallback(KeyCallback callback);

    struct WindowProps {
        uint32_t Width, Height;
        std::string Name;
    };
    
    const WindowProps& GetProperties() const { return m_Properties; }

    void CopyToClipboard(const std::string& text);
    
private:
    GLFWwindow* m_Window = nullptr;
    WindowProps m_Properties;
    MouseButtonCallback m_MouseButtonCallback;
    KeyCallback m_KeyCallback;

};