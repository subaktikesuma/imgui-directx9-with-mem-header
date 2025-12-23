#pragma once

#include "imgui.h"

namespace Draw {
    inline ImDrawList* drawList = nullptr;

    inline void Begin() {
        drawList = ImGui::GetBackgroundDrawList();
    }

    inline void Line(float x1, float y1, float x2, float y2, ImU32 color, float thickness = 1.0f) {
        if (drawList) drawList->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), color, thickness);
    }

    inline void Rect(float x, float y, float w, float h, ImU32 color, float thickness = 1.0f) {
        if (drawList) drawList->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), color, 0.0f, 0, thickness);
    }

    inline void RectFilled(float x, float y, float w, float h, ImU32 color) {
        if (drawList) drawList->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), color);
    }

    inline void Circle(float x, float y, float radius, ImU32 color, float thickness = 1.0f, int segments = 32) {
        if (drawList) drawList->AddCircle(ImVec2(x, y), radius, color, segments, thickness);
    }

    inline void CircleFilled(float x, float y, float radius, ImU32 color, int segments = 32) {
        if (drawList) drawList->AddCircleFilled(ImVec2(x, y), radius, color, segments);
    }

    inline void Text(float x, float y, ImU32 color, const char* text) {
        if (drawList) drawList->AddText(ImVec2(x, y), color, text);
    }

    inline void TextCentered(float x, float y, ImU32 color, const char* text) {
        if (drawList) {
            ImVec2 textSize = ImGui::CalcTextSize(text);
            drawList->AddText(ImVec2(x - textSize.x / 2, y - textSize.y / 2), color, text);
        }
    }

    inline void Triangle(float x1, float y1, float x2, float y2, float x3, float y3, ImU32 color, float thickness = 1.0f) {
        if (drawList) drawList->AddTriangle(ImVec2(x1, y1), ImVec2(x2, y2), ImVec2(x3, y3), color, thickness);
    }

    inline void TriangleFilled(float x1, float y1, float x2, float y2, float x3, float y3, ImU32 color) {
        if (drawList) drawList->AddTriangleFilled(ImVec2(x1, y1), ImVec2(x2, y2), ImVec2(x3, y3), color);
    }

    inline void Quad(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, ImU32 color, float thickness = 1.0f) {
        if (drawList) drawList->AddQuad(ImVec2(x1, y1), ImVec2(x2, y2), ImVec2(x3, y3), ImVec2(x4, y4), color, thickness);
    }

    inline void QuadFilled(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, ImU32 color) {
        if (drawList) drawList->AddQuadFilled(ImVec2(x1, y1), ImVec2(x2, y2), ImVec2(x3, y3), ImVec2(x4, y4), color);
    }

    // Outlined text with shadow
    inline void TextOutlined(float x, float y, ImU32 color, const char* text, ImU32 outlineColor = IM_COL32(0, 0, 0, 255)) {
        if (drawList) {
            drawList->AddText(ImVec2(x + 1, y + 1), outlineColor, text);
            drawList->AddText(ImVec2(x, y), color, text);
        }
    }

    // Health bar helper
    inline void HealthBar(float x, float y, float w, float h, float health, float maxHealth = 100.0f) {
        if (drawList) {
            float ratio = health / maxHealth;
            ImU32 bgColor = IM_COL32(60, 60, 60, 200);
            ImU32 fgColor = IM_COL32((1.0f - ratio) * 255, ratio * 255, 0, 200);
            ImU32 borderColor = IM_COL32(0, 0, 0, 255);
            
            drawList->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), bgColor);
            drawList->AddRectFilled(ImVec2(x, y), ImVec2(x + w * ratio, y + h), fgColor);
            drawList->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), borderColor, 0.0f, 0, 1.0f);
        }
    }

    // Corner box (ESP style)
    inline void CornerBox(float x, float y, float w, float h, ImU32 color, float thickness = 1.0f, float cornerLength = 0.25f) {
        if (drawList) {
            float len = w * cornerLength;
            float lenH = h * cornerLength;
            
            // Top-left
            drawList->AddLine(ImVec2(x, y), ImVec2(x + len, y), color, thickness);
            drawList->AddLine(ImVec2(x, y), ImVec2(x, y + lenH), color, thickness);
            
            // Top-right
            drawList->AddLine(ImVec2(x + w, y), ImVec2(x + w - len, y), color, thickness);
            drawList->AddLine(ImVec2(x + w, y), ImVec2(x + w, y + lenH), color, thickness);
            
            // Bottom-left
            drawList->AddLine(ImVec2(x, y + h), ImVec2(x + len, y + h), color, thickness);
            drawList->AddLine(ImVec2(x, y + h), ImVec2(x, y + h - lenH), color, thickness);
            
            // Bottom-right
            drawList->AddLine(ImVec2(x + w, y + h), ImVec2(x + w - len, y + h), color, thickness);
            drawList->AddLine(ImVec2(x + w, y + h), ImVec2(x + w, y + h - lenH), color, thickness);
        }
    }
}
