#include "startscreen.h"

#include <commctrl.h>

#include <algorithm>

#include "../resource/resource.h"

namespace {

constexpr int ModeIds[3] = { IDC_START_MODE3, IDC_START_MODE4, IDC_START_MODE5 };
constexpr GameMode Modes[3] = { GameMode::ThreeInARow, GameMode::FourInARow, GameMode::FiveInARow };
constexpr const wchar_t* ModeNames[3] = { L"&3 in a row (3 x 3 board)", L"&4 in a row", L"&5 in a row" };

HWND makeChild(const HWND parent, const wchar_t* className, const wchar_t* text, const DWORD style,
               const DWORD exStyle = 0, const int id = 0)
{
    return CreateWindowEx(exStyle, className, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10, parent,
                          reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                          reinterpret_cast<HINSTANCE>(GetWindowLongPtr(parent, GWLP_HINSTANCE)), nullptr);
}

int modeIndex(const GameMode mode)
{
    return static_cast<int>(std::find(std::begin(Modes), std::end(Modes), mode) - std::begin(Modes));
}

}

StartScreen::~StartScreen()
{
    if (m_font) {
        DeleteObject(m_font);
    }
}

bool StartScreen::create(const GameSetup& initial)
{
    m_setup = initial;

    m_heading = makeChild(m_parent, L"STATIC", L"New game", SS_LEFT);
    for (int i = 0; i < 3; i++) {
        // The first radio button starts the group and is the tab stop; the rest follow it.
        const DWORD style = BS_AUTORADIOBUTTON | (i == 0 ? WS_GROUP | WS_TABSTOP : 0);
        m_mode[i] = makeChild(m_parent, L"BUTTON", ModeNames[i], style, 0, ModeIds[i]);
    }
    m_widthLabel = makeChild(m_parent, L"STATIC", L"&Width:", SS_LEFT | WS_GROUP);
    m_width = makeChild(m_parent, L"EDIT", L"", ES_NUMBER | ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE,
                        IDC_START_WIDTH);
    m_widthSpin = makeChild(m_parent, UPDOWN_CLASS, L"", UDS_ALIGNRIGHT | UDS_SETBUDDYINT | UDS_ARROWKEYS | UDS_NOTHOUSANDS, 0, IDC_START_WIDTH_SPIN);
    m_heightLabel = makeChild(m_parent, L"STATIC", L"&Height:", SS_LEFT);
    m_height = makeChild(m_parent, L"EDIT", L"", ES_NUMBER | ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE,
                         IDC_START_HEIGHT);
    m_heightSpin = makeChild(m_parent, UPDOWN_CLASS, L"", UDS_ALIGNRIGHT | UDS_SETBUDDYINT | UDS_ARROWKEYS | UDS_NOTHOUSANDS, 0, IDC_START_HEIGHT_SPIN);
    m_hint = makeChild(m_parent, L"STATIC", L"", SS_LEFT);
    m_humanStarts = makeChild(m_parent, L"BUTTON", L"&I start the game", BS_AUTOCHECKBOX | WS_TABSTOP | WS_GROUP, 0,
                              IDC_START_HUMAN);
    m_go = makeChild(m_parent, L"BUTTON", L"&Start", BS_DEFPUSHBUTTON | WS_TABSTOP, 0, IDC_START_GO);

    for (const HWND control : { m_heading, m_mode[0], m_mode[1], m_mode[2], m_widthLabel, m_width, m_widthSpin,
                                m_heightLabel, m_height, m_heightSpin, m_hint, m_humanStarts, m_go }) {
        if (!control) {
            return false;
        }
    }
    SendMessage(m_widthSpin, UDM_SETBUDDY, reinterpret_cast<WPARAM>(m_width), 0);
    if (m_visible) SendMessage(m_heightSpin, UDM_SETBUDDY, reinterpret_cast<WPARAM>(m_height), 0);
    applySetup();
    layout();
    return true;
}

void StartScreen::applySetup()
{
    const GameRules rules = m_setup.rules();   // clamped
    m_setup.width = rules.width;
    m_setup.height = rules.height;
    const SideRange range = sideRange(m_setup.mode);
    const bool fixedSize = range.min == range.max;

    const int selected = modeIndex(m_setup.mode);
    for (int i = 0; i < 3; i++) {
        SendMessage(m_mode[i], BM_SETCHECK, i == selected ? BST_CHECKED : BST_UNCHECKED, 0);
    }
    for (const HWND spin : { m_widthSpin, m_heightSpin }) {
        SendMessage(spin, UDM_SETRANGE32, range.min, range.max);
    }
    SendMessage(m_widthSpin, UDM_SETPOS32, 0, m_setup.width);
    SendMessage(m_heightSpin, UDM_SETPOS32, 0, m_setup.height);
    for (const HWND control : { m_width, m_widthSpin, m_height, m_heightSpin, m_widthLabel, m_heightLabel }) {
        EnableWindow(control, !fixedSize);
    }
    const std::wstring hint = fixedSize
        ? L"The board is always 3 x 3."
        : L"Board side: " + std::to_wstring(range.min) + L" to " + std::to_wstring(range.max) + L" cells.";
    SetWindowText(m_hint, hint.c_str());
    SendMessage(m_humanStarts, BM_SETCHECK, m_setup.humanStarts ? BST_CHECKED : BST_UNCHECKED, 0);
}

GameSetup StartScreen::read()
{
    for (int i = 0; i < 3; i++) {
        if (SendMessage(m_mode[i], BM_GETCHECK, 0, 0) == BST_CHECKED) {
            m_setup.mode = Modes[i];
        }
    }
    // A typed value that is not a number keeps the previous one.
    BOOL ok = FALSE;
    const UINT width = GetDlgItemInt(m_parent, IDC_START_WIDTH, &ok, FALSE);
    if (ok) {
        m_setup.width = static_cast<int>(std::min(width, 1000u));
    }
    const UINT height = GetDlgItemInt(m_parent, IDC_START_HEIGHT, &ok, FALSE);
    if (ok) {
        m_setup.height = static_cast<int>(std::min(height, 1000u));
    }
    m_setup.humanStarts = SendMessage(m_humanStarts, BM_GETCHECK, 0, 0) == BST_CHECKED;
    applySetup();
    return m_setup;
}

bool StartScreen::onCommand(const WORD id, const WORD code)
{
    for (int i = 0; i < 3; i++) {
        if (id == ModeIds[i]) {
            if (code == BN_CLICKED && Modes[i] != m_setup.mode) {
                // Remember the checkbox, then switch the mode with its default size.
                m_setup.humanStarts = SendMessage(m_humanStarts, BM_GETCHECK, 0, 0) == BST_CHECKED;
                m_setup = withMode(m_setup, Modes[i]);
                applySetup();
            }
            return true;
        }
    }
    return false;
}

void StartScreen::show(const bool visible)
{
    m_visible = visible;
    const int command = visible ? SW_SHOW : SW_HIDE;
    for (const HWND control : { m_heading, m_mode[0], m_mode[1], m_mode[2], m_widthLabel, m_width, m_widthSpin,
                                m_heightLabel, m_height, m_heightSpin, m_hint, m_humanStarts, m_go }) {
        ShowWindow(control, command);
    }
    if (visible) {
        applySetup();
        SetFocus(m_go);
    }
}

void StartScreen::updateFont()
{
    const UINT dpi = GetDpiForWindow(m_parent);
    if (dpi == m_dpi && m_font) {
        return;
    }
    m_dpi = dpi;
    NONCLIENTMETRICS metrics = {};
    metrics.cbSize = sizeof(metrics);
    HFONT font = nullptr;
    if (SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0, dpi)) {
        font = CreateFontIndirect(&metrics.lfMessageFont);
    }
    if (!font) {
        return;
    }
    for (const HWND control : { m_heading, m_mode[0], m_mode[1], m_mode[2], m_widthLabel, m_width, m_widthSpin,
                                m_heightLabel, m_height, m_heightSpin, m_hint, m_humanStarts, m_go }) {
        SendMessage(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    }
    if (m_font) {
        DeleteObject(m_font);
    }
    m_font = font;
}

void StartScreen::layout()
{
    updateFont();
    RECT client;
    GetClientRect(m_parent, &client);
    const int s = static_cast<int>(m_dpi);
    const auto px = [s](const int dip) { return MulDiv(dip, s, 96); };

    const int blockWidth = px(280);
    const int rowHeight = px(24);
    const int gap = px(8);
    const int rows = 1 + 3 + 2 + 1 + 1;   // heading, modes, sizes, hint, checkbox
    const int blockHeight = rows * rowHeight + (rows + 1) * gap + px(32);
    const int left = std::max(px(8), (static_cast<int>(client.right) - blockWidth) / 2);
    int y = std::max(px(8), (static_cast<int>(client.bottom) - blockHeight) / 2);

    const auto place = [&](const HWND control, const int x, const int width, const int height) {
        MoveWindow(control, x, y, width, height, TRUE);
    };

    place(m_heading, left, blockWidth, rowHeight);
    y += rowHeight + gap;
    for (const HWND radio : m_mode) {
        place(radio, left, blockWidth, rowHeight);
        y += rowHeight;
    }
    y += gap;
    const int labelWidth = px(70);
    const int editWidth = px(90);
    place(m_widthLabel, left, labelWidth, rowHeight);
    place(m_width, left + labelWidth, editWidth, rowHeight);
    if (m_visible) SendMessage(m_widthSpin, UDM_SETBUDDY, reinterpret_cast<WPARAM>(m_width), 0);   // re-aligns the arrows (also shows them)
    y += rowHeight + gap;
    place(m_heightLabel, left, labelWidth, rowHeight);
    place(m_height, left + labelWidth, editWidth, rowHeight);
    if (m_visible) SendMessage(m_heightSpin, UDM_SETBUDDY, reinterpret_cast<WPARAM>(m_height), 0);
    y += rowHeight + gap;
    place(m_hint, left, blockWidth, rowHeight);
    y += rowHeight + gap;
    place(m_humanStarts, left, blockWidth, rowHeight);
    y += rowHeight + gap;
    place(m_go, left, px(120), px(32));
}
