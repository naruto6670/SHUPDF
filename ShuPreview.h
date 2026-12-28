// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <d2d1.h>
#pragma comment(lib, "d2d1.lib")

// Only called on the UI thread for temporary, opaque tiles. A failed bind,
// device loss or unsupported format falls back to the GDI preview.
extern int gShuHits;
extern int gShuUploads;
extern u64 gShuSaved;

struct ShuPreview {
    struct Slot {
        ID2D1Bitmap* bitmap = nullptr;
        u64 id = 0;
        Rect crop{};
        u64 age = 0;
    };
    // Four 8 MiB slots bound retained pixel data without pinning CPU pages.
    Slot slots[4]{};
    u64 tick = 0;
    bool cache = false;

    void Clear() {
        for (auto& slot : slots) {
            if (slot.bitmap) {
                slot.bitmap->Release();
                slot = {};
            }
        }
    }

    ID2D1Factory* factory = nullptr;
    ID2D1DCRenderTarget* dc = nullptr;
    bool enabled = false;

    ShuPreview() {
        WCHAR val[2]{};
        enabled = GetEnvironmentVariableW(L"SHUPDF_D2D", val, 2) == 1 && val[0] == L'1';
        cache = GetEnvironmentVariableW(L"SHUPDF_CACHE", val, 2) == 1 && val[0] == L'1';
    }
    ~ShuPreview() {
        Clear();
        if (dc) {
            dc->Release();
        }
        if (factory) {
            factory->Release();
        }
    }

    bool Draw(Pixmap* p, HDC hdc, Rect dst, Rect src, u64 id) {
        if (!enabled || p->format != PixmapFormat::BGRA8 || p->hasAlpha || src.IsEmpty() || dst.IsEmpty() ||
            src.x < 0 || src.y < 0 || src.dx > p->width - src.x || src.dy > p->height - src.y || GetLayout(hdc) != 0 ||
            GetDeviceCaps(hdc, TECHNOLOGY) != DT_RASDISPLAY) {
            return false;
        }
        if (!factory && FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory))) {
            enabled = false;
            return false;
        }
        auto fmt = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE);
        if (!dc) {
            auto props = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_HARDWARE, fmt, 96, 96);
            if (FAILED(factory->CreateDCRenderTarget(&props, &dc))) {
                enabled = false;
                return false;
            }
        }
        RECT bounds = ToRECT(dst);
        if (FAILED(dc->BindDC(hdc, &bounds))) {
            return false;
        }
        ID2D1Bitmap* bmp = nullptr;
        Slot* victim = nullptr;
        u64 bytes = (u64)src.dx * src.dy * 4;
        if (cache && id && bytes <= 8 * 1024 * 1024) {
            for (auto& slot : slots) {
                if (slot.id == id && slot.crop == src) {
                    bmp = slot.bitmap;
                    bmp->AddRef();
                    slot.age = ++tick;
                    ++gShuHits;
                    gShuSaved += bytes;
                    break;
                }
                if (!victim || slot.age < victim->age) {
                    victim = &slot;
                }
            }
        }
        if (!bmp) {
            auto size = D2D1::SizeU((UINT32)src.dx, (UINT32)src.dy);
            auto bits = p->data + (size_t)src.y * p->stride + (size_t)src.x * 4;
            if (FAILED(dc->CreateBitmap(size, bits, (UINT32)p->stride, D2D1::BitmapProperties(fmt), &bmp))) {
                return false;
            }
            ++gShuUploads;
            if (victim) {
                if (victim->bitmap) {
                    victim->bitmap->Release();
                }
                bmp->AddRef();
                *victim = {bmp, id, src, ++tick};
            }
        }
        dc->BeginDraw();
        dc->DrawBitmap(bmp, D2D1::RectF(0, 0, (float)dst.dx, (float)dst.dy));
        HRESULT hr = dc->EndDraw();
        bmp->Release();
        if (FAILED(hr)) {
            Clear();
            dc->Release();
            dc = nullptr;
            return false;
        }
        return true;
    }
};
