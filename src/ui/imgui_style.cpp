#include "ui/imgui_style.h"

#include <cstdint>

namespace
{

constexpr ImVec4 rgb(uint32_t hex, float alpha = 1.0f)
{
    return {static_cast<float>((hex >> 16) & 0xFF) / 255.0f, static_cast<float>((hex >> 8) & 0xFF) / 255.0f,
            static_cast<float>(hex & 0xFF) / 255.0f, alpha};
}

} // namespace

void applyNuklearDarkGrayStyle(ImGuiStyle& style)
{
    ImVec4* colors = style.Colors;

    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;

    style.WindowRounding = 2.0f;
    style.ChildRounding = 2.0f;
    style.FrameRounding = 2.0f;
    style.PopupRounding = 2.0f;
    style.GrabRounding = 2.0f;

    colors[ImGuiCol_Text]                      = ImVec4(0.69f, 0.69f, 0.69f, 1.00f);
    colors[ImGuiCol_TextDisabled]              = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
    colors[ImGuiCol_WindowBg]                  = ImVec4(0.18f, 0.18f, 0.18f, 1.00f);
    colors[ImGuiCol_ChildBg]                   = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_PopupBg]                   = ImVec4(0.18f, 0.18f, 0.18f, 1.00f);
    colors[ImGuiCol_Border]                    = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
    colors[ImGuiCol_BorderShadow]              = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg]                   = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
    colors[ImGuiCol_FrameBgHovered]            = ImVec4(0.29f, 0.29f, 0.29f, 1.00f);
    colors[ImGuiCol_FrameBgActive]             = ImVec4(0.39f, 0.39f, 0.39f, 1.00f);
    colors[ImGuiCol_TitleBg]                   = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
    colors[ImGuiCol_TitleBgActive]             = ImVec4(0.18f, 0.18f, 0.18f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed]          = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
    colors[ImGuiCol_MenuBarBg]                 = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
    colors[ImGuiCol_ScrollbarBg]               = ImVec4(0.18f, 0.18f, 0.18f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab]             = ImVec4(0.31f, 0.31f, 0.31f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered]      = ImVec4(0.41f, 0.41f, 0.41f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive]       = ImVec4(0.51f, 0.51f, 0.51f, 1.00f);
    colors[ImGuiCol_CheckMark]                 = ImVec4(0.69f, 0.69f, 0.69f, 1.00f);
    colors[ImGuiCol_CheckboxSelectedBg]        = ImVec4(0.15f, 0.15f, 0.15f, 0.50f);
    colors[ImGuiCol_SliderGrab]                = ImVec4(0.40f, 0.40f, 0.40f, 1.00f);
    colors[ImGuiCol_SliderGrabActive]          = ImVec4(0.59f, 0.59f, 0.59f, 1.00f);
    colors[ImGuiCol_Button]                    = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
    colors[ImGuiCol_ButtonHovered]             = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
    colors[ImGuiCol_ButtonActive]              = ImVec4(0.12f, 0.12f, 0.12f, 1.00f);
    colors[ImGuiCol_Header]                    = ImVec4(0.18f, 0.18f, 0.18f, 0.00f);
    colors[ImGuiCol_HeaderHovered]             = ImVec4(0.22f, 0.22f, 0.22f, 0.78f);
    colors[ImGuiCol_HeaderActive]              = ImVec4(0.29f, 0.29f, 0.29f, 0.78f);
    colors[ImGuiCol_Separator]                 = ImVec4(0.29f, 0.29f, 0.29f, 0.50f);
    colors[ImGuiCol_SeparatorHovered]          = ImVec4(0.49f, 0.49f, 0.49f, 0.78f);
    colors[ImGuiCol_SeparatorActive]           = ImVec4(0.69f, 0.69f, 0.69f, 1.00f);
    colors[ImGuiCol_ResizeGrip]                = ImVec4(0.29f, 0.29f, 0.29f, 1.00f);
    colors[ImGuiCol_ResizeGripHovered]         = ImVec4(0.49f, 0.49f, 0.49f, 1.00f);
    colors[ImGuiCol_ResizeGripActive]          = ImVec4(0.69f, 0.69f, 0.69f, 1.00f);
    colors[ImGuiCol_InputTextCursor]           = ImVec4(0.78f, 0.78f, 0.78f, 1.00f);
    colors[ImGuiCol_TabHovered]                = ImVec4(0.49f, 0.49f, 0.49f, 0.80f);
    colors[ImGuiCol_Tab]                       = ImVec4(0.29f, 0.29f, 0.29f, 1.00f);
    colors[ImGuiCol_TabSelected]               = ImVec4(0.39f, 0.39f, 0.39f, 1.00f);
    colors[ImGuiCol_TabSelectedOverline]       = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
    colors[ImGuiCol_TabDimmed]                 = ImVec4(0.29f, 0.29f, 0.29f, 0.78f);
    colors[ImGuiCol_TabDimmedSelected]         = ImVec4(0.39f, 0.39f, 0.39f, 0.78f);
    colors[ImGuiCol_TabDimmedSelectedOverline] = ImVec4(0.50f, 0.50f, 0.50f, 0.00f);
    colors[ImGuiCol_DockingPreview]            = ImVec4(0.69f, 0.69f, 0.69f, 0.78f);
    colors[ImGuiCol_DockingEmptyBg]            = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
    colors[ImGuiCol_PlotLines]                 = ImVec4(0.61f, 0.61f, 0.61f, 1.00f);
    colors[ImGuiCol_PlotLinesHovered]          = ImVec4(1.00f, 0.43f, 0.35f, 1.00f);
    colors[ImGuiCol_PlotHistogram]             = ImVec4(0.90f, 0.70f, 0.00f, 1.00f);
    colors[ImGuiCol_PlotHistogramHovered]      = ImVec4(1.00f, 0.60f, 0.00f, 1.00f);
    colors[ImGuiCol_TableHeaderBg]             = ImVec4(0.19f, 0.19f, 0.20f, 1.00f);
    colors[ImGuiCol_TableBorderStrong]         = ImVec4(0.29f, 0.29f, 0.29f, 1.00f);
    colors[ImGuiCol_TableBorderLight]          = ImVec4(0.29f, 0.29f, 0.29f, 0.50f);
    colors[ImGuiCol_TableRowBg]                = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_TableRowBgAlt]             = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
    colors[ImGuiCol_TextLink]                  = ImVec4(0.29f, 0.50f, 1.00f, 1.00f);
    colors[ImGuiCol_TextSelectedBg]            = ImVec4(0.26f, 0.59f, 0.98f, 0.35f);
    colors[ImGuiCol_TreeLines]                 = ImVec4(0.43f, 0.43f, 0.50f, 0.50f);
    colors[ImGuiCol_DragDropTarget]            = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);
    colors[ImGuiCol_DragDropTargetBg]          = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_UnsavedMarker]             = ImVec4(0.69f, 0.69f, 0.69f, 1.00f);
    colors[ImGuiCol_NavCursor]                 = ImVec4(0.98f, 0.98f, 0.98f, 1.00f);
    colors[ImGuiCol_NavWindowingHighlight]     = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
    colors[ImGuiCol_NavWindowingDimBg]         = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
    colors[ImGuiCol_ModalWindowDimBg]          = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);
}

// Classic Steam style by metasprite, from ImThemes.
void applyClassicSteamStyle(ImGuiStyle& style)
{
    style.Alpha = 1.0f;
    style.DisabledAlpha = 0.6f;
    style.WindowPadding = ImVec2(8.0f, 8.0f);
    style.WindowRounding = 0.0f;
    style.WindowBorderSize = 1.0f;
    style.WindowMinSize = ImVec2(32.0f, 32.0f);
    style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
    style.WindowMenuButtonPosition = ImGuiDir_Left;
    style.ChildRounding = 0.0f;
    style.ChildBorderSize = 1.0f;
    style.PopupRounding = 0.0f;
    style.PopupBorderSize = 1.0f;
    style.FramePadding = ImVec2(4.0f, 3.0f);
    style.FrameRounding = 0.0f;
    style.FrameBorderSize = 1.0f;
    style.ItemSpacing = ImVec2(8.0f, 4.0f);
    style.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
    style.CellPadding = ImVec2(4.0f, 2.0f);
    style.IndentSpacing = 21.0f;
    style.ColumnsMinSpacing = 6.0f;
    style.ScrollbarSize = 14.0f;
    style.ScrollbarRounding = 0.0f;
    style.GrabMinSize = 10.0f;
    style.GrabRounding = 0.0f;
    style.TabRounding = 0.0f;
    style.TabBorderSize = 0.0f;
    style.TabCloseButtonMinWidthUnselected = 0.0f;
    style.ColorButtonPosition = ImGuiDir_Right;
    style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
    style.SelectableTextAlign = ImVec2(0.0f, 0.0f);

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text]                      = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    colors[ImGuiCol_TextDisabled]              = ImVec4(0.49803922f, 0.49803922f, 0.49803922f, 1.0f);
    colors[ImGuiCol_WindowBg]                  = ImVec4(0.28627452f, 0.3372549f, 0.25882354f, 1.0f);
    colors[ImGuiCol_ChildBg]                   = ImVec4(0.28627452f, 0.3372549f, 0.25882354f, 1.0f);
    colors[ImGuiCol_PopupBg]                   = ImVec4(0.23921569f, 0.26666668f, 0.2f, 1.0f);
    colors[ImGuiCol_Border]                    = ImVec4(0.5372549f, 0.5686275f, 0.50980395f, 0.5f);
    colors[ImGuiCol_BorderShadow]              = ImVec4(0.13725491f, 0.15686275f, 0.10980392f, 0.52f);
    colors[ImGuiCol_FrameBg]                   = ImVec4(0.23921569f, 0.26666668f, 0.2f, 1.0f);
    colors[ImGuiCol_FrameBgHovered]            = ImVec4(0.26666668f, 0.29803923f, 0.22745098f, 1.0f);
    colors[ImGuiCol_FrameBgActive]             = ImVec4(0.29803923f, 0.3372549f, 0.25882354f, 1.0f);
    colors[ImGuiCol_TitleBg]                   = ImVec4(0.23921569f, 0.26666668f, 0.2f, 1.0f);
    colors[ImGuiCol_TitleBgActive]             = ImVec4(0.28627452f, 0.3372549f, 0.25882354f, 1.0f);
    colors[ImGuiCol_TitleBgCollapsed]          = ImVec4(0.0f, 0.0f, 0.0f, 0.51f);
    colors[ImGuiCol_MenuBarBg]                 = ImVec4(0.23921569f, 0.26666668f, 0.2f, 1.0f);
    colors[ImGuiCol_ScrollbarBg]               = ImVec4(0.34901962f, 0.41960785f, 0.30980393f, 1.0f);
    colors[ImGuiCol_ScrollbarGrab]             = ImVec4(0.2784314f, 0.31764707f, 0.23921569f, 1.0f);
    colors[ImGuiCol_ScrollbarGrabHovered]      = ImVec4(0.24705882f, 0.29803923f, 0.21960784f, 1.0f);
    colors[ImGuiCol_ScrollbarGrabActive]       = ImVec4(0.22745098f, 0.26666668f, 0.20784314f, 1.0f);
    colors[ImGuiCol_CheckMark]                 = ImVec4(0.5882353f, 0.5372549f, 0.1764706f, 1.0f);
    colors[ImGuiCol_SliderGrab]                = ImVec4(0.34901962f, 0.41960785f, 0.30980393f, 1.0f);
    colors[ImGuiCol_SliderGrabActive]          = ImVec4(0.5372549f, 0.5686275f, 0.50980395f, 0.5f);
    colors[ImGuiCol_Button]                    = ImVec4(0.28627452f, 0.3372549f, 0.25882354f, 0.4f);
    colors[ImGuiCol_ButtonHovered]             = ImVec4(0.34901962f, 0.41960785f, 0.30980393f, 1.0f);
    colors[ImGuiCol_ButtonActive]              = ImVec4(0.5372549f, 0.5686275f, 0.50980395f, 0.5f);
    colors[ImGuiCol_Header]                    = ImVec4(0.34901962f, 0.41960785f, 0.30980393f, 1.0f);
    colors[ImGuiCol_HeaderHovered]             = ImVec4(0.34901962f, 0.41960785f, 0.30980393f, 0.6f);
    colors[ImGuiCol_HeaderActive]              = ImVec4(0.5372549f, 0.5686275f, 0.50980395f, 0.5f);
    colors[ImGuiCol_Separator]                 = ImVec4(0.13725491f, 0.15686275f, 0.10980392f, 1.0f);
    colors[ImGuiCol_SeparatorHovered]          = ImVec4(0.5372549f, 0.5686275f, 0.50980395f, 1.0f);
    colors[ImGuiCol_SeparatorActive]           = ImVec4(0.5882353f, 0.5372549f, 0.1764706f, 1.0f);
    colors[ImGuiCol_ResizeGrip]                = ImVec4(0.1882353f, 0.22745098f, 0.1764706f, 0.0f);
    colors[ImGuiCol_ResizeGripHovered]         = ImVec4(0.5372549f, 0.5686275f, 0.50980395f, 1.0f);
    colors[ImGuiCol_ResizeGripActive]          = ImVec4(0.5882353f, 0.5372549f, 0.1764706f, 1.0f);
    colors[ImGuiCol_Tab]                       = ImVec4(0.34901962f, 0.41960785f, 0.30980393f, 1.0f);
    colors[ImGuiCol_TabHovered]                = ImVec4(0.5372549f, 0.5686275f, 0.50980395f, 0.78f);
    colors[ImGuiCol_TabSelected]               = ImVec4(0.5882353f, 0.5372549f, 0.1764706f, 1.0f);
    colors[ImGuiCol_TabSelectedOverline]       = ImVec4(0.5882353f, 0.5372549f, 0.1764706f, 1.0f);
    colors[ImGuiCol_TabDimmed]                 = ImVec4(0.23921569f, 0.26666668f, 0.2f, 1.0f);
    colors[ImGuiCol_TabDimmedSelected]         = ImVec4(0.34901962f, 0.41960785f, 0.30980393f, 1.0f);
    colors[ImGuiCol_TabDimmedSelectedOverline] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    colors[ImGuiCol_DockingPreview]            = ImVec4(0.5882353f, 0.5372549f, 0.1764706f, 0.7f);
    colors[ImGuiCol_DockingEmptyBg]            = ImVec4(0.23921569f, 0.26666668f, 0.2f, 1.0f);
    colors[ImGuiCol_PlotLines]                 = ImVec4(0.60784316f, 0.60784316f, 0.60784316f, 1.0f);
    colors[ImGuiCol_PlotLinesHovered]          = ImVec4(0.5882353f, 0.5372549f, 0.1764706f, 1.0f);
    colors[ImGuiCol_PlotHistogram]             = ImVec4(1.0f, 0.7764706f, 0.2784314f, 1.0f);
    colors[ImGuiCol_PlotHistogramHovered]      = ImVec4(1.0f, 0.6f, 0.0f, 1.0f);
    colors[ImGuiCol_TableHeaderBg]             = ImVec4(0.1882353f, 0.1882353f, 0.2f, 1.0f);
    colors[ImGuiCol_TableBorderStrong]         = ImVec4(0.30980393f, 0.30980393f, 0.34901962f, 1.0f);
    colors[ImGuiCol_TableBorderLight]          = ImVec4(0.22745098f, 0.22745098f, 0.24705882f, 1.0f);
    colors[ImGuiCol_TableRowBg]                = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    colors[ImGuiCol_TableRowBgAlt]             = ImVec4(1.0f, 1.0f, 1.0f, 0.06f);
    colors[ImGuiCol_TextLink]                  = ImVec4(0.7294118f, 0.6666667f, 0.23921569f, 1.0f);
    colors[ImGuiCol_TextSelectedBg]            = ImVec4(0.5882353f, 0.5372549f, 0.1764706f, 1.0f);
    colors[ImGuiCol_DragDropTarget]            = ImVec4(0.7294118f, 0.6666667f, 0.23921569f, 1.0f);
    colors[ImGuiCol_NavCursor]                 = ImVec4(0.5882353f, 0.5372549f, 0.1764706f, 1.0f);
    colors[ImGuiCol_NavWindowingHighlight]     = ImVec4(1.0f, 1.0f, 1.0f, 0.7f);
    colors[ImGuiCol_NavWindowingDimBg]         = ImVec4(0.8f, 0.8f, 0.8f, 0.2f);
    colors[ImGuiCol_ModalWindowDimBg]          = ImVec4(0.8f, 0.8f, 0.8f, 0.35f);
}

// Palette and metrics from the s&box editor (game/addons/tools/assets/styles/theme.json in sbox-public).
void applySboxStyle(ImGuiStyle& style)
{
    constexpr ImVec4 windowBackground = rgb(0x12141B);
    constexpr ImVec4 surfaceBackground = rgb(0x1E222C);
    constexpr ImVec4 surfaceLightBackground = rgb(0x566078);
    constexpr ImVec4 controlBackground = rgb(0x0D0F14);
    constexpr ImVec4 buttonBackground = rgb(0x323949);
    constexpr ImVec4 buttonHovered = rgb(0x515764);
    constexpr ImVec4 buttonPressed = rgb(0x242935);
    constexpr ImVec4 selectedBackground = rgb(0x27498C);
    constexpr ImVec4 menuBackground = rgb(0x272C38);
    constexpr ImVec4 borderLight = rgb(0x424B5F);
    constexpr ImVec4 text = rgb(0xE1E5EF);
    constexpr ImVec4 textControl = rgb(0xCDD3E0);
    constexpr ImVec4 textLight = rgb(0x929CB1);
    constexpr ImVec4 textDisabled = rgb(0x616A7D);
    constexpr ImVec4 textHighlight = rgb(0x80AFFF);
    constexpr ImVec4 scrollbarHovered = rgb(0x7F889B);
    constexpr ImVec4 primary = rgb(0x3273EB);
    constexpr ImVec4 focus = rgb(0x639DFF);
    constexpr ImVec4 yellow = rgb(0xFFBD32);
    constexpr ImVec4 transparent = rgb(0x000000, 0.0f);
    constexpr float controlRadius = 4.0f;

    style.WindowPadding = ImVec2(10.0f, 10.0f);
    style.WindowRounding = controlRadius;
    style.WindowBorderSize = 1.0f;
    style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
    style.WindowMenuButtonPosition = ImGuiDir_None;
    style.ChildRounding = controlRadius;
    style.ChildBorderSize = 1.0f;
    style.PopupRounding = controlRadius;
    style.PopupBorderSize = 1.0f;
    style.FramePadding = ImVec2(8.0f, 4.0f);
    style.FrameRounding = controlRadius;
    style.FrameBorderSize = 1.0f;
    style.ItemSpacing = ImVec2(8.0f, 6.0f);
    style.ItemInnerSpacing = ImVec2(8.0f, 4.0f);
    style.CellPadding = ImVec2(6.0f, 3.0f);
    style.ScrollbarSize = 12.0f;
    style.ScrollbarRounding = 3.0f;
    style.GrabMinSize = 9.0f;
    style.GrabRounding = controlRadius;
    style.TabRounding = controlRadius;
    style.TabBorderSize = 0.0f;
    style.TabBarBorderSize = 0.0f;
    style.TabBarOverlineSize = 0.0f;
    style.MenuItemRounding = controlRadius;
    style.DockingSeparatorSize = 4.0f;

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text]                      = text;
    colors[ImGuiCol_TextDisabled]              = textDisabled;
    colors[ImGuiCol_WindowBg]                  = surfaceBackground;
    colors[ImGuiCol_ChildBg]                   = transparent;
    colors[ImGuiCol_PopupBg]                   = menuBackground;
    colors[ImGuiCol_Border]                    = buttonBackground;
    colors[ImGuiCol_BorderShadow]              = transparent;
    colors[ImGuiCol_FrameBg]                   = controlBackground;
    colors[ImGuiCol_FrameBgHovered]            = windowBackground;
    colors[ImGuiCol_FrameBgActive]             = windowBackground;
    colors[ImGuiCol_TitleBg]                   = windowBackground;
    colors[ImGuiCol_TitleBgActive]             = windowBackground;
    colors[ImGuiCol_TitleBgCollapsed]          = windowBackground;
    colors[ImGuiCol_MenuBarBg]                 = windowBackground;
    colors[ImGuiCol_ScrollbarBg]               = transparent;
    colors[ImGuiCol_ScrollbarGrab]             = surfaceLightBackground;
    colors[ImGuiCol_ScrollbarGrabHovered]      = scrollbarHovered;
    colors[ImGuiCol_ScrollbarGrabActive]       = textLight;
    colors[ImGuiCol_CheckMark]                 = focus;
    colors[ImGuiCol_CheckboxSelectedBg]        = controlBackground;
    colors[ImGuiCol_SliderGrab]                = primary;
    colors[ImGuiCol_SliderGrabActive]          = focus;
    colors[ImGuiCol_Button]                    = buttonBackground;
    colors[ImGuiCol_ButtonHovered]             = buttonHovered;
    colors[ImGuiCol_ButtonActive]              = buttonPressed;
    colors[ImGuiCol_Header]                    = selectedBackground;
    colors[ImGuiCol_HeaderHovered]             = rgb(0xFFFFFF, 0.06f);
    colors[ImGuiCol_HeaderActive]              = selectedBackground;
    colors[ImGuiCol_Separator]                 = windowBackground;
    colors[ImGuiCol_SeparatorHovered]          = borderLight;
    colors[ImGuiCol_SeparatorActive]           = focus;
    colors[ImGuiCol_ResizeGrip]                = transparent;
    colors[ImGuiCol_ResizeGripHovered]         = borderLight;
    colors[ImGuiCol_ResizeGripActive]          = focus;
    colors[ImGuiCol_InputTextCursor]           = text;
    colors[ImGuiCol_Tab]                       = windowBackground;
    colors[ImGuiCol_TabHovered]                = surfaceBackground;
    colors[ImGuiCol_TabSelected]               = surfaceBackground;
    colors[ImGuiCol_TabSelectedOverline]       = transparent;
    colors[ImGuiCol_TabDimmed]                 = windowBackground;
    colors[ImGuiCol_TabDimmedSelected]         = surfaceBackground;
    colors[ImGuiCol_TabDimmedSelectedOverline] = transparent;
    colors[ImGuiCol_DockingPreview]            = rgb(0x3273EB, 0.7f);
    colors[ImGuiCol_DockingEmptyBg]            = windowBackground;
    colors[ImGuiCol_PlotLines]                 = focus;
    colors[ImGuiCol_PlotLinesHovered]          = yellow;
    colors[ImGuiCol_PlotHistogram]             = primary;
    colors[ImGuiCol_PlotHistogramHovered]      = focus;
    colors[ImGuiCol_TableHeaderBg]             = menuBackground;
    colors[ImGuiCol_TableBorderStrong]         = windowBackground;
    colors[ImGuiCol_TableBorderLight]          = windowBackground;
    colors[ImGuiCol_TableRowBg]                = transparent;
    colors[ImGuiCol_TableRowBgAlt]             = rgb(0xFFFFFF, 0.02f);
    colors[ImGuiCol_TextLink]                  = textHighlight;
    colors[ImGuiCol_TextSelectedBg]            = selectedBackground;
    colors[ImGuiCol_TreeLines]                 = borderLight;
    colors[ImGuiCol_DragDropTarget]            = focus;
    colors[ImGuiCol_DragDropTargetBg]          = transparent;
    colors[ImGuiCol_UnsavedMarker]             = textControl;
    colors[ImGuiCol_NavCursor]                 = focus;
    colors[ImGuiCol_NavWindowingHighlight]     = focus;
    colors[ImGuiCol_NavWindowingDimBg]         = rgb(0x000000, 0.4f);
    colors[ImGuiCol_ModalWindowDimBg]          = rgb(0x000000, 0.4f);
}
