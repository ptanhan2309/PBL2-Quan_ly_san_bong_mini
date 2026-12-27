#pragma once
#include <imgui.h>
#include <functional>
#include <string>
namespace Widgets {
struct FieldPhotoTexture { ImTextureID id=0; int w=0,h=0; };
inline std::function<FieldPhotoTexture(const std::string&)> fieldPhotoLoader;
inline std::function<std::string()> fieldPhotoPicker;
inline void FieldPhoto(const std::string& path) {
    auto t=fieldPhotoLoader && !path.empty()?fieldPhotoLoader(path):FieldPhotoTexture{};
    if(t.id && t.w>0 && t.h>0){
        float w=ImGui::GetContentRegionAvail().x;
        if(w>420)w=420;
        float h=w*static_cast<float>(t.h)/t.w;
        if(h>230){w*=230/h;h=230;}
        ImGui::Image(t.id,ImVec2(w,h));
    }else{
        auto p=ImGui::GetCursorScreenPos();
        float w=ImGui::GetContentRegionAvail().x;if(w>420)w=420;
        auto* dl=ImGui::GetWindowDrawList();
        dl->AddRectFilled(p,ImVec2(p.x+w,p.y+92),IM_COL32(28,100,62,255),6);
        dl->AddRect(ImVec2(p.x+9,p.y+9),ImVec2(p.x+w-9,p.y+83),IM_COL32(210,238,220,255),3);
        dl->AddLine(ImVec2(p.x+w/2,p.y+9),ImVec2(p.x+w/2,p.y+83),IM_COL32(210,238,220,255),1);
        dl->AddCircle(ImVec2(p.x+w/2,p.y+46),14,IM_COL32(210,238,220,255));
        ImGui::Dummy(ImVec2(w,92));ImGui::TextDisabled(u8"Ảnh minh họa sân");
    }
}
}
