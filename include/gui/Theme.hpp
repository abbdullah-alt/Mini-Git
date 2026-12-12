#ifndef MINIGIT_GUI_THEME_HPP
#define MINIGIT_GUI_THEME_HPP

#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace minigit::gui {

namespace Theme {
    // GitHub-Dark inspired palette
    constexpr Color BgCanvas    = { 13, 17, 23, 255 };
    constexpr Color BgPanel     = { 22, 27, 34, 255 };
    constexpr Color BgPanelAlt  = { 30, 36, 46, 255 };
    constexpr Color BgInput     = { 13, 17, 23, 255 };
    constexpr Color Border      = { 48, 54, 61, 255 };
    constexpr Color BorderFocus = { 88, 166, 255, 255 };

    constexpr Color TextPrimary = { 230, 237, 243, 255 };
    constexpr Color TextMuted   = { 139, 148, 158, 255 };

    constexpr Color AccentBlue   = { 88, 166, 255, 255 };
    constexpr Color AccentGreen  = { 63, 185, 80, 255 };
    constexpr Color AccentRed    = { 248, 81, 73, 255 };
    constexpr Color AccentAmber  = { 210, 153, 34, 255 };
    constexpr Color AccentPurple = { 163, 113, 247, 255 };

    constexpr Color BtnPrimary     = { 35, 134, 54, 255 };
    constexpr Color BtnPrimaryHov  = { 46, 160, 67, 255 };
    constexpr Color BtnSecondary   = { 33, 38, 45, 255 };
    constexpr Color BtnSecondaryHv = { 48, 54, 61, 255 };
    constexpr Color BtnBlue        = { 31, 111, 235, 255 };
    constexpr Color BtnBlueHov     = { 56, 139, 253, 255 };

    constexpr Color DiffAddBg = { 22, 56, 36, 255 };
    constexpr Color DiffDelBg = { 66, 28, 33, 255 };
} // namespace Theme

inline std::string truncateText(const std::string& text, std::size_t maxChars) {
    if (text.size() <= maxChars) return text;
    if (maxChars <= 3) return text.substr(0, maxChars);
    return text.substr(0, maxChars - 3) + "...";
}

inline bool drawButton(
    Rectangle rect,
    const char* label,
    Color baseColor = Theme::BtnSecondary,
    Color hoverColor = Theme::BtnSecondaryHv,
    int fontSize = 14
) {
    Vector2 mouse = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mouse, rect);
    bool clicked = hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

    DrawRectangleRounded(rect, 0.22f, 8, hovered ? hoverColor : baseColor);
    DrawRectangleRoundedLinesEx(rect, 0.22f, 8, 1.0f, hovered ? Theme::BorderFocus : Theme::Border);

    int tw = MeasureText(label, fontSize);
    int tx = static_cast<int>(rect.x + (rect.width - tw) * 0.5f);
    int ty = static_cast<int>(rect.y + (rect.height - fontSize) * 0.5f);
    DrawText(label, tx, ty, fontSize, Theme::TextPrimary);
    return clicked;
}

inline void drawBadge(float x, float y, const std::string& text, Color bgColor, Color textColor = Theme::BgCanvas) {
    int fontSize = 12;
    int tw = MeasureText(text.c_str(), fontSize);
    Rectangle r = { x, y, static_cast<float>(tw + 12), 20.0f };
    DrawRectangleRounded(r, 0.45f, 6, bgColor);
    DrawText(text.c_str(), static_cast<int>(x + 6), static_cast<int>(y + 4), fontSize, textColor);
}

/**
 * Simple single-line text input box. Returns true if Enter was pressed while focused.
 */
inline bool drawTextInput(
    Rectangle rect,
    std::string& buffer,
    const char* placeholder,
    bool& focused,
    std::size_t maxLen = 120
) {
    Vector2 mouse = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mouse, rect);
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        focused = hovered;
    }

    bool submitted = false;
    if (focused) {
        int key = GetCharPressed();
        while (key > 0) {
            if (key >= 32 && key <= 126 && buffer.size() < maxLen) {
                buffer.push_back(static_cast<char>(key));
            }
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
            if (!buffer.empty()) buffer.pop_back();
        }
        if (IsKeyPressed(KEY_ENTER)) {
            submitted = true;
        }
    }

    DrawRectangleRounded(rect, 0.16f, 6, Theme::BgInput);
    DrawRectangleRoundedLinesEx(rect, 0.16f, 6, focused ? 1.5f : 1.0f,
                                focused ? Theme::BorderFocus : Theme::Border);

    BeginScissorMode(
        static_cast<int>(rect.x + 6),
        static_cast<int>(rect.y),
        std::max(1, static_cast<int>(rect.width - 12)),
        static_cast<int>(rect.height)
    );
    int fontSize = 14;
    int ty = static_cast<int>(rect.y + (rect.height - fontSize) * 0.5f);
    if (buffer.empty()) {
        DrawText(placeholder, static_cast<int>(rect.x + 8), ty, fontSize, Theme::TextMuted);
    } else {
        std::string display = buffer;
        int tw = MeasureText(display.c_str(), fontSize);
        int tx = static_cast<int>(rect.x + 8);
        if (tw > static_cast<int>(rect.width - 20)) {
            tx = static_cast<int>(rect.x + rect.width - 14 - tw);
        }
        DrawText(display.c_str(), tx, ty, fontSize, Theme::TextPrimary);
        if (focused && (static_cast<int>(GetTime() * 2.0) % 2 == 0)) {
            DrawRectangle(tx + tw + 2, ty, 2, fontSize, Theme::AccentBlue);
        }
    }
    EndScissorMode();
    return submitted;
}

} // namespace minigit::gui

#endif // MINIGIT_GUI_THEME_HPP
