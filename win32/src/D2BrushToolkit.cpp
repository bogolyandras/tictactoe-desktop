#include "D2BrushToolkit.hpp"

#define TRY_TO_ASSIGN(target, expression) \
    do { \
        auto result = (expression); \
        if (!result.has_value()) { \
            return std::unexpected(result.error()); \
        } \
        target.reset(*result); \
    } while(0)


namespace direct2d
{
    auto create_factory() -> std::expected<ID2D1Factory*, Win32Error>
    {
        ID2D1Factory* pFactoryResult = nullptr;
        if (const HRESULT result = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &pFactoryResult); FAILED(result))
        {
            return Win32Error::fromHresult(result);
        }
        return pFactoryResult;
    }

    auto get_size_of_window(HWND m_hwnd) -> std::expected<D2D1_SIZE_U, Win32Error>
    {
        RECT rc;
        if (!GetClientRect(m_hwnd, &rc))
        {
            return Win32Error::fromLastError();
        }
        return D2D1::SizeU(rc.right, rc.bottom);
    }

    auto create_render_target(ID2D1Factory* factory, const HWND m_hwnd, const D2D1_SIZE_U size) -> std::expected<ID2D1HwndRenderTarget*, Win32Error>
    {
        ID2D1HwndRenderTarget* pRenderTargetResult = nullptr;
        const HRESULT result = factory->CreateHwndRenderTarget(
            // 96 DPI keeps drawing units equal to client pixels, which is what GridGeometry uses.
            D2D1::RenderTargetProperties(
                D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(), 96.0f, 96.0f),
            D2D1::HwndRenderTargetProperties(m_hwnd, size),
            &pRenderTargetResult);

        if (FAILED(result))
        {
            return Win32Error::fromHresult(result);
        }
        return pRenderTargetResult;
    }

    auto create_brush(ID2D1HwndRenderTarget* renderTarget, D2D1::ColorF color) -> std::expected<ID2D1SolidColorBrush*, Win32Error>
    {
        ID2D1SolidColorBrush* pBrushResult = nullptr;
        if (const HRESULT result = renderTarget->CreateSolidColorBrush(color, &pBrushResult); FAILED(result))
        {
            return Win32Error::fromHresult(result);
        }
        return pBrushResult;
    }

    auto create_round_cap_style(ID2D1Factory* factory) -> std::expected<ID2D1StrokeStyle*, Win32Error>
    {
        const D2D1_STROKE_STYLE_PROPERTIES properties = D2D1::StrokeStyleProperties(
            D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND);
        ID2D1StrokeStyle* pStyleResult = nullptr;
        if (const HRESULT result = factory->CreateStrokeStyle(properties, nullptr, 0, &pStyleResult); FAILED(result))
        {
            return Win32Error::fromHresult(result);
        }
        return pStyleResult;
    }

    auto initialize_2d_brush_toolkit(D2BrushToolkit* brush_toolkit, HWND m_hwnd) -> std::expected<void, Win32Error>
    {
        TRY_TO_ASSIGN(brush_toolkit->pFactory,
            create_factory());

        auto size_e = get_size_of_window(m_hwnd);
        if (!size_e.has_value())
        {
            return std::unexpected(size_e.error());
        }
        const D2D1_SIZE_U size = size_e.value();

        TRY_TO_ASSIGN(brush_toolkit->pRenderTarget,
            create_render_target(brush_toolkit->pFactory.get(), m_hwnd, size));

        const auto pRenderTarget = brush_toolkit->pRenderTarget.get();

        TRY_TO_ASSIGN(brush_toolkit->roundCapStyle,
            create_round_cap_style(brush_toolkit->pFactory.get()));

        TRY_TO_ASSIGN(brush_toolkit->backgroundBrush,
            create_brush(pRenderTarget, D2D1::ColorF(theme::Background)));

        TRY_TO_ASSIGN(brush_toolkit->cellFillBrush,
            create_brush(pRenderTarget, D2D1::ColorF(theme::CellFill)));

        TRY_TO_ASSIGN(brush_toolkit->gridLineBrush,
            create_brush(pRenderTarget, D2D1::ColorF(theme::GridLine)));

        TRY_TO_ASSIGN(brush_toolkit->crossBrush,
            create_brush(pRenderTarget, D2D1::ColorF(theme::Cross)));

        TRY_TO_ASSIGN(brush_toolkit->naughtBrush,
            create_brush(pRenderTarget, D2D1::ColorF(theme::Naught)));

        TRY_TO_ASSIGN(brush_toolkit->winFillBrush,
            create_brush(pRenderTarget, D2D1::ColorF(theme::WinFill)));

        TRY_TO_ASSIGN(brush_toolkit->lastMoveRingBrush,
            create_brush(pRenderTarget, D2D1::ColorF(theme::LastMove)));

        TRY_TO_ASSIGN(brush_toolkit->hoverRingBrush,
            create_brush(pRenderTarget, D2D1::ColorF(theme::HoverRing)));

        TRY_TO_ASSIGN(brush_toolkit->hoverFillBrush,
            create_brush(pRenderTarget, D2D1::ColorF(theme::HoverFill)));


        return {};
    }
}