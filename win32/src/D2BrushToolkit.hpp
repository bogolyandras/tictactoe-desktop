#ifndef DIRECT2D_HPP
#define DIRECT2D_HPP

#include <memory>

#include <d2d1.h>
#include <expected>

#include "win32util.h"
#pragma comment(lib, "d2d1")

namespace direct2d
{
    // Releases a COM object (the destructors of the D2D interfaces must never run through delete).
    struct ComRelease {
        void operator()(IUnknown* object) const noexcept
        {
            if (object) {
                object->Release();
            }
        }
    };

    template <class T>
    using ComPtr = std::unique_ptr<T, ComRelease>;

    // Every colour of the UI in one place: change the theme here.
    namespace theme
    {
        constexpr UINT32 Background = 0xF4F6F9;   // window / client area
        constexpr UINT32 CellFill   = 0xFFFFFF;
        constexpr UINT32 GridLine   = 0xD9DFE7;
        constexpr UINT32 Cross      = 0x15803D;   // X marker, deep green
        constexpr UINT32 Naught     = 0xEA580C;   // O marker, orange
        constexpr UINT32 WinFill    = 0xFEF3C7;   // winning cells, soft amber
        constexpr UINT32 LastMove   = 0xF59E0B;   // ring around the last move
        constexpr UINT32 HoverRing  = 0x5FBF8F;   // ring around the hovered cell
        constexpr UINT32 HoverFill  = 0xEEF9F3;

        constexpr float GridLineWidth   = 1.0f;   // pixels
        constexpr float RingWidth       = 2.0f;   // pixels
        constexpr float MarkerInset     = 0.12f;  // of the cell, on each side
        constexpr float MarkerStroke    = 0.09f;  // of the cell
    }

    struct D2BrushToolkit {
        // Destruction runs bottom-up: brushes and style, then the render target, then the factory.
        ComPtr<ID2D1Factory> pFactory;
        ComPtr<ID2D1HwndRenderTarget> pRenderTarget;
        ComPtr<ID2D1StrokeStyle> roundCapStyle;
        ComPtr<ID2D1SolidColorBrush> backgroundBrush;
        ComPtr<ID2D1SolidColorBrush> cellFillBrush;
        ComPtr<ID2D1SolidColorBrush> gridLineBrush;
        ComPtr<ID2D1SolidColorBrush> crossBrush;
        ComPtr<ID2D1SolidColorBrush> naughtBrush;
        ComPtr<ID2D1SolidColorBrush> winFillBrush;
        ComPtr<ID2D1SolidColorBrush> lastMoveRingBrush;
        ComPtr<ID2D1SolidColorBrush> hoverRingBrush;
        ComPtr<ID2D1SolidColorBrush> hoverFillBrush;
    };

    auto initialize_2d_brush_toolkit(D2BrushToolkit* brush_toolkit, HWND m_hwnd) -> std::expected<void, Win32Error>;
}

#endif //DIRECT2D_HPP
