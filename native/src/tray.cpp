#include "tray.h"

#include "resource.h"

#include <shellapi.h>

namespace flyfish {

bool TrayIcon::create(HWND owner, HINSTANCE instance) {
  data_ = {};
  data_.cbSize = sizeof(data_);
  data_.hWnd = owner;
  data_.uID = 1;
  data_.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
  data_.uCallbackMessage = WM_FLYFISH_TRAY;
  data_.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
  wcscpy_s(data_.szTip, L"Flyfish QuickLook");
  created_ = Shell_NotifyIconW(NIM_ADD, &data_) == TRUE;
  if (created_) {
    data_.uVersion = NOTIFYICON_VERSION_4;
    Shell_NotifyIconW(NIM_SETVERSION, &data_);
  }
  return created_;
}

void TrayIcon::destroy() {
  if (created_) {
    Shell_NotifyIconW(NIM_DELETE, &data_);
    created_ = false;
  }
}

void TrayIcon::show_menu(HWND owner, bool paused) {
  POINT point{};
  GetCursorPos(&point);
  HMENU menu = CreatePopupMenu();
  AppendMenuW(menu, MF_STRING, ID_TRAY_OPEN, L"Preview selected file");
  AppendMenuW(menu, MF_STRING | (paused ? MF_CHECKED : 0), ID_TRAY_PAUSE, L"Pause Space preview");
  AppendMenuW(menu, MF_STRING, ID_TRAY_STARTUP, L"Open Startup folder");
  AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
  AppendMenuW(menu, MF_STRING, ID_TRAY_EXIT, L"Exit");
  SetForegroundWindow(owner);
  TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_LEFTALIGN, point.x, point.y, 0, owner, nullptr);
  DestroyMenu(menu);
}

}
