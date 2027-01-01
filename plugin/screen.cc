#if defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__)
#include <CoreGraphics/CoreGraphics.h>
#endif

// The size of the main screen in the units of the window. False where it is not known.
bool ScreenSize(double* w, double* h) {
#if defined(_WIN32)
  RECT r;
  if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &r, 0)) return false;
  *w = r.right - r.left; *h = r.bottom - r.top;
  return true;
#elif defined(__APPLE__)
  CGDisplayModeRef mode = CGDisplayCopyDisplayMode(CGMainDisplayID());
  if (!mode) return false;
  *w = double(CGDisplayModeGetPixelWidth(mode)); *h = double(CGDisplayModeGetPixelHeight(mode));
  CGDisplayModeRelease(mode);
  return true;
#else
  return false;
#endif
}
