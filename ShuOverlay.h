// SPDX-License-Identifier: GPL-3.0-only
#pragma once

// Defer DXGI synchronization until the first actual drawing operation.
// Run overlay layout and interaction code even when no pixels are drawn.
struct ShuOverlay final : GfxHdc {
    ShuDxgi* gpu;
    bool failed = false;
    LONGLONG wait = 0;
    explicit ShuOverlay(ShuDxgi* device) : GfxHdc(nullptr), gpu(device) {}

    bool Bind() {
        if (!hdc && !failed) {
            auto start = gpu->trace ? ShuTrace::Now() : 0;
            failed = FAILED(gpu->surface->GetDC(FALSE, &hdc));
            if (gpu->trace) wait = ShuTrace::Now() - start;
            if (!failed) SetLayout(hdc, 0);
        }
        return !failed;
    }
    bool Release() {
        if (!hdc) return !failed;
        hdc = nullptr;
        return SUCCEEDED(gpu->surface->ReleaseDC(nullptr));
    }
    void FillRect(const Rect& a0, Color a1) override {
        if (Bind()) GfxHdc::FillRect(a0, a1);
    }
    void FillRects(const Rect* a0, int a1, Color a2, u8 a3, int a4) override {
        if (Bind()) GfxHdc::FillRects(a0, a1, a2, a3, a4);
    }
    void FillQuads(const Point* a0, int a1, Color a2, u8 a3, int a4) override {
        if (Bind()) GfxHdc::FillQuads(a0, a1, a2, a3, a4);
    }
    void DrawRect(const Rect& a0, Color a1, int a2) override {
        if (Bind()) GfxHdc::DrawRect(a0, a1, a2);
    }
    void DrawDashedRect(const Rect& a0, Color a1) override {
        if (Bind()) GfxHdc::DrawDashedRect(a0, a1);
    }
    void FillRoundedRect(const Rect& a0, int a1, Color a2, Color a3) override {
        if (Bind()) GfxHdc::FillRoundedRect(a0, a1, a2, a3);
    }
    void FillEllipse(const Rect& a0, Color a1, u8 a2) override {
        if (Bind()) GfxHdc::FillEllipse(a0, a1, a2);
    }
    void DrawLine(const Rect& a0, Color a1, int a2) override {
        if (Bind()) GfxHdc::DrawLine(a0, a1, a2);
    }
    void DrawLineAA(Point a0, Point a1, Color a2, float a3, u8 a4) override {
        if (Bind()) GfxHdc::DrawLineAA(a0, a1, a2, a3, a4);
    }
    void DrawFocusRect(const Rect& a0) override {
        if (Bind()) GfxHdc::DrawFocusRect(a0);
    }
    void DrawText(Str a0, const Rect& a1, u32 a2, PlatformFont* a3, Color a4) override {
        if (Bind()) GfxHdc::DrawText(a0, a1, a2, a3, a4);
    }
    void DrawTextAt(Str a0, Point a1, u32 a2, PlatformFont* a3, Color a4) override {
        if (Bind()) GfxHdc::DrawTextAt(a0, a1, a2, a3, a4);
    }
    Size MeasureText(Str a0, PlatformFont* a1) override { return Bind() ? GfxHdc::MeasureText(a0, a1) : Size{}; }
    void DrawPixmap(Pixmap* a0, const Rect& a1) override {
        if (Bind()) GfxHdc::DrawPixmap(a0, a1);
    }
    void PushClip(const Rect& a0) override {
        if (Bind()) GfxHdc::PushClip(a0);
    }
    void PopClip() override {
        if (Bind()) GfxHdc::PopClip();
    }
    bool SetMirrored(bool a0) override { return Bind() ? GfxHdc::SetMirrored(a0) : bool{}; }
};
