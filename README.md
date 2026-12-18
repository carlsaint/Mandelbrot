# Win32 Mandelbrot Explorer

An interactive Mandelbrot set explorer built from scratch in C++ using the native **Windows API (Win32 GDI & Common Controls)**. It renders high-speed fractals across multiple CPU cores, supports smooth click-and-drag panning and zooming, and displays live render timing in a status bar.

## Features

* **Fast Multithreaded Rendering**: Uses a dynamic row-stealing worker pool (`std::thread` + `std::atomic`) across all available logical CPU cores, paired with analytical cardioid and period-2 bulb bailout checks.
* **Interactive Navigation**:
  * **Left-Click**: Zoom in 2× and center the clicked point in the window.
  * **Click & Drag**: Smoothly pan around the complex plane with live bitmap shifting and full re-render on release.
  * **Right-Click**: Zoom out 2×.
  * **Mouse Wheel**: Zoom in or out around the cursor position.
  * **Press `R`**: Reset the view back to the default Mandelbrot overview.
* **Adaptive Iteration Detail**: Automatically scales maximum iterations as you zoom deeper into the fractal boundary.
* **Status Bar Telemetry**: Displays render duration (in milliseconds) and active thread count along the bottom of the window.

## Getting Started

### Prerequisites

* Windows OS
* A C++17 (or newer) compiler with Windows API support, such as **MSVC (Visual Studio)** or **MinGW-w64 (`g++`)**.

### Building with MinGW / `g++`

Compile from the command line with optimizations enabled and link the required Windows libraries:

```bash
g++ main.cpp -o mandelbrot.exe -std=c++17 -lgdi32 -lcomctl32 -mwindows -O3
```

### Building with Visual Studio

1. Create a new **Windows Desktop Application** (or empty C++ project with the subsystem set to **Windows** under *Linker → System → SubSystem*).
2. Add your `.cpp` source file to the project.
3. Ensure `NOMINMAX` is defined before `#include <windows.h>` (or added to *C/C++ → Preprocessor → Preprocessor Definitions*) to avoid conflicts with `std::min` and `std::max`.
4. Switch the solution configuration to **Release** for full rendering speed and build (`Ctrl + Shift + B`).

## Notes & Limitations

* **Floating-Point Precision**: Coordinates use 64-bit `double` precision, which stays sharp down to roughly `10⁻¹³` scale before numerical precision limits appear.
* **DPI / Window Resizing**: The canvas automatically adjusts when resizing the window while keeping the status bar anchored at the bottom.

## License

This project is open source—feel free to use, modify, and share it.

<img width="782" height="592" alt="mandlebrot1" src="https://github.com/user-attachments/assets/afc46712-4ede-44f4-bbba-027f093293f9" />

