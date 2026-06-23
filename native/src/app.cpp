#include "app.h"

#include "explorer_selection.h"
#include "resource.h"
#include "util.h"

#include <shellapi.h>
#include <shlobj.h>

namespace flyfish {

namespace {

QuickLookApp* g_app = nullptr;
constexpr UINT_PTR kSelectionTimer = 42;

bool text_input_has_focus(HWND foreground) {
  DWORD thread_id = GetWindowThreadProcessId(foreground, nullptr);
  GUITHREADINFO info{sizeof(info)};
  if (!GetGUIThreadInfo(thread_id, &info) || !info.hwndFocus) {
    return false;
  }
  const auto cls = window_class_name(info.hwndFocus);
  return cls == L"Edit" || cls.rfind(L"RichEdit", 0) == 0;
}

}

int QuickLookApp::run(HINSTANCE instance, int) {
  instance_ = instance;
  g_app = this;

  OleInitialize(nullptr);
  if (!create_message_window()) {
    return 1;
  }
  preview_.create(instance_);
  tray_.create(hwnd_, instance_);
  install_keyboard_hook();
  SetTimer(hwnd_, kSelectionTimer, 180, nullptr);

  MSG message{};
  while (GetMessageW(&message, nullptr, 0, 0)) {
    TranslateMessage(&message);
    DispatchMessageW(&message);
  }

  uninstall_keyboard_hook();
  tray_.destroy();
  OleUninitialize();
  g_app = nullptr;
  return static_cast<int>(message.wParam);
}

bool QuickLookApp::create_message_window() {
  WNDCLASSW wc{};
  wc.lpfnWndProc = QuickLookApp::wnd_proc;
  wc.hInstance = instance_;
  wc.lpszClassName = L"FlyfishQuickLookAppWindow";
  RegisterClassW(&wc);

  hwnd_ = CreateWindowExW(
    0,
    wc.lpszClassName,
    L"Flyfish QuickLook",
    WS_OVERLAPPEDWINDOW,
    0,
    0,
    0,
    0,
    nullptr,
    nullptr,
    instance_,
    this);
  return hwnd_ != nullptr;
}

void QuickLookApp::install_keyboard_hook() {
  keyboard_hook_ = SetWindowsHookExW(WH_KEYBOARD_LL, QuickLookApp::keyboard_proc, instance_, 0);
}

void QuickLookApp::uninstall_keyboard_hook() {
  if (keyboard_hook_) {
    UnhookWindowsHookEx(keyboard_hook_);
    keyboard_hook_ = nullptr;
  }
}

std::optional<std::filesystem::path> QuickLookApp::current_explorer_selection() const {
  HWND foreground = GetForegroundWindow();
  if (!is_explorer_or_desktop_window(foreground)) {
    return std::nullopt;
  }
  if (text_input_has_focus(foreground)) {
    return std::nullopt;
  }
  return selected_file_from_explorer(foreground);
}

bool QuickLookApp::handle_space_key() {
  if (paused_) {
    return false;
  }
  const auto selected = current_explorer_selection();
  if (!selected) {
    return false;
  }
  preview_.toggle_file(*selected);
  return true;
}

void QuickLookApp::preview_selected_file() {
  const auto selected = current_explorer_selection();
  if (selected) {
    preview_.show_file(*selected);
  }
}

void QuickLookApp::poll_selection() {
  if (!preview_.visible()) {
    return;
  }
  HWND foreground = GetForegroundWindow();
  if (!is_explorer_or_desktop_window(foreground)) {
    preview_.hide();
    return;
  }
  const auto selected = current_explorer_selection();
  if (selected) {
    preview_.refresh_file(*selected);
  }
}

void QuickLookApp::open_startup_folder() {
  PWSTR startup = nullptr;
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Startup, 0, nullptr, &startup)) && startup) {
    ShellExecuteW(hwnd_, L"open", startup, nullptr, nullptr, SW_SHOWNORMAL);
    CoTaskMemFree(startup);
  }
}

LRESULT CALLBACK QuickLookApp::keyboard_proc(int code, WPARAM wparam, LPARAM lparam) {
  if (code == HC_ACTION && g_app && (wparam == WM_KEYDOWN || wparam == WM_SYSKEYDOWN)) {
    const auto* info = reinterpret_cast<KBDLLHOOKSTRUCT*>(lparam);
    const bool plain_space = info->vkCode == VK_SPACE &&
      !(GetAsyncKeyState(VK_CONTROL) & 0x8000) &&
      !(GetAsyncKeyState(VK_MENU) & 0x8000) &&
      !(GetAsyncKeyState(VK_SHIFT) & 0x8000);
    if (plain_space && g_app->handle_space_key()) {
      return 1;
    }
  }
  return CallNextHookEx(nullptr, code, wparam, lparam);
}

LRESULT CALLBACK QuickLookApp::wnd_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
  auto* self = reinterpret_cast<QuickLookApp*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  if (message == WM_NCCREATE) {
    auto* create = reinterpret_cast<CREATESTRUCTW*>(lparam);
    self = reinterpret_cast<QuickLookApp*>(create->lpCreateParams);
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
  }
  return self ? self->handle_message(message, wparam, lparam) : DefWindowProcW(hwnd, message, wparam, lparam);
}

LRESULT QuickLookApp::handle_message(UINT message, WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_COMMAND:
      switch (LOWORD(wparam)) {
        case ID_TRAY_OPEN:
          preview_selected_file();
          return 0;
        case ID_TRAY_PAUSE:
          paused_ = !paused_;
          return 0;
        case ID_TRAY_STARTUP:
          open_startup_folder();
          return 0;
        case ID_TRAY_EXIT:
          DestroyWindow(hwnd_);
          return 0;
        default:
          return 0;
      }
    case WM_TIMER:
      if (wparam == kSelectionTimer) {
        poll_selection();
      }
      return 0;
    case WM_FLYFISH_TRAY:
      if (LOWORD(lparam) == WM_RBUTTONUP || LOWORD(lparam) == WM_CONTEXTMENU) {
        tray_.show_menu(hwnd_, paused_);
      } else if (LOWORD(lparam) == WM_LBUTTONDBLCLK) {
        preview_selected_file();
      }
      return 0;
    case WM_DESTROY:
      KillTimer(hwnd_, kSelectionTimer);
      PostQuitMessage(0);
      return 0;
    default:
      return DefWindowProcW(hwnd_, message, wparam, lparam);
  }
}

}
