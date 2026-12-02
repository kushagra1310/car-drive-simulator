#pragma once

struct GLFWwindow;

// Owns the window, the GL context and the Dear ImGui context, and runs the
// main loop. Construction throws std::runtime_error if initialisation fails.
class App
{
public:
    App();
    ~App();

    App(const App &) = delete;
    App &operator=(const App &) = delete;

    void run();

private:
    GLFWwindow *m_window = nullptr;
    bool m_imguiReady = false;
};
