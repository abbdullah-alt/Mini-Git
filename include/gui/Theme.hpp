#ifndef MINIGIT_GUI_THEME_HPP
#define MINIGIT_GUI_THEME_HPP

#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>

namespace minigit::gui {

namespace Theme {
    // Modern Soft Dark Palette (Slate / GitHub-Dark refined)
    constexpr Color BgCanvas    = { 11, 15, 23, 255 };   // Deep backdrop behind floating cards
    constexpr Color BgCard      = { 20, 26, 36, 255 };   // Floating rounded card surface
    constexpr Color BgCardAlt   = { 27, 35, 48, 255 };   // Subtle elevated header / hover surface
    constexpr Color BgInput     = { 13, 18, 28, 255 };   // Recessed input field
    constexpr Color Border      = { 42, 52, 68, 255 };   // Soft card border
    constexpr Color BorderFocus = { 96, 165, 250, 255 }; // Soft sky-blue focus ring

    constexpr Color TextPrimary = { 238, 242, 247, 255 };
    constexpr Color TextMuted   = { 148, 163, 184, 255 };

    constexpr Color AccentBlue   = { 96, 165, 250, 255 };
    constexpr Color AccentGreen  = { 74, 222, 128, 255 };
    constexpr Color AccentRed    = { 248, 113, 113, 255 };
    constexpr Color AccentAmber  = { 251, 191, 36, 255 };
    constexpr Color AccentPurple = { 192, 132, 252, 255 };

    constexpr Color BtnPrimary     = { 34, 139, 76, 255 };
    constexpr Color BtnPrimaryHov  = { 45, 168, 94, 255 };
    constexpr Color BtnSecondary   = { 34, 43, 58, 255 };
    constexpr Color BtnSecondaryHv = { 48, 60, 80, 255 };
    constexpr Color BtnBlue        = { 37, 99, 235, 255 };
    constexpr Color BtnBlueHov     = { 59, 130, 246, 255 };

    constexpr Color DiffAddBg = { 20, 58, 39, 255 };
    constexpr Color DiffDelBg = { 68, 28, 36, 255 };

    struct Fonts {
        Font ui{};
        Font uiBold{};
        Font mono{};
        bool customUi = false;
        bool customBold = false;
        bool customMono = false;
    };

    inline Fonts& fonts() {
        static Fonts instance;
        return instance;
    }

    inline void loadFonts() {
        auto& f = fonts();
        auto loadSafe = [](const char* path, Font& target, bool& flag) {
            if (std::filesystem::exists(path)) {
                target = LoadFontEx(path, 36, nullptr, 0);
                if (target.texture.id != 0) {
                    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);
                    flag = true;
                    return;
                }
            }
            target = GetFontDefault();
            flag = false;
        };

        loadSafe("C:/Windows/Fonts/segoeui.ttf",  f.ui,     f.customUi);
        loadSafe("C:/Windows/Fonts/segoeuib.ttf", f.uiBold, f.customBold);
        loadSafe("C:/Windows/Fonts/consola.ttf",  f.mono,   f.customMono);
    }

    inline void unloadFonts() {
        auto& f = fonts();
        if (f.customUi)   UnloadFont(f.ui);
        if (f.customBold) UnloadFont(f.uiBold);
        if (f.customMono) UnloadFont(f.mono);
        f.customUi = f.customBold = f.customMono = false;
    }
} // namespace Theme

inline void drawUiText(const std::string& text, float x, float y, float size, Color color) {
    DrawTextEx(Theme::fonts().ui, text.c_str(), { x, y }, size, 0.4f, color);
}

inline void drawUiBold(const std::string& text, float x, float y, float size, Color color) {
    DrawTextEx(Theme::fonts().uiBold, text.c_str(), { x, y }, size, 0.4f, color);
}

inline void drawMonoText(const std::string& text, float x, float y, float size, Color color) {
    DrawTextEx(Theme::fonts().mono, text.c_str(), { x, y }, size, 0.3f, color);
}

inline float measureUiText(const std::string& text, float size, bool bold = false) {
    const Font& f = bold ? Theme::fonts().uiBold : Theme::fonts().ui;
    return MeasureTextEx(f, text.c_str(), size, 0.4f).x;
}

inline float measureMonoText(const std::string& text, float size) {
    return MeasureTextEx(Theme::fonts().mono, text.c_str(), size, 0.3f).x;
}

inline std::string truncateText(const std::string& text, std::size_t maxChars) {
    if (text.size() <= maxChars) return text;
    if (maxChars <= 3) return text.substr(0, maxChars);
    return text.substr(0, maxChars - 3) + "...";
}

/** Draws a soft floating rounded card with subtle border. */
inline void drawCard(Rectangle rect, Color bgColor = Theme::BgCard) {
    float roundness = std::min(0.06f, 20.0f / std::max(1.0f, std::min(rect.width, rect.height)));
    DrawRectangleRounded(rect, roundness, 12, bgColor);
    DrawRectangleRoundedLinesEx(rect, roundness, 12, 1.0f, Theme::Border);
}

inline bool drawButton(
    Rectangle rect,
    const char* label,
    Color baseColor = Theme::BtnSecondary,
    Color hoverColor = Theme::BtnSecondaryHv,
    float fontSize = 15.0f
) {
    Vector2 mouse = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mouse, rect);
    bool clicked = hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

    DrawRectangleRounded(rect, 0.35f, 10, hovered ? hoverColor : baseColor);
    if (hovered) {
        DrawRectangleRoundedLinesEx(rect, 0.35f, 10, 1.0f, Theme::BorderFocus);
    }

    float tw = measureUiText(label, fontSize, true);
    float tx = rect.x + (rect.width - tw) * 0.5f;
    float ty = rect.y + (rect.height - fontSize) * 0.5f;
    drawUiBold(label, tx, ty, fontSize, Theme::TextPrimary);
    return clicked;
}

inline float drawBadge(float x, float y, const std::string& text, Color bgColor, Color textColor = Theme::BgCanvas) {
    float fontSize = 13.0f;
    float tw = measureUiText(text, fontSize, true);
    float w = tw + 16.0f;
    Rectangle r = { x, y, w, 22.0f };
    DrawRectangleRounded(r, 0.65f, 10, bgColor);
    drawUiBold(text, x + 8.0f, y + 4.0f, fontSize, textColor);
    return w;
}

/** Smooth rounded text input using Segoe UI. Returns true if Enter pressed while focused. */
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

    DrawRectangleRounded(rect, 0.32f, 10, Theme::BgInput);
    DrawRectangleRoundedLinesEx(rect, 0.32f, 10, focused ? 1.5f : 1.0f,
                                focused ? Theme::BorderFocus : Theme::Border);

    BeginScissorMode(
        static_cast<int>(rect.x + 10),
        static_cast<int>(rect.y),
        std::max(1, static_cast<int>(rect.width - 20)),
        static_cast<int>(rect.height)
    );
    float fontSize = 15.0f;
    float ty = rect.y + (rect.height - fontSize) * 0.5f;
    if (buffer.empty()) {
        drawUiText(placeholder, rect.x + 12.0f, ty, fontSize, Theme::TextMuted);
    } else {
        float tw = measureUiText(buffer, fontSize, false);
        float tx = rect.x + 12.0f;
        if (tw > rect.width - 28.0f) {
            tx = rect.x + rect.width - 18.0f - tw;
        }
        drawUiText(buffer, tx, ty, fontSize, Theme::TextPrimary);
        if (focused && (static_cast<int>(GetTime() * 2.0) % 2 == 0)) {
            DrawRectangle(static_cast<int>(tx + tw + 2.0f), static_cast<int>(ty + 1.0f), 2, static_cast<int>(fontSize - 2.0f), Theme::AccentBlue);
        }
    }
    EndScissorMode();
    return submitted;
}

} // namespace minigit::gui

#endif // MINIGIT_GUI_THEME_HPP
