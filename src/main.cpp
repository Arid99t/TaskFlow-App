#include "app.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <GLFW/glfw3.h>
#include <cstdio>
#include <cstdlib>

// ── Custom style ────────────────────────────────────────────────────────────

static void setup_style() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* c         = style.Colors;

    // Window / backgrounds
    c[ImGuiCol_WindowBg]        = {0.09f, 0.09f, 0.12f, 1.00f};
    c[ImGuiCol_ChildBg]         = {0.11f, 0.11f, 0.14f, 1.00f};
    c[ImGuiCol_PopupBg]         = {0.12f, 0.12f, 0.16f, 0.96f};

    // Borders
    c[ImGuiCol_Border]          = {0.22f, 0.22f, 0.28f, 1.00f};
    c[ImGuiCol_BorderShadow]    = {0.00f, 0.00f, 0.00f, 0.00f};

    // Frame (inputs, sliders)
    c[ImGuiCol_FrameBg]         = {0.15f, 0.15f, 0.20f, 1.00f};
    c[ImGuiCol_FrameBgHovered]  = {0.20f, 0.20f, 0.26f, 1.00f};
    c[ImGuiCol_FrameBgActive]   = {0.25f, 0.25f, 0.32f, 1.00f};

    // Title bar
    c[ImGuiCol_TitleBg]         = {0.08f, 0.08f, 0.11f, 1.00f};
    c[ImGuiCol_TitleBgActive]   = {0.12f, 0.12f, 0.17f, 1.00f};
    c[ImGuiCol_TitleBgCollapsed]= {0.06f, 0.06f, 0.09f, 0.60f};

    // Menu bar
    c[ImGuiCol_MenuBarBg]       = {0.12f, 0.12f, 0.16f, 1.00f};

    // Scrollbar
    c[ImGuiCol_ScrollbarBg]     = {0.10f, 0.10f, 0.13f, 1.00f};
    c[ImGuiCol_ScrollbarGrab]   = {0.25f, 0.25f, 0.32f, 1.00f};
    c[ImGuiCol_ScrollbarGrabHovered] = {0.30f, 0.30f, 0.38f, 1.00f};
    c[ImGuiCol_ScrollbarGrabActive]  = {0.35f, 0.35f, 0.44f, 1.00f};

    // Checkmark
    c[ImGuiCol_CheckMark]       = {0.35f, 0.75f, 1.0f, 1.0f};

    // Slider
    c[ImGuiCol_SliderGrab]      = {0.35f, 0.70f, 1.0f, 0.80f};
    c[ImGuiCol_SliderGrabActive]= {0.40f, 0.75f, 1.0f, 1.00f};

    // Buttons
    c[ImGuiCol_Button]          = {0.18f, 0.38f, 0.62f, 1.00f};
    c[ImGuiCol_ButtonHovered]   = {0.22f, 0.45f, 0.72f, 1.00f};
    c[ImGuiCol_ButtonActive]    = {0.16f, 0.35f, 0.58f, 1.00f};

    // Header (collapsing headers, selectable)
    c[ImGuiCol_Header]          = {0.18f, 0.38f, 0.62f, 0.50f};
    c[ImGuiCol_HeaderHovered]   = {0.22f, 0.45f, 0.72f, 0.60f};
    c[ImGuiCol_HeaderActive]    = {0.18f, 0.38f, 0.62f, 0.80f};

    // Separator
    c[ImGuiCol_Separator]       = {0.22f, 0.22f, 0.28f, 1.00f};

    // Resize grip
    c[ImGuiCol_ResizeGrip]          = {0.22f, 0.45f, 0.72f, 0.30f};
    c[ImGuiCol_ResizeGripHovered]   = {0.22f, 0.45f, 0.72f, 0.60f};
    c[ImGuiCol_ResizeGripActive]    = {0.22f, 0.45f, 0.72f, 0.90f};

    // Tab
    c[ImGuiCol_Tab]                 = {0.14f, 0.14f, 0.19f, 1.00f};
    c[ImGuiCol_TabHovered]          = {0.22f, 0.45f, 0.72f, 0.80f};

    // Table
    c[ImGuiCol_TableHeaderBg]   = {0.14f, 0.14f, 0.19f, 1.00f};
    c[ImGuiCol_TableBorderStrong]= {0.22f, 0.22f, 0.28f, 1.00f};
    c[ImGuiCol_TableBorderLight] = {0.18f, 0.18f, 0.24f, 1.00f};
    c[ImGuiCol_TableRowBg]      = {0.00f, 0.00f, 0.00f, 0.00f};
    c[ImGuiCol_TableRowBgAlt]   = {0.08f, 0.08f, 0.10f, 0.40f};

    // Progress bar
    c[ImGuiCol_PlotHistogram]   = {0.35f, 0.70f, 1.0f, 0.90f};

    // Text
    c[ImGuiCol_Text]            = {0.90f, 0.90f, 0.93f, 1.00f};
    c[ImGuiCol_TextDisabled]    = {0.45f, 0.45f, 0.50f, 1.00f};

    // Rounding & padding
    style.WindowRounding    = 8.0f;
    style.ChildRounding     = 6.0f;
    style.FrameRounding     = 5.0f;
    style.PopupRounding     = 6.0f;
    style.ScrollbarRounding = 6.0f;
    style.GrabRounding      = 4.0f;
    style.TabRounding       = 5.0f;
    style.FramePadding      = {8, 5};
    style.ItemSpacing       = {8, 6};
    style.WindowPadding     = {12, 12};
    style.ScrollbarSize     = 12.0f;
}

// ── Load a nice font (system font with fallback) ────────────────────────────

struct Fonts {
    ImFont* normal = nullptr;
    ImFont* large  = nullptr;
};

static Fonts load_fonts() {
    ImGuiIO& io = ImGui::GetIO();
    Fonts f;

    // Try platform system fonts, fallback to default
#ifdef _WIN32
    f.normal = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 18.0f);
    f.large  = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeuib.ttf", 64.0f);
    if (!f.large)
        f.large = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 64.0f);
#elif __APPLE__
    f.normal = io.Fonts->AddFontFromFileTTF(
        "/System/Library/Fonts/Supplemental/Arial.ttf", 18.0f);
    f.large = io.Fonts->AddFontFromFileTTF(
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf", 64.0f);
    if (!f.large)
        f.large = io.Fonts->AddFontFromFileTTF(
            "/System/Library/Fonts/Supplemental/Arial.ttf", 64.0f);
#endif

    if (!f.normal) {
        ImFontConfig cfg;
        cfg.SizePixels = 18.0f;
        f.normal = io.Fonts->AddFontDefault(&cfg);
    }
    if (!f.large) {
        ImFontConfig cfg;
        cfg.SizePixels = 64.0f;
        f.large = io.Fonts->AddFontDefault(&cfg);
    }

    io.Fonts->Build();
    return f;
}

// ── GLFW error callback ─────────────────────────────────────────────────────

static void glfw_error_callback(int error, const char* description) {
    std::fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

// ── Entry point ─────────────────────────────────────────────────────────────

int main(int /*argc*/, char* /*argv*/[]) {
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit()) return 1;

    // GL context hints
#ifdef __APPLE__
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    const char* glsl_version = "#version 150";
#else
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    const char* glsl_version = "#version 130";
#endif

    GLFWwindow* window = glfwCreateWindow(1024, 700, "TaskFlow", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // vsync

    // ImGui setup
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr; // don't save layout to .ini

    setup_style();
    Fonts fonts = load_fonts();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    // App
    App app;
    app.init(window, fonts.large);

    // Main loop
    double last_time = glfwGetTime();

    while (!glfwWindowShouldClose(window) && !app.should_close()) {
        // Wait with timeout so timer keeps updating even when idle
        glfwWaitEventsTimeout(0.1);

        double now = glfwGetTime();
        double dt  = now - last_time;
        last_time  = now;

        // Update app logic (timer, etc.)
        app.update(dt);

        // Start new ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        app.render();

        // Rendering
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.07f, 0.07f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
