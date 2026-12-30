#include "ui/showcase_overlay.h"

#include <imgui.h>

#include "showcase/showcase.h"
#include "ui/viewport_target.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <format>
#include <string>
#include <string_view>
#include <vector>

namespace
{

constexpr ImVec4 white{1.0f, 1.0f, 1.0f, 1.0f};
constexpr ImVec4 dimmed{1.0f, 1.0f, 1.0f, 0.7f};
constexpr ImVec4 highlight{0.77f, 0.71f, 0.31f, 1.0f};
constexpr ImVec4 darkText{0.1f, 0.1f, 0.08f, 1.0f};
constexpr ImVec4 plate{0.05f, 0.06f, 0.05f, 0.65f};

ImU32 withOpacity(ImVec4 color, float opacity)
{
    color.w *= opacity;
    return ImGui::GetColorU32(color);
}

ImVec2 textSize(const char* text, float size)
{
    return ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
}

void drawText(ImDrawList& drawList, ImVec2 position, float size, ImVec4 color, float opacity, const char* text)
{
    const float shadowOffset = std::max(1.0f, size * 0.05f);
    drawList.AddText(nullptr, size, {position.x + shadowOffset, position.y + shadowOffset},
                     withOpacity({0.0f, 0.0f, 0.0f, 0.75f}, opacity), text);
    drawList.AddText(nullptr, size, position, withOpacity(color, opacity), text);
}

void drawTitleCard(ImDrawList& drawList, const ShowcaseFrame& frame, ImVec2 display, float scale)
{
    const float titleSize = 120.0f * scale;
    const float descriptionSize = 34.0f * scale;
    const ImVec2 title = textSize(frame.shot.title, titleSize);
    const ImVec2 description = textSize(frame.shot.description, descriptionSize);
    const float top = display.y * 0.5f - title.y * 0.7f;
    drawText(drawList, {(display.x - title.x) * 0.5f, top}, titleSize, white, frame.captionOpacity, frame.shot.title);
    drawText(drawList, {(display.x - description.x) * 0.5f, top + title.y}, descriptionSize, highlight,
             frame.captionOpacity, frame.shot.description);
}

// One chip per distinct step label, with the current one filled in.
void drawStepChips(ImDrawList& drawList, const ShowcaseFrame& frame, ImVec2 position, float scale)
{
    const float size = 26.0f * scale;
    const ImVec2 padding{18.0f * scale, 9.0f * scale};

    std::vector<std::string_view> drawn;
    for (const ShowcaseStep& step : frame.shot.steps)
    {
        const std::string_view label{step.label};
        if (std::ranges::contains(drawn, label))
            continue;
        drawn.push_back(label);

        const bool active = label == frame.activeLabel;
        const ImVec2 text = textSize(step.label, size);
        const ImVec2 end{position.x + text.x + 2.0f * padding.x, position.y + text.y + 2.0f * padding.y};
        drawList.AddRectFilled(position, end, withOpacity(active ? highlight : plate, frame.captionOpacity),
                               6.0f * scale);
        drawList.AddText(nullptr, size, {position.x + padding.x, position.y + padding.y},
                         withOpacity(active ? darkText : dimmed, frame.captionOpacity), step.label);
        position.x = end.x + 10.0f * scale;
    }
}

void drawCaption(ImDrawList& drawList, const ShowcaseFrame& frame, ImVec2 display, float scale)
{
    const float left = 70.0f * scale;
    const float bottom = display.y - 70.0f * scale;
    const float chipsTop = bottom - 46.0f * scale;
    const float descriptionTop = (frame.shot.steps.empty() ? bottom : chipsTop - 20.0f * scale) - 30.0f * scale;
    const float titleTop = descriptionTop - 66.0f * scale;

    const ImU32 clear = withOpacity({0.0f, 0.0f, 0.0f, 0.0f}, 1.0f);
    const ImU32 shade = withOpacity({0.0f, 0.0f, 0.0f, 0.7f}, frame.captionOpacity);
    drawList.AddRectFilledMultiColor({0.0f, titleTop - 120.0f * scale}, display, clear, clear, shade, shade);

    drawText(drawList, {left, titleTop}, 54.0f * scale, white, frame.captionOpacity, frame.shot.title);
    drawText(drawList, {left, descriptionTop}, 25.0f * scale, white, frame.captionOpacity, frame.shot.description);
    drawStepChips(drawList, frame, {left, chipsTop}, scale);
}

void drawMagnifier(ImDrawList& drawList, const ViewportTarget& viewport, glm::vec2 center, float opacity,
                   ImVec2 display, float scale)
{
    constexpr float zoom = 8.0f;
    const float size = 520.0f * scale;
    const float sourceSize = size / zoom;

    const ImVec2 sourceMin{std::floor(center.x * display.x - sourceSize * 0.5f),
                           std::floor(center.y * display.y - sourceSize * 0.5f)};
    const ImVec2 sourceMax{sourceMin.x + sourceSize, sourceMin.y + sourceSize};
    const ImVec2 insetMin{display.x - size - 70.0f * scale, display.y - size - 70.0f * scale};
    const ImVec2 insetMax{insetMin.x + size, insetMin.y + size};
    const ImU32 border = withOpacity(highlight, opacity);

    drawList.AddRect(sourceMin, sourceMax, border, 0.0f, 0, 2.0f * scale);
    drawList.AddLine({sourceMin.x, sourceMax.y}, {insetMin.x, insetMax.y}, border, 1.5f * scale);
    drawList.AddLine({sourceMax.x, sourceMin.y}, {insetMax.x, insetMin.y}, border, 1.5f * scale);

    const ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
    drawList.AddCallback(platform.DrawCallback_SetSamplerNearest, nullptr);
    drawList.AddImage(viewport.texture(), insetMin, insetMax, {sourceMin.x / display.x, sourceMin.y / display.y},
                      {sourceMax.x / display.x, sourceMax.y / display.y}, withOpacity(white, opacity));
    drawList.AddCallback(platform.DrawCallback_SetSamplerLinear, nullptr);
    drawList.AddRect(insetMin, insetMax, border, 0.0f, 0, 3.0f * scale);
}

} // namespace

void drawShowcaseOverlay(const ShowcaseFrame& frame, const ViewportTarget& viewport, uint32_t visibleDraws,
                         size_t totalDraws)
{
    ImGui::SetMouseCursor(ImGuiMouseCursor_None);

    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float scale = display.y / 1080.0f;
    ImDrawList& drawList = *ImGui::GetBackgroundDrawList();
    drawList.AddImage(viewport.texture(), {0.0f, 0.0f}, display);

    if (frame.shot.titleCard)
        drawTitleCard(drawList, frame, display, scale);
    else
        drawCaption(drawList, frame, display, scale);
    if (frame.shot.magnifierCenter)
        drawMagnifier(drawList, viewport, *frame.shot.magnifierCenter, frame.captionOpacity, display, scale);

    if (frame.shot.showDrawCounts)
    {
        const std::string counts = std::format("{} / {} draws", visibleDraws, totalDraws);
        const float size = 40.0f * scale;
        const float width = textSize(counts.c_str(), size).x;
        drawText(drawList, {display.x - width - 70.0f * scale, display.y - 115.0f * scale}, size, highlight,
                 frame.captionOpacity, counts.c_str());
    }

    drawList.AddRectFilled({0.0f, 0.0f}, display, withOpacity({0.0f, 0.0f, 0.0f, 1.0f}, frame.blackOpacity));
}
