#pragma once

#include <windows.h>
#include <shellapi.h>

namespace flyfish {

class TrayIcon {
public:
  bool create(HWND owner, HINSTANCE instance);
  void destroy();
  void show_menu(HWND owner, bool paused);

private:
  NOTIFYICONDATAW data_{};
  bool created_ = false;
};

}
