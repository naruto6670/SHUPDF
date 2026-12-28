// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <d3d11.h>

// Only benchmark processes set SHUPDF_TRACE. No file I/O or blocking GPU
// reads on the frame path. Keep at most the first 4096 successful presents.
struct ShuTrace {
    struct Frame {
        LONGLONG t[8]{};
        LONGLONG upload = 0;
        double gpuMs = -1;
        bool overlay = false;
        bool zoom = false;
    };
    struct Pending {
        ID3D11Query* clock = nullptr;
        ID3D11Query* first = nullptr;
        ID3D11Query* last = nullptr;
        int row = -1;
        void Clear() {
            if (clock) clock->Release();
            if (first) first->Release();
            if (last) last->Release();
            *this = {};
        }
    };
    Pending ring[12]{};
    ID3D11DeviceContext* ctx = nullptr;
    Pending* active = nullptr;
    Frame rows[4096]{};
    int count = 0;
    LARGE_INTEGER freq{};
    ShuTrace() { QueryPerformanceFrequency(&freq); }
    static LONGLONG Now() {
        LARGE_INTEGER t{};
        QueryPerformanceCounter(&t);
        return t.QuadPart;
    }
    void Mark(int n) {
        if (count < 4096) rows[count].t[n] = Now();
    }
    void Start(bool zoom) {
        if (count >= 4096) return;
        rows[count] = {};
        rows[count].zoom = zoom;
        Mark(0);
    }
    void Poll() {
        if (!ctx) return;
        for (auto& q : ring) {
            if (q.row < 0) continue;
            D3D11_QUERY_DATA_TIMESTAMP_DISJOINT d{};
            UINT64 a = 0, b = 0;
            constexpr UINT flags = D3D11_ASYNC_GETDATA_DONOTFLUSH;
            if (ctx->GetData(q.clock, &d, sizeof(d), flags) != S_OK ||
                ctx->GetData(q.first, &a, sizeof(a), flags) != S_OK ||
                ctx->GetData(q.last, &b, sizeof(b), flags) != S_OK)
                continue;
            if (!d.Disjoint && d.Frequency && b >= a) {
                rows[q.row].gpuMs = 1000.0 * (double)(b - a) / (double)d.Frequency;
            }
            q.row = -1;
        }
    }
    void Begin(ID3D11Device* device) {
        if (count >= 4096) return;
        if (!ctx) device->GetImmediateContext(&ctx);
        Poll();
        for (auto& q : ring) {
            if (q.row >= 0) continue;
            if (!q.clock) {
                D3D11_QUERY_DESC domain{D3D11_QUERY_TIMESTAMP_DISJOINT, 0};
                D3D11_QUERY_DESC point{D3D11_QUERY_TIMESTAMP, 0};
                if (FAILED(device->CreateQuery(&domain, &q.clock)) || FAILED(device->CreateQuery(&point, &q.first)) ||
                    FAILED(device->CreateQuery(&point, &q.last))) {
                    q.Clear();
                    break;
                }
            }
            active = &q;
            ctx->Begin(q.clock);
            ctx->End(q.first);
            break;
        }
        Mark(1);
    }
    void End() {
        if (active) {
            ctx->End(active->last);
            ctx->End(active->clock);
        }
        Mark(2);
    }
    void Finish(bool success, bool overlay) {
        if (count >= 4096) return;
        if (success) {
            if (active) active->row = count;
            rows[count].overlay = overlay;
            ++count;
        }
        active = nullptr;
    }
    ~ShuTrace() {
        Poll();
        for (auto& q : ring) q.Clear();
        if (ctx) ctx->Release();
        WCHAR path[MAX_PATH]{};
        DWORD n = GetEnvironmentVariableW(L"SHUPDF_TRACE", path, MAX_PATH);
        if (!n || n >= MAX_PATH) return;
        HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) return;
        auto write = [&](const char* s) {
            DWORD bytes{};
            WriteFile(file, s, (DWORD)strlen(s), &bytes, nullptr);
        };
        write("frame,zoom,overlay,prepare,draw,upload,getDC,overlays,releaseDC,present,total,gpu\n");
        double scale = 1000.0 / (double)freq.QuadPart;
        for (int i = 0; i < count; ++i) {
            auto& row = rows[i];
            auto dt = [&](int a, int b) { return (double)(row.t[b] - row.t[a]) * scale; };
            char line[512]{};
            sprintf_s(line, "%d,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n", i, (int)row.zoom,
                      (int)row.overlay, dt(0, 1), dt(1, 2), (double)row.upload * scale, dt(2, 3), dt(3, 4), dt(4, 5),
                      dt(5, 6), dt(0, 6), row.gpuMs);
            write(line);
        }
        CloseHandle(file);
    }
};
