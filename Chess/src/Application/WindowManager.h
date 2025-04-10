#pragma once
#include <string>
#include <functional>

struct GLFWwindow;

class WindowManager {
public:
    WindowManager(uint32_t width, uint32_t height, const std::string& title);
    ~WindowManager();
    
    GLFWwindow* GetGLFWWindow() const { return m_Window; }
    bool ShouldClose() const;
    void SwapBuffers();
    void PollEvents();
    
    void SetResizeCallback(std::function<void(int, int)> callback);
    
    struct WindowProps {
        uint32_t Width, Height;
        std::string Name;
    };
    
    const WindowProps& GetProperties() const { return m_Properties; }
    
private:
    GLFWwindow* m_Window = nullptr;
    WindowProps m_Properties;
};