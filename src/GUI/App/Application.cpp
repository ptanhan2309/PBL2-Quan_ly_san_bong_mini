#include "GUI/App/Application.h"
#include <algorithm>

#include <filesystem>
#include <fstream>
#include <unordered_map>
#include <vector>
#include "GUI/Widgets/FieldPhoto.h"
#include <iostream>
#include <memory>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#endif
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

// LÝ DO CHỌN: cache texture theo đường dẫn bất biến; chỉ đọc ảnh lần đầu hiển thị.
std::unordered_map<std::string,Widgets::FieldPhotoTexture> photos;
Widgets::FieldPhotoTexture loadPhoto(const std::string& path){
    auto it=photos.find(path);if(it!=photos.end())return it->second;
    Widgets::FieldPhotoTexture result;
#if HAS_STB_IMAGE
    std::error_code ec;
    const auto file=std::filesystem::u8path(path);
    auto size=std::filesystem::file_size(file,ec);
    if(!ec&&size>0&&size<=10*1024*1024){
        std::ifstream in(file,std::ios::binary);
        std::vector<unsigned char> bytes(static_cast<size_t>(size));
        if(in.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(size))){
            int w=0,h=0,c=0;
            if(stbi_info_from_memory(bytes.data(),static_cast<int>(size),&w,&h,&c)&&w>0&&h>0&&w<=4096&&h<=4096){
                auto* pixels=stbi_load_from_memory(bytes.data(),static_cast<int>(size),&w,&h,&c,4);
                if(pixels){
                    GLuint tex=0,previous=0;GLint binding=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&binding);previous=static_cast<GLuint>(binding);
                    glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
                    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
                    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
                    glBindTexture(GL_TEXTURE_2D,previous);
                    stbi_image_free(pixels);result={static_cast<ImTextureID>(tex),w,h};
                }
            }
        }
    }
#endif
    if(!result.id)Runtime::log("WARN",u8"Không thể đọc ảnh sân; dùng minh họa dự phòng.");
    photos[path]=result;return result;
}
#ifdef _WIN32
std::string pickPhoto(){
    wchar_t file[4096]={};
    OPENFILENAMEW ofn{};ofn.lStructSize=sizeof(ofn);ofn.lpstrFile=file;ofn.nMaxFile=4096;
    ofn.lpstrFilter=L"Anh PNG/JPEG\0*.png;*.jpg;*.jpeg\0\0";ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    if(GetOpenFileNameW(&ofn))return std::filesystem::path(file).u8string();
    return {};
}
#endif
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

    // Giữ cửa sổ trong vùng làm việc của màn hình; GLFW theo dõi DPI màn hình.
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);
    int workX=0, workY=0, workWidth=1320, workHeight=800;
    if (auto* monitor=glfwGetPrimaryMonitor())
        glfwGetMonitorWorkarea(monitor, &workX, &workY, &workWidth, &workHeight);
    if (workWidth <= 0 || workHeight <= 0) { workWidth=1320; workHeight=800; }
    window_ = glfwCreateWindow(std::min(1320, workWidth), std::min(800, workHeight),
                              u8"Quản lý sân bóng mini", nullptr, nullptr);
    if (window_ == nullptr) {
        Runtime::fatal(u8"Không thể tạo cửa sổ GLFW.");
        return false;
    }

    // LÝ DO CHỌN: Giới hạn kích thước tối thiểu để bố cục màn hình không bị chồng lấn khi resize.
    glfwSetWindowSizeLimits(window_, std::min(1024, workWidth), std::min(680, workHeight), GLFW_DONT_CARE, GLFW_DONT_CARE);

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

    Widgets::fieldPhotoLoader=loadPhoto;
#ifdef _WIN32
    Widgets::fieldPhotoPicker=pickPhoto;
#endif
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
    Widgets::fieldPhotoLoader={};Widgets::fieldPhotoPicker={};
    for(const auto& entry:photos)if(entry.second.id){GLuint id=static_cast<GLuint>(entry.second.id);glDeleteTextures(1,&id);}
    photos.clear();
    if (glBackendReady_) ImGui_ImplOpenGL3_Shutdown();
    if (glfwBackendReady_) ImGui_ImplGlfw_Shutdown();
    if (imguiReady_) ImGui::DestroyContext();
    if (window_) glfwDestroyWindow(window_);
    if (glfwReady_) glfwTerminate();
    window_ = nullptr;
    glfwReady_ = imguiReady_ = glfwBackendReady_ = glBackendReady_ = initialized_ = false;
}
