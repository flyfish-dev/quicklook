#pragma once

#include "preview_window.h"
#include "tray.h"

#include <optional>
#include <filesystem>
#include <windows.h>

namespace flyfish {

class QuickLookApp {
public:
  int run(HINSTANCE instance, int show_command);
  bool handle_space_key();

private:
  static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam);
  static LRESULT CALLBACK keyboard_proc(int code, WPARAM wparam, LPARAM lparam);
  LRESULT handle_message(UINT message, WPARAM wparam, LPARAM lparam);

  bool create_message_window();
  void install_keyboard_hook();
  void uninstall_keyboard_hook();
  void preview_selected_file();
  void poll_selection();
  void open_startup_folder();
  std::optional<std::filesystem::path> current_explorer_selection() const;

  HINSTANCE instance_ = nullptr;
  HWND hwnd_ = nullptr;
  HHOOK keyboard_hook_ = nullptr;
  bool paused_ = false;
  TrayIcon tray_;
  PreviewWindow preview_;
};

}
