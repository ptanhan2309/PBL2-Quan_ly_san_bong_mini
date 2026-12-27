#pragma once

#include <functional>
#include <imgui.h>

namespace Widgets {

// LÝ DO CHỌN: Giới hạn vùng thật, không dùng PushItemWidth để chia bố cục.
void BeginNoiDungHep(const char* id, float beRongToiDa);
void EndNoiDungHep();
void BeginCot(const char* id, float beRong);
void EndCot();

// Hai cột tự xuống hàng khi không đủ chiều rộng tối thiểu.
void HaiCot(const char* id, float minTrai, float minPhai, float rongPhai,
            const std::function<void()>& trai, const std::function<void()>& phai);

// Chỉ đặt cùng hàng nếu phần tử tiếp theo thực sự vừa vùng hiện tại.
bool CungHangNeuVua(float rong, float gap = -1.0f);
float RongVua(float requested);

// Cắt text UTF-8 theo vùng hiển thị, tooltip giữ toàn bộ nội dung.
void TextFit(const char* text, float width = 0.0f, float align = 0.0f);
void CanGiuaHang(float itemHeight, float rowHeight = 44.0f);

}  // namespace Widgets
