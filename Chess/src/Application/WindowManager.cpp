#include <glad/glad.h>
#include "WindowManager.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include "Graphics/Renderer.h"
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Application.h"



WindowManager::WindowManager(uint32_t width, uint32_t height, const std::string& title) 
    : m_Properties{width, height, title} {
 

    // GLFW initialisieren
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return;
    }
    
    /*glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);*/
    
    m_Window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if (!m_Window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return;
    }
    
    glfwMakeContextCurrent(m_Window);
    glfwSwapInterval(1); // V-Sync aktivieren
    
    // GLAD laden
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return;
    }
    
    // GLFW Callbacks einrichten
    glfwSetWindowUserPointer(m_Window, this); 
    
    glfwSetWindowSizeCallback(m_Window, [](GLFWwindow* window, int width, int height) {
        WindowManager* manager = static_cast<WindowManager*>(glfwGetWindowUserPointer(window));
        manager->m_Properties.Width = width;
        manager->m_Properties.Height = height;
        //glViewport(0, 0, width, height);
        Renderer::UpdateProjectionMatrix(
            glm::ortho(0.0f, (float)width, 0.0f, (float)height)
        );
        // Callback aufrufen, falls gesetzt
        /*if (manager->m_ResizeCallback) {
            manager->m_ResizeCallback(width, height);
        }*/
    });

    glfwSetKeyCallback(m_Window, [](GLFWwindow* window, int key, int scancode, int action, int mods)
    {   
        WindowManager* manager = static_cast<WindowManager*>(glfwGetWindowUserPointer(window));
        if(manager->m_KeyCallback) {
            // Call the callback, passing the key, scancode, action, and mods
            manager->m_KeyCallback(key, scancode, action, mods);
        }
    });

    glfwSetMouseButtonCallback(m_Window, [](GLFWwindow* window, int button, int action, int mods)
    {
        
        WindowManager* manager = static_cast<WindowManager*>(glfwGetWindowUserPointer(window));
        if (manager->m_MouseButtonCallback) {
            // Call the callback, passing the button and action
            manager->m_MouseButtonCallback(button, action);
        }
    });
    glfwSetWindowCloseCallback(m_Window, [](GLFWwindow* window)
    {
        Application::Get().m_Running = false;
    });

 


}

WindowManager::~WindowManager() {
    if (m_Window) {
        glfwDestroyWindow(m_Window);
    }
    glfwTerminate();
}

void WindowManager::SetMouseButtonCallback(WindowManager::MouseButtonCallback callback) {
    m_MouseButtonCallback = callback;
}

void WindowManager::SetKeyCallback(WindowManager::KeyCallback callback) {
    m_KeyCallback = callback;
}

bool WindowManager::ShouldClose() const {
    return glfwWindowShouldClose(m_Window);
}

void WindowManager::SwapBuffers() {
    glfwSwapBuffers(m_Window);
}

void WindowManager::PollEvents() {
    glfwPollEvents();
}

void WindowManager::CopyToClipboard(const std::string& text) {
    glfwSetClipboardString(m_Window, text.c_str());
}

void WindowManager::SetFullscreen(bool fullscreen) {
    if(!m_Window) {
        std::cerr << "Window not initialized!" << std::endl;
        return;
    }
    if (fullscreen) {
        glfwGetWindowPos(m_Window, &m_WindowedPosX, &m_WindowedPosY);
        glfwGetWindowSize(m_Window, &m_WindowedWidth, &m_WindowedHeight);
        // Get the primary monitor
        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        glfwSetWindowMonitor(m_Window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
    } else {
        // Restore windowed mode
        glfwSetWindowMonitor(m_Window, nullptr, m_WindowedPosX, m_WindowedPosY, m_WindowedWidth, m_WindowedHeight, 0);
    }
}