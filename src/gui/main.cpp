#include "core/Hash.hpp"
#include "raylib.h"

#include <string>

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1100, 700, "MiniGit - Visual Version Control");
    SetTargetFPS(60);

    // GitHub-Dark inspired palette
    const Color bgDark     = { 13, 17, 23, 255 };
    const Color panelDark  = { 22, 27, 34, 255 };
    const Color borderCol  = { 48, 54, 61, 255 };
    const Color textPrimary = { 230, 237, 243, 255 };
    const Color textMuted   = { 139, 148, 158, 255 };
    const Color accentBlue  = { 88, 166, 255, 255 };
    const Color accentGreen = { 63, 185, 80, 255 };

    const std::string sampleHash = minigit::shortHash(minigit::hashObject("blob", "hello minigit"), 12);

    while (!WindowShouldClose()) {
        const int w = GetScreenWidth();
        const int h = GetScreenHeight();

        BeginDrawing();
        ClearBackground(bgDark);

        // Top Header Bar
        DrawRectangle(0, 0, w, 56, panelDark);
        DrawLine(0, 56, w, 56, borderCol);
        DrawCircle(28, 28, 8, accentGreen);
        DrawText("MiniGit Studio", 48, 17, 22, textPrimary);
        DrawText("Phase 1 Foundation Ready", w - 240, 20, 16, textMuted);

        // Center Status Card
        const int cardW = 540;
        const int cardH = 220;
        const int cardX = (w - cardW) / 2;
        const int cardY = (h - cardH) / 2;
        DrawRectangleRounded(
            { static_cast<float>(cardX), static_cast<float>(cardY),
              static_cast<float>(cardW), static_cast<float>(cardH) },
            0.08f, 12, panelDark
        );
        DrawRectangleRoundedLinesEx(
            { static_cast<float>(cardX), static_cast<float>(cardY),
              static_cast<float>(cardW), static_cast<float>(cardH) },
            0.08f, 12, 1.5f, borderCol
        );

        DrawText("Raylib + C++17 Core Engine Linked!", cardX + 28, cardY + 32, 24, accentBlue);
        DrawText("SHA-256 Engine Active  |  FsUtils Active", cardX + 28, cardY + 76, 18, textPrimary);

        std::string hashLine = "Sample Blob Hash: " + sampleHash + "...";
        DrawText(hashLine.c_str(), cardX + 28, cardY + 114, 17, accentGreen);
        DrawText("Next up: Phase 2 (HashTable, MerkleTree, CommitDAG)", cardX + 28, cardY + 162, 16, textMuted);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
