// Mandelbrot.cpp : Defines the entry point for the application.
//
#define NOMINMAX
#include <windows.h>
#include <windowsx.h> // Required for GET_X_LPARAM and GET_Y_LPARAM
#include <thread>
#include <atomic>
#include <vector>
#include <commctrl.h>
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include "framework.h"
#include "Mandelbrot.h"

#define MAX_LOADSTRING 100

void RenderMandelbrot(int width, int height);
void ScreenToComplex(int px, int py, double& re, double& im);
void ZoomAtPoint(HWND hwnd, int mouseX, int mouseY, double zoomFactor);

#pragma comment(lib, "comctl32.lib")
HWND g_hStatus = NULL;


// Global Variables:
HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar text
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name

// Global buffer to hold pixel data (0x00RRGGBB format)
std::vector<uint32_t> g_pixels;
int g_width = 800;
int g_height = 600;

// View state: center of the screen in the complex plane & horizontal span
double g_centerRe = -0.6;
double g_centerIm = 0.0;
double g_scale = 3.2; // Total width across the complex plane

bool g_isMouseDown = false;
bool g_isDragging = false;
POINT g_dragStart = { 0, 0 };      // Where the mouse button was first pressed
POINT g_dragOffset = { 0, 0 };     // Current pixel offset while dragging
double g_dragStartRe = 0.0;        // Center coordinates when the drag began
double g_dragStartIm = 0.0;

// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // TODO: Place code here.

    // Initialize global strings
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MANDELBROT, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);

    // Perform application initialization:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MANDELBROT));

    MSG msg;

    // Main message loop:
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int) msg.wParam;
}



//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MANDELBROT));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MANDELBROT);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   FUNCTION: InitInstance(HINSTANCE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // Store instance handle in our global variable

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, CW_USEDEFAULT, g_width, g_height, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE: Processes messages for the main window.
//
//  WM_COMMAND  - process the application menu
//  WM_PAINT    - Paint the main window
//  WM_DESTROY  - post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE: {
        g_hStatus = CreateWindowExW(
            0, STATUSCLASSNAMEW, NULL,
            WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
            0, 0, 0, 0, hWnd, (HMENU)101,
            GetModuleHandle(NULL), NULL
        );
        return 0;
    }
    case WM_SIZE: {
        // Ignore resizing when the window is minimized
        if (wParam == SIZE_MINIMIZED) return 0;

        int clientWidth = LOWORD(lParam);
        int clientHeight = HIWORD(lParam);
        int barHeight = 0;

        if (g_hStatus) {
            // Tell the status bar to resize itself to the new window width
            SendMessageW(g_hStatus, WM_SIZE, 0, 0);

            // Measure its actual height after resizing
            RECT rcStatus = {};
            GetWindowRect(g_hStatus, &rcStatus);
            barHeight = rcStatus.bottom - rcStatus.top;
        }

        g_width = clientWidth;
        g_height = (std::max)(1, clientHeight - barHeight);

        if (g_width > 0 && g_height > 0) {
            RenderMandelbrot(g_width, g_height);
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONDOWN: {
        g_isMouseDown = true;
        g_isDragging = false;
        g_dragStart = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        g_dragOffset = { 0, 0 };
        g_dragStartRe = g_centerRe;
        g_dragStartIm = g_centerIm;

        // Keep receiving mouse events even if the cursor leaves the window during a drag
        SetCapture(hWnd);
        return 0;
    }

    case WM_MOUSEMOVE: {
        if (!g_isMouseDown) return 0;

        int curX = GET_X_LPARAM(lParam);
        int curY = GET_Y_LPARAM(lParam);
        int dx = curX - g_dragStart.x;
        int dy = curY - g_dragStart.y;

        // Only treat as a drag once the mouse moves more than 4 pixels
        // (prevents shaky clicks from accidentally triggering a pan)
        if (!g_isDragging && (abs(dx) > 4 || abs(dy) > 4)) {
            g_isDragging = true;
            SetCursor(LoadCursor(NULL, IDC_SIZEALL)); // Four-way move cursor
        }

        if (g_isDragging) {
            g_dragOffset = { dx, dy };
            InvalidateRect(hWnd, NULL, FALSE); // Redraw shifted image immediately
        }
        return 0;
    }

    case WM_LBUTTONUP: {
        if (!g_isMouseDown) return 0;

        ReleaseCapture();
        g_isMouseDown = false;
        SetCursor(LoadCursor(NULL, IDC_CROSS)); // Restore crosshair cursor

        if (g_isDragging) {
            // Convert the pixel drag distance into complex-plane movement
            double aspect = static_cast<double>(g_height) / g_width;
            double stepRe = g_scale / g_width;
            double stepIm = (g_scale * aspect) / g_height;

            // Subtract offset because dragging right pulls the left side into view
            g_centerRe = g_dragStartRe - g_dragOffset.x * stepRe;
            g_centerIm = g_dragStartIm - g_dragOffset.y * stepIm;

            g_isDragging = false;
            g_dragOffset = { 0, 0 };

            // Render the newly positioned fractal at full resolution
            RenderMandelbrot(g_width, g_height);
            InvalidateRect(hWnd, NULL, FALSE);
        }
        else {
            // It was a stationary click, so perform your normal center-zoom
            ZoomAtPoint(hWnd, g_dragStart.x, g_dragStart.y, 0.5);
        }
        return 0;
    }

    case WM_RBUTTONDOWN: {
        // Right-click: Zoom out 2x at cursor
        ZoomAtPoint(hWnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), 2.0);
        return 0;
    }
    case WM_MOUSEWHEEL: {
        // Mouse wheel coordinates are in screen space, convert to client space
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        ScreenToClient(hWnd, &pt);

        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        double factor = (delta > 0) ? 0.75 : 1.3333; // Scroll up = zoom in, down = out
        ZoomAtPoint(hWnd, pt.x, pt.y, factor);
        return 0;
    }
    case WM_KEYDOWN: {
        // Press 'R' to reset view
        if (wParam == 'R') {
            g_centerRe = -0.6;
            g_centerIm = 0.0;
            g_scale = 3.2;
            RenderMandelbrot(g_width, g_height);
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // Parse the menu selections:
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            // 1. Get the Device Context for the window
            HDC hdc = BeginPaint(hWnd, &ps);

            if (!g_pixels.empty()) {
                BITMAPINFO bmi = {};
                bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
                bmi.bmiHeader.biWidth = g_width;
                bmi.bmiHeader.biHeight = -g_height; // Negative = top-down image
                bmi.bmiHeader.biPlanes = 1;
                bmi.bmiHeader.biBitCount = 32;      // 32-bit RGB (4 bytes per pixel)
                bmi.bmiHeader.biCompression = BI_RGB;

                // Blast the entire pixel buffer to the window in one call
                SetDIBitsToDevice(
                    hdc,
                    0, 0, g_width, g_height,
                    0, 0, 0, g_height,
                    g_pixels.data(),
                    &bmi,
                    DIB_RGB_COLORS
                );
            }
            EndPaint(hWnd, &ps);
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Message handler for about box.
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

// Draws the Mandelbrot fractal quickly by splitting the screen across all available CPU cores.
// For each pixel, it first checks if the point sits inside the large central black shapes so it can skip the math early.
// Otherwise, it runs a fast math loop to see if the numbers stay small (colored black) or shoot off to infinity (colored based on escape speed).
// Finally, it measures how long the drawing took and updates the status bar at the bottom of the window.
void RenderMandelbrot(int width, int height) {
    // Guard against invalid dimensions (e.g., if the window is collapsed to 0 pixels).
    if (width <= 0 || height <= 0) return;

    // Immediately show "Rendering..." in the status bar before the CPU gets busy.
    // UpdateWindow forces Windows to paint the text right away instead of waiting until after the render finishes.
    if (g_hStatus) {
        SendMessageW(g_hStatus, SB_SETTEXTW, 0, (LPARAM)L"Rendering...");
        UpdateWindow(g_hStatus);
    }

    // Start a high-precision stopwatch to measure total render time.
    auto startTime = std::chrono::high_resolution_clock::now();

    // Ensure the flat 1D pixel buffer matches the total number of screen pixels.
    // Stored in row-major order: index = (y * width) + x.
    g_pixels.resize(width * height);

    // Dynamically scale the maximum iteration limit based on zoom depth:
    // - (g_scale / 3.2) represents the fraction of the original view width currently visible.
    // - -std::log2(...) calculates how many 2x zoom levels deep we are.
    // - Adding 60 extra iterations per 2x zoom preserves intricate boundary detail at deep magnifications,
    //   while std::max prevents lowering iterations below 256 when zooming out past the default view.
    int maxIter = 256 + static_cast<int>((std::max)(0.0, -std::log2(g_scale / 3.2)) * 60.0);

    // Calculate the window's aspect ratio so the fractal isn't stretched vertically or horizontally.
    double aspect = static_cast<double>(height) / width;

    // Determine the top-left corner of the viewport on the complex plane:
    // - Real axis (horizontal) spans [g_centerRe - g_scale/2, g_centerRe + g_scale/2]
    // - Imaginary axis (vertical) is scaled by aspect ratio to keep pixels square.
    double minRe = g_centerRe - g_scale * 0.5;
    double minIm = g_centerIm - (g_scale * aspect) * 0.5;

    // Pre-calculate the complex-plane distance between adjacent pixels.
    // Doing this once outside the loops avoids expensive divisions inside millions of pixel iterations.
    double stepRe = g_scale / width;
    double stepIm = (g_scale * aspect) / height;

    // Shared atomic row counter for dynamic load balancing across CPU threads.
    // Whenever a thread finishes a row, it safely claims the next unclaimed row number.
    std::atomic<int> nextRow(0);

    // Worker lambda function executed simultaneously by each CPU thread.
    auto worker = [&]() {
        while (true) {
            // Atomically claim the next row 'y' and increment the counter for other threads.
            int y = nextRow.fetch_add(1, std::memory_order_relaxed);

            // Stop this worker once all rows have been claimed.
            if (y >= height) break;

            // Map the current pixel row 'y' to its imaginary coordinate 'c_im', and pre-square it.
            double c_im = minIm + y * stepIm;
            double c_im2 = c_im * c_im;

            // Iterate over every column (x = left to right) in the claimed row.
            for (int x = 0; x < width; ++x) {
                // Map the current pixel column 'x' to its real coordinate 'c_re'.
                double c_re = minRe + x * stepRe;

                // OPTIMIZATION 1: Analytical Cardioid and Period-2 Bulb Bailout.
                // The main heart-shaped body (cardioid) and the large circle to its left (period-2 bulb)
                // are mathematically guaranteed to never escape. Testing these two formulas first lets us
                // immediately color those pixels black without wasting hundreds of loop iterations.
                double q = (c_re - 0.25) * (c_re - 0.25) + c_im2;
                if (q * (q + (c_re - 0.25)) <= 0.25 * c_im2 ||
                    (c_re + 1.0) * (c_re + 1.0) + c_im2 <= 0.0625) {
                    g_pixels[y * width + x] = 0x00000000;
                    continue;
                }

                // OPTIMIZATION 2: Optimized Escape-Time Loop.
                // Store z_re^2 and z_im^2 in variables so each iteration only needs 3 multiplications
                // instead of 4, while avoiding slow square-root calls by checking |z|^2 <= 4.0.
                double z_re = 0.0, z_im = 0.0;
                double z_re2 = 0.0, z_im2 = 0.0;
                int iter = 0;

                while (z_re2 + z_im2 <= 4.0 && iter < maxIter) {
                    z_im = 2.0 * z_re * z_im + c_im;
                    z_re = z_re2 - z_im2 + c_re;
                    z_re2 = z_re * z_re;
                    z_im2 = z_im * z_im;
                    ++iter;
                }

                // Default color is black (0x00000000) for points that never escaped (inside the Mandelbrot set).
                uint32_t color = 0x00000000;

                // If the point escaped early (iter < maxIter), map its escape speed to an RGB color.
                if (iter < maxIter) {
                    // Multiply 'iter' by different primes and wrap around 255 (% 256) to create
                    // contrasting color bands across the red, green, and blue channels.
                    uint8_t r = (iter * 9) % 256;
                    uint8_t g = (iter * 2) % 256;
                    uint8_t b = (iter * 15) % 256;

                    // Pack the 8-bit R, G, and B channels into a single 32-bit integer (0x00RRGGBB)
                    // matching Windows' 32-bit BI_RGB bitmap memory layout.
                    color = (r << 16) | (g << 8) | b;
                }

                // Write the final pixel color directly into the 1D buffer at (x, y).
                // Each thread writes to its own distinct row 'y', so no mutex locking is needed.
                g_pixels[y * width + x] = color;
            }
        }
        };

    // Detect how many logical CPU cores are available (falling back to 1 if detection fails).
    unsigned int numThreads = (std::max)(1u, std::thread::hardware_concurrency());

    // Spawn worker threads to process rows in parallel.
    std::vector<std::thread> threads;
    threads.reserve(numThreads);
    for (unsigned int i = 0; i < numThreads; ++i) {
        threads.emplace_back(worker);
    }

    // Wait for all worker threads to finish rendering their rows before continuing.
    for (auto& t : threads) {
        t.join();
    }

    // Stop the stopwatch and calculate total elapsed time in milliseconds.
    auto endTime = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(endTime - startTime).count();

    // Format the elapsed time and thread count, then display it in the bottom status bar.
    if (g_hStatus) {
        wchar_t msg[64];
        swprintf_s(msg, L"Rendered in %.2f ms (%u threads)", ms, numThreads);
        SendMessageW(g_hStatus, SB_SETTEXTW, 0, (LPARAM)msg);
    }
}


// Helper: Convert screen pixel coordinates to complex plane coordinates
void ScreenToComplex(int px, int py, double& re, double& im) {
    double aspect = static_cast<double>(g_height) / g_width;
    double minRe = g_centerRe - g_scale * 0.5;
    double minIm = g_centerIm - (g_scale * aspect) * 0.5;

    re = minRe + (static_cast<double>(px) / g_width) * g_scale;
    im = minIm + (static_cast<double>(py) / g_height) * (g_scale * aspect);
}

// Moves the clicked point to the exact center of the window and zooms
void ZoomAtPoint(HWND hwnd, int mouseX, int mouseY, double zoomFactor) {
    // 1. Find the complex coordinates at the clicked pixel
    double clickedRe, clickedIm;
    ScreenToComplex(mouseX, mouseY, clickedRe, clickedIm);

    // 2. Move that point directly to the center of the view
    g_centerRe = clickedRe;
    g_centerIm = clickedIm;

    // 3. Apply the zoom scale
    g_scale *= zoomFactor;

    // 4. Re-render and trigger a window repaint
    RenderMandelbrot(g_width, g_height);
    InvalidateRect(hwnd, NULL, FALSE);
}