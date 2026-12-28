// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <d3d11.h>
#include <d2d1.h>
#include "ShuTrace.h"
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d2d1.lib")

#include <dxgi1_2.h>
#pragma push_macro("NTDDI_VERSION")
#undef NTDDI_VERSION
#define NTDDI_VERSION NTDDI_WIN8
#include <dcomp.h>
#pragma pop_macro("NTDDI_VERSION")
#pragma comment(lib, "dcomp.lib")

// Keep the canvas HWND available for GDI by presenting into a separate visual.
struct ShuDxgi {
    HWND hwnd = nullptr;
    ID3D11Device* device = nullptr;
    IDXGISwapChain* chain = nullptr;
    ID2D1Factory* factory = nullptr;
    ID2D1RenderTarget* target = nullptr;
    IDXGISurface1* surface = nullptr;
    bool flip = GetEnvironmentVariableW(L"SHUPDF_FLIP", nullptr, 0) > 0;
    IDCompositionDevice* comp = nullptr;
    IDCompositionTarget* host = nullptr;
    IDCompositionVisual* layer = nullptr;
    bool attached = false;
    bool CreateFlip(Size s) {
        IDXGIDevice* dx = nullptr;
        IDXGIAdapter* adapter = nullptr;
        IDXGIFactory2* parent = nullptr;
        IDXGISwapChain1* swap = nullptr;
        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width = (UINT)s.dx;
        desc.Height = (UINT)s.dy;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount = 2;
        desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        desc.Flags = DXGI_SWAP_CHAIN_FLAG_GDI_COMPATIBLE;
        desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
        bool ok =
            SUCCEEDED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                        nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, nullptr)) &&
            SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(&dx))) && SUCCEEDED(dx->GetAdapter(&adapter)) &&
            SUCCEEDED(adapter->GetParent(IID_PPV_ARGS(&parent))) &&
            SUCCEEDED(parent->CreateSwapChainForComposition(device, &desc, nullptr, &swap)) &&
            SUCCEEDED(DCompositionCreateDevice(dx, IID_PPV_ARGS(&comp))) &&
            SUCCEEDED(comp->CreateTargetForHwnd(hwnd, FALSE, &host)) && SUCCEEDED(comp->CreateVisual(&layer)) &&
            SUCCEEDED(layer->SetContent(swap)) &&
            SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory));
        chain = swap;
        Drop(parent);
        Drop(adapter);
        Drop(dx);
        return ok;
    }
    bool ShowLayer(bool show) {
        if (!flip || show == attached) return true;
        if (!host || FAILED(host->SetRoot(show ? layer : nullptr)) || FAILED(comp->Commit())) return Fail();
        attached = show;
        if (measure) SetPropW(hwnd, L"ShuFlipVisible", (HANDLE)(UINT_PTR)show);
        return true;
    }
    Size size{};
    bool disabled = false;
    bool busy = false;
    bool missed = false;
    bool scaled = false;
    bool awaitingExact = false;
    i64 zoomStart = 0;
    i64 latestReady = 0;
    i64 queueTicks = 0;
    i64 rasterTicks = 0;
    i64 uploadTicks = 0;
    int reused = 0;
    bool measure = false;
    ShuTrace* trace = nullptr;
    ULONGLONG zoomUntil = 0;
    struct Motion {
        u64 tab = 0;
        int first = 0;
        int count = 0;
        Rect from[12]{};
        Rect shown[12]{};
        Rect view{};
        TimeStamp start{};
        bool active = false;
        unsigned trimPages = 0;
    } motion;
    u64 motionFrames = 0;
    u64 tick = 0;
    u64 used = 0;
    u64 hits = 0;
    u64 uploads = 0;
    u64 frames = 0;
    u64 retries = 0;
    struct Tile {
        u64 id = 0;
        u64 stamp = 0;
        u64 bytes = 0;
        int top = 0;
        int bottom = 0;
        ID2D1Bitmap* image = nullptr;
    };
    Tile tiles[16]{};

    template <typename T>
    static void Drop(T*& p) {
        if (p) {
            p->Release();
            p = nullptr;
        }
    }
    void Forget(Tile& t) {
        used -= t.bytes;
        Drop(t.image);
        t = {};
    }
    void ClearTiles() {
        for (auto& t : tiles) {
            Forget(t);
        }
    }
    void Reset() {
        ClearTiles();
        Drop(target);
        Drop(surface);
        if (attached && host) {
            host->SetRoot(nullptr);
            comp->Commit();
            attached = false;
            if (measure) RemovePropW(hwnd, L"ShuFlipVisible");
        }
        Drop(layer);
        Drop(host);
        Drop(comp);
        Drop(chain);
        Drop(factory);
        Drop(device);
        size = {};
    }
    ~ShuDxgi() {
        delete trace;
        Reset();
    }
    void Stats() {
        if (!measure) {
            return;
        }
        SetPropW(hwnd, L"ShuPresents", (HANDLE)(UINT_PTR)frames);
        SetPropW(hwnd, L"ShuTextureHits", (HANDLE)(UINT_PTR)hits);
        SetPropW(hwnd, L"ShuTextureUploads", (HANDLE)(UINT_PTR)uploads);
        SetPropW(hwnd, L"ShuTextureBytes", (HANDLE)(UINT_PTR)used);
        SetPropW(hwnd, L"ShuFallbacks", (HANDLE)(UINT_PTR)retries);
    }
    bool Fail() {
        Reset();
        disabled = true;
        ++retries;
        Stats();
        return false;
    }
    bool Prepare(Size s) {
        if (disabled || s.dx <= 0 || s.dy <= 0) {
            return false;
        }
        if (target && size == s) {
            return true;
        }
        ClearTiles();
        Drop(target);
        Drop(surface);
        if (!chain && flip) {
            if (!CreateFlip(s)) return Fail();
        } else if (!chain) {
            DXGI_SWAP_CHAIN_DESC desc{};
            desc.BufferDesc.Width = (UINT)s.dx;
            desc.BufferDesc.Height = (UINT)s.dy;
            desc.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
            desc.SampleDesc.Count = 1;
            desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            desc.BufferCount = 1;
            desc.OutputWindow = hwnd;
            desc.Windowed = TRUE;
            desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
            desc.Flags = DXGI_SWAP_CHAIN_FLAG_GDI_COMPATIBLE;
            HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
                                                       D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION,
                                                       &desc, &chain, &device, nullptr, nullptr);
            if (FAILED(hr) || FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory))) {
                return Fail();
            }
            IDXGIFactory* parent = nullptr;
            if (SUCCEEDED(chain->GetParent(IID_PPV_ARGS(&parent)))) {
                parent->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
                parent->Release();
            }
        } else if (FAILED(chain->ResizeBuffers(0, (UINT)s.dx, (UINT)s.dy, DXGI_FORMAT_UNKNOWN,
                                               DXGI_SWAP_CHAIN_FLAG_GDI_COMPATIBLE))) {
            return Fail();
        }
        auto fmt = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE);
        auto props = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_HARDWARE, fmt, 96, 96);
        if (FAILED(chain->GetBuffer(0, IID_PPV_ARGS(&surface))) ||
            FAILED(factory->CreateDxgiSurfaceRenderTarget(surface, &props, &target))) {
            return Fail();
        }
        size = s;
        return true;
    }
    ID2D1Bitmap* Texture(Pixmap* p, u64 id, Rect& src) {
        constexpr u64 budget = 96ULL * 1024 * 1024;
        u64 bytes = (u64)p->width * p->height * 4;
        if (!id || !bytes || bytes > budget || p->hasAlpha) {
            return nullptr;
        }
        static bool bands = GetEnvironmentVariableW(L"SHUPDF_BANDS", nullptr, 0) > 0;
        int top = 0, bottom = p->height;
        // Only crop new large textures during wheel zoom. Keep a margin for filtering and small pans.
        if (bands && bytes >= 8ULL * 1024 * 1024 && GetTickCount64() < zoomUntil) {
            top = std::max(0, src.y - 192);
            bottom = std::min(p->height, src.y + src.dy + 192);
        }
        for (auto& t : tiles) {
            if (t.id == id) {
                if (src.y < t.top || src.y + src.dy > t.bottom) {
                    // The user scrolled beyond the initial band. Promote once to avoid repeated uploads.
                    Forget(t);
                    top = 0;
                    bottom = p->height;
                    break;
                }
                src.y -= t.top;
                t.stamp = ++tick;
                ++hits;
                return t.image;
            }
        }
        bytes = (u64)p->width * (bottom - top) * 4;
        Pixmap* converted = nullptr;
        if (p->format != PixmapFormat::BGRA8) {
            converted = PixmapCopyAs32bppDIB(p);
            if (!converted) {
                return nullptr;
            }
            p = converted;
        }
        Tile* slot = nullptr;
        do {
            slot = &tiles[0];
            for (auto& t : tiles) {
                if (t.image && (!slot->image || t.stamp < slot->stamp)) {
                    slot = &t;
                }
                if (!t.image && used + bytes <= budget) {
                    slot = &t;
                    break;
                }
            }
            Forget(*slot);
        } while (used + bytes > budget);
        auto fmt = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE);
        auto dims = D2D1::SizeU((UINT32)p->width, (UINT32)(bottom - top));
        auto start = trace || awaitingExact ? ShuTrace::Now() : 0;
        HRESULT hr = target->CreateBitmap(dims, p->data + (size_t)top * p->stride, (UINT32)p->stride,
                                          D2D1::BitmapProperties(fmt), &slot->image);
        if (awaitingExact) uploadTicks += ShuTrace::Now() - start;
        if (trace && trace->count < 4096) trace->rows[trace->count].upload += ShuTrace::Now() - start;
        if (converted) {
            FreePixmap(converted);
        }
        if (FAILED(hr)) {
            return nullptr;
        }
        ++uploads;
        slot->stamp = ++tick;
        slot->top = top;
        slot->bottom = bottom;
        src.y -= top;
        slot->bytes = bytes;
        slot->id = id;
        used += bytes;
        return slot->image;
    }
    static D2D1_RECT_F Box(Rect r) {
        return D2D1::RectF((float)r.x, (float)r.y, (float)(r.x + r.dx), (float)(r.y + r.dy));
    }
    void Draw(Pixmap* p, u64 id, Rect dst, Rect src) {
        if (missed || src.IsEmpty() || src.x < 0 || src.y < 0 || src.dx > p->width - src.x ||
            src.dy > p->height - src.y) {
            missed = true;
            return;
        }
        auto* bmp = Texture(p, id, src);
        if (!bmp) {
            missed = true;
            return;
        }
        auto filter = dst.Size() == src.Size() ? D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR
                                               : D2D1_BITMAP_INTERPOLATION_MODE_LINEAR;
        target->DrawBitmap(bmp, Box(dst), 1.0f, filter, Box(src));
    }
};

inline thread_local ShuDxgi* gShuDrawing = nullptr;
