

//Internal files
#include "mainwindowlogic.h"

#include "../resource/resource.h"

//Com API
#include <shobjidl.h>

//Shell API
#include <shellapi.h>
#include <commctrl.h>

class MainWindow
{
    std::unique_ptr<MainWindowLogic> mainWindowLogic;
    bool trackingMouse = false;
    void trackMouse();

public:
    MainWindow() : m_hwnd(nullptr), m_menu(nullptr) { }

    static auto CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) -> LRESULT
    {
        MainWindow* pThis = nullptr;

        if (uMsg == WM_NCCREATE)
        {
            const auto pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);
            pThis = static_cast<MainWindow*>(pCreate->lpCreateParams);
            SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
            pThis->m_hwnd = hwnd;
        }
        else
        {
            pThis = reinterpret_cast<MainWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
        }

        if (pThis)
        {
            auto handle_message = pThis->HandleMessage(uMsg, wParam, lParam);
            if (handle_message.has_value())
            {
                return handle_message.value();
            }
            MessageBox(hwnd, handle_message.error().message().c_str(), L"Error", MB_ICONERROR);
            return 0;
        }

        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }

    static auto ClassName() { return L"TicTacToe Window Class"; }

    auto Create(const HINSTANCE hInstance) -> std::expected<void, Win32Error>
    {
        m_menu = LoadMenu(hInstance, MAKEINTRESOURCE(IDR_MENU));
        const HICON hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON));

        WNDCLASS wc = {};

        wc.lpfnWndProc = WindowProc;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.lpszClassName = ClassName();
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);   // no background brush: WM_ERASEBKGND decides
        wc.hIcon = hIcon;

        RegisterClass(&wc);

        m_hwnd = CreateWindowEx(
            0, ClassName(), L"TicTacToe", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
            CW_USEDEFAULT, CW_USEDEFAULT, nullptr, m_menu, GetModuleHandle(nullptr), this
        );

        if (!m_hwnd)
        {
            return Win32Error::fromLastError();
        }

        return {};
    }

    auto Window() const{ return m_hwnd; }

    auto Menu() const{ return m_menu; }

    bool OnStartScreen() const { return mainWindowLogic && mainWindowLogic->OnStartScreen(); }
    void SyncMenu();

    auto HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) -> std::expected<LRESULT, Win32Error>;

private:
    HWND m_hwnd;
    HMENU m_menu;
};

void MainWindow::trackMouse()
{
    TRACKMOUSEEVENT t = {};
    t.cbSize = sizeof(TRACKMOUSEEVENT);
    t.dwFlags = TME_LEAVE;
    t.hwndTrack = m_hwnd;
    t.dwHoverTime = HOVER_DEFAULT;
    const bool mouseTrackRegistration = TrackMouseEvent(&t);
    if (!mouseTrackRegistration) {
        throw GetLastError();
    }
    trackingMouse = true;
}

// Greys out "New" (back to the start screen) while the start screen is showing.
void MainWindow::SyncMenu()
{
    const bool playing = !OnStartScreen();
    const UINT enabled = MF_BYCOMMAND | (playing ? MF_ENABLED : MF_GRAYED);
    EnableMenuItem(m_menu, ID_FILE_NEW, enabled);
}

BOOL CALLBACK AboutProcHandler(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
            {
                EndDialog(hwndDlg, wParam);
                return TRUE;
            }
        case ID_VISIT_WEBSITE:
            {
                ShellExecute(NULL, L"open", L"https://www.bogolyandras.com", NULL, NULL, SW_SHOWNORMAL);
                return TRUE;
            }
        }
        return TRUE;
    case WM_CLOSE:
        EndDialog(hwndDlg, wParam);
        return TRUE;
    default:
        return FALSE;
    }
}

auto MainWindow::HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) -> std::expected<LRESULT, Win32Error>
{
    // Messages sent while the child controls are being created (inside WM_CREATE) arrive before
    // the logic object exists.
    if (!mainWindowLogic && uMsg != WM_CREATE)
    {
        return DefWindowProc(m_hwnd, uMsg, wParam, lParam);
    }
    switch (uMsg)
    {
    case WM_CREATE:
        {
            auto main_window_logic = MainWindowLogic::Create(m_hwnd);
            if (!main_window_logic.has_value())
            {
                return std::unexpected(main_window_logic.error());
            }
            mainWindowLogic = std::move(*main_window_logic);
            SyncMenu();
        }
        return 0;
    case WM_CLOSE:
        DestroyWindow(m_hwnd);
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
            case ID_FILE_EXIT:
                DestroyWindow(m_hwnd);
                return 0;
            case ID_FILE_NEW:
                mainWindowLogic->OnBackToMenu();
                SyncMenu();
                return 0;
            case ID_HELP_ABOUT:
                DialogBox(GetModuleHandle(nullptr), MAKEINTRESOURCE(IDD_ABOUT), m_hwnd, (DLGPROC)AboutProcHandler);
                return 0;
            case IDC_START_GO:
            case IDOK:
                if (mainWindowLogic->OnStartScreen()) {
                    mainWindowLogic->OnStartGame();
                    SyncMenu();
                }
                return 0;
            default:
                if (mainWindowLogic->OnStartScreenCommand(LOWORD(wParam), HIWORD(wParam))) {
                    return 0;
                }
                return DefWindowProc(m_hwnd, uMsg, wParam, lParam);
        }
    case WM_DESTROY:
        mainWindowLogic.release();
        PostQuitMessage(0);
        return 0;
    case WM_ERASEBKGND:
        return mainWindowLogic->OnEraseBackground(reinterpret_cast<HDC>(wParam)) ? 1 : 0;
    case DM_GETDEFID:
        return mainWindowLogic->OnStartScreen() ? MAKELONG(IDC_START_GO, DC_HASDEFID) : 0;
    case WM_PAINT:
        mainWindowLogic->OnPaint();
        return 0;
    case WM_SIZE:
        mainWindowLogic->OnResize();
        return 0;
    case WM_KEYDOWN:
        switch (wParam)
        {
        case VK_LEFT:
            mainWindowLogic->OnKeyPressLeft();
            break;
        case VK_RIGHT:
            mainWindowLogic->OnKeyPressRight();
            break;
        case VK_DOWN:
            mainWindowLogic->OnKeyPressDown();
            break;
        case VK_UP:
            mainWindowLogic->OnKeyPressUp();
            break;
        case VK_RETURN:
        case VK_SPACE:
            mainWindowLogic->OnKeyPressPlace();
            break;
        default:
            return DefWindowProc(m_hwnd, uMsg, wParam, lParam);
        }

        if (!mainWindowLogic->OnStartScreen()) InvalidateRect(m_hwnd, nullptr, TRUE);
        return 0;

    case WM_LBUTTONUP:
        {
            const int xPos = GET_X_LPARAM(lParam);
            const int yPos = GET_Y_LPARAM(lParam);
            mainWindowLogic->OnMouseClick(xPos, yPos);
        }
        if (!mainWindowLogic->OnStartScreen()) InvalidateRect(m_hwnd, nullptr, TRUE);
        return 0;
    case WM_MOUSEMOVE:
        if (!trackingMouse) {
            trackMouse();
        }
        {
            const int xPos = GET_X_LPARAM(lParam);
            const int yPos = GET_Y_LPARAM(lParam);
            mainWindowLogic->OnMouseMove(xPos, yPos);
        }
        if (!mainWindowLogic->OnStartScreen()) InvalidateRect(m_hwnd, nullptr, TRUE);
        return 0;
    case WM_MOUSELEAVE:
        trackingMouse = false;
        mainWindowLogic->OnMouseMove(-1, -1);
        if (!mainWindowLogic->OnStartScreen()) InvalidateRect(m_hwnd, nullptr, TRUE);
        return 0;
    default:
        return DefWindowProc(m_hwnd, uMsg, wParam, lParam);
    }
    return TRUE;
}

int WINAPI wWinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR pCmdLine,
    _In_ int nCmdShow)
{
    INITCOMMONCONTROLSEX icc = {};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_STANDARD_CLASSES | ICC_UPDOWN_CLASS;
    if (!InitCommonControlsEx(&icc))
    {
        MessageBox(nullptr, L"Could not initialize common controls", L"Error", MB_ICONERROR);
        return -1;
    }

    MainWindow mainWindow;

    if (auto mainWindowCreationResult = mainWindow.Create(hInstance); !mainWindowCreationResult.has_value())
    {
        MessageBox(nullptr,
            mainWindowCreationResult.error().message().c_str(),
            L"Window creation failed",
            MB_ICONERROR);
        return -1;
    }

    ShowWindow(mainWindow.Window(), nCmdShow);

    const HACCEL hAccel = LoadAccelerators(hInstance, MAKEINTRESOURCE(MENU_ACCELERATOR));

    MSG msg = {};
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (mainWindow.OnStartScreen() && IsDialogMessage(mainWindow.Window(), &msg))
        {
            continue;
        }
        if (!TranslateAccelerator(
            mainWindow.Window(),
            hAccel,
            &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return 0;
}
