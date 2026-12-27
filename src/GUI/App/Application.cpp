#include "GUI/App/Application.h"

#include <filesystem>
#include <iostream>
#include <memory>

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

#include "GUI/App/Facade.h"
#include "GUI/App/RuntimeEnvironment.h"
#include "GUI/App/ScreenManager.h"
#include "GUI/Screens/Auth/AuthScreen.h"
#include "GUI/Theme/Fonts.h"
#include "GUI/Theme/Theme.h"
#include "GUI/Widgets/Toast.h"

#if __has_include(<stb_image.h>)
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define HAS_STB_IMAGE 1
#else
#define HAS_STB_IMAGE 0
#endif

namespace {

namespace Runtime = GUI::App::Runtime;

void glfwErrorCallback(int error, const char* description) {
    Runtime::log("ERROR", u8"Lỗi GLFW " + std::to_string(error) + ": " + (description ? description : ""));
}

void setWindowIcon(GLFWwindow* window) {
#if HAS_STB_IMAGE
    std::error_code ec;
    if (!std::filesystem::is_regular_file("assets/icon.png", ec)) {
        Runtime::log("WARN", u8"Không có assets/icon.png; dùng icon mặc định của hệ điều hành.");
        return;
    }

    GLFWimage icon{};
    int channels = 0;
    icon.pixels = stbi_load("assets/icon.png", &icon.width, &icon.height, &channels, 4);
    if (icon.pixels == nullptr) {
        Runtime::log("WARN", u8"Không thể đọc assets/icon.png; dùng icon mặc định.");
        return;
    }
    glfwSetWindowIcon(window, 1, &icon);
    stbi_image_free(icon.pixels);
#else
    (void)window;
#endif
}

}  // namespace

Application::Application() = default;

Application::~Application() {
    shutdown();
}

bool Application::init() {
    glfwSetErrorCallback(glfwErrorCallback);
    if (glfwInit() == GLFW_FALSE) {
        Runtime::fatal(u8"Không thể khởi tạo GLFW.");
        return false;
    }
    glfwReady_ = true;

#if defined(__APPLE__)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    window_ = glfwCreateWindow(1320, 800, u8"Quản lý sân bóng mini", nullptr, nullptr);
    if (window_ == nullptr) {
        Runtime::fatal(u8"Không thể tạo cửa sổ GLFW.");
        return false;
    }

    // LÝ DO CHỌN: Giới hạn kích thước tối thiểu để bố cục màn hình không bị chồng lấn khi resize.
    glfwSetWindowSizeLimits(window_, 1024, 680, GLFW_DONT_CARE, GLFW_DONT_CARE);

    setWindowIcon(window_);
    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1); // VSync

    // Khởi tạo Dear ImGui context và thiết lập backend GLFW + OpenGL3
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    imguiReady_ = true;
    Widgets::SetErrorLogHandler([](const std::string& message) { Runtime::log("ERROR", message); });
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::GetIO().IniFilename = nullptr;

    // Áp dụng bảng màu và kiểu dáng sân bóng mini toàn cục
    GUI::Theme::apply();

    glfwBackendReady_ = ImGui_ImplGlfw_InitForOpenGL(window_, true);
    glBackendReady_ = glfwBackendReady_ && ImGui_ImplOpenGL3_Init("#version 130");
    if (!glBackendReady_) {
        Runtime::fatal(u8"Không thể khởi tạo backend ImGui/OpenGL.");
        return false;
    }

    // Font đã có dự phòng; thông báo/log khi phải dùng font mặc định.
    const auto fonts = GUI::Theme::loadFonts();
    if (fonts.regular && fonts.heading == fonts.regular) {
        Runtime::log("WARN", u8"Đang dùng font dự phòng; một số glyph tiếng Việt có thể thiếu.");
        Widgets::ToastCanhBao(u8"Đang dùng font chữ dự phòng.");
    }

    // Không mở màn hình nghiệp vụ, không lưu đè cache nếu nạp dữ liệu thất bại.
    const auto loaded = GUI::App::Facade::getInstance().loadData();
    if (!loaded.ok) {
        Runtime::fatal(loaded.loi);
        return false;
    }

    // Mặc định nạp màn hình xác thực.
    GUI::App::ScreenManager::getInstance().replace(
        std::make_unique<GUI::Screens::Auth::AuthScreen>());

    initialized_ = true;
    return true;
}

void Application::warnLegacyData() {
    Runtime::log("WARN", u8"Phát hiện build/data; không sử dụng hoặc xóa thư mục này.");
    Widgets::ToastCanhBao(u8"Phát hiện build/data cũ. Ứng dụng chỉ dùng data ở thư mục gốc. Hãy sao lưu và đối chiếu trước khi xóa.");
}

bool Application::run() {
    if (!initialized_) {
        return false;
    }

    try {
        while (glfwWindowShouldClose(window_) == GLFW_FALSE) {
            glfwPollEvents();
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            // Render màn hình hiện tại thông qua ScreenManager toàn cục
            GUI::App::ScreenManager::getInstance().renderCurrentScreen();

            // Render hàng đợi thông báo Toast trên cùng
            Widgets::RenderToasts();

            ImGui::Render();
            int displayWidth = 0;
            int displayHeight = 0;
            glfwGetFramebufferSize(window_, &displayWidth, &displayHeight);
            glViewport(0, 0, displayWidth, displayHeight);

            // LÝ DO CHỌN: Màu nền tổng thể chuẩn #F3F6F8 dịu mắt, hòa quyện với LightBg
            glClearColor(0.953f, 0.965f, 0.973f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            glfwSwapBuffers(window_);
        }
        // LÝ DO CHỌN: Chỉ lưu một lần khi thoát bình thường, không lưu cache sau lỗi.
        const auto saved = GUI::App::Facade::getInstance().saveData();
        if (!saved.ok) {
            Runtime::fatal(saved.loi);
            return false;
        }
        return true;
    } catch (const std::exception& e) {
        Runtime::fatal(u8"Lỗi ngoài dự kiến trong ứng dụng: " + std::string(e.what()));
    } catch (...) {
        Runtime::fatal(u8"Lỗi ngoài dự kiến trong ứng dụng.");
    }
    return false;
}

void Application::shutdown() {
    // Dọn đúng phần đã khởi tạo, kể cả khi init thất bại nửa chừng.
    Widgets::SetErrorLogHandler({});
    if (glBackendReady_) ImGui_ImplOpenGL3_Shutdown();
    if (glfwBackendReady_) ImGui_ImplGlfw_Shutdown();
    if (imguiReady_) ImGui::DestroyContext();
    if (window_) glfwDestroyWindow(window_);
    if (glfwReady_) glfwTerminate();
    window_ = nullptr;
    glfwReady_ = imguiReady_ = glfwBackendReady_ = glBackendReady_ = initialized_ = false;
}
