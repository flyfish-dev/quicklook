#include "preview_window.h"

#include <algorithm>
#include <dwmapi.h>

namespace flyfish {

bool PreviewWindow::create(HINSTANCE instance) {
  instance_ = instance;
  WNDCLASSW wc{};
  wc.lpfnWndProc = PreviewWindow::wnd_proc;
  wc.hInstance = instance;
  wc.lpszClassName = L"FlyfishQuickLookPreviewWindow";
  wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  RegisterClassW(&wc);

  hwnd_ = CreateWindowExW(
    WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
    wc.lpszClassName,
    L"Flyfish QuickLook",
    WS_POPUP | WS_THICKFRAME,
    CW_USEDEFAULT,
    CW_USEDEFAULT,
    980,
    720,
    nullptr,
    nullptr,
    instance,
    this);

  if (!hwnd_) {
    return false;
  }

  const MARGINS margins{1, 1, 1, 1};
  DwmExtendFrameIntoClientArea(hwnd_, &margins);
  webview_.initialize(hwnd_);
  return true;
}

void PreviewWindow::show_file(const std::filesystem::path& file) {
  if (!hwnd_) {
    return;
  }
  current_file_ = file;
  position_near_foreground();
  ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
  SetWindowPos(hwnd_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
  webview_.preview_file(file);
}

void PreviewWindow::hide() {
  if (hwnd_) {
    ShowWindow(hwnd_, SW_HIDE);
  }
}

void PreviewWindow::toggle_file(const std::filesystem::path& file) {
  if (visible() && std::filesystem::equivalent(current_file_, file)) {
    hide();
    return;
  }
  show_file(file);
}

void PreviewWindow::refresh_file(const std::filesystem::path& file) {
  if (!visible() || file.empty()) {
    return;
  }
  std::error_code ec;
  if (!current_file_.empty() && std::filesystem::equivalent(current_file_, file, ec)) {
    return;
  }
  show_file(file);
}

bool PreviewWindow::visible() const {
  return hwnd_ && IsWindowVisible(hwnd_);
}

void PreviewWindow::position_near_foreground() {
  HWND foreground = GetForegroundWindow();
  HMONITOR monitor = MonitorFromWindow(foreground ? foreground : hwnd_, MONITOR_DEFAULTTONEAREST);
  MONITORINFO info{sizeof(info)};
  GetMonitorInfoW(monitor, &info);
  const int work_width = static_cast<int>(info.rcWork.right - info.rcWork.left);
  const int work_height = static_cast<int>(info.rcWork.bottom - info.rcWork.top);
  const int width = std::min(1120, work_width - 120);
  const int height = std::min(760, work_height - 100);
  const int x = info.rcWork.left + ((info.rcWork.right - info.rcWork.left) - width) / 2;
  const int y = info.rcWork.top + ((info.rcWork.bottom - info.rcWork.top) - height) / 2;
  SetWindowPos(hwnd_, HWND_TOPMOST, x, y, width, height, SWP_NOACTIVATE);
}

LRESULT CALLBACK PreviewWindow::wnd_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
  auto* self = reinterpret_cast<PreviewWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  if (message == WM_NCCREATE) {
    auto* create = reinterpret_cast<CREATESTRUCTW*>(lparam);
    self = reinterpret_cast<PreviewWindow*>(create->lpCreateParams);
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
  }
  return self ? self->handle_message(message, wparam, lparam) : DefWindowProcW(hwnd, message, wparam, lparam);
}

LRESULT PreviewWindow::handle_message(UINT message, WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_SIZE:
      webview_.resize();
      return 0;
    case WM_ACTIVATE:
      if (LOWORD(wparam) == WA_INACTIVE) {
        hide();
      }
      return 0;
    case WM_CLOSE:
      hide();
      return 0;
    default:
      return DefWindowProcW(hwnd_, message, wparam, lparam);
  }
}

}
