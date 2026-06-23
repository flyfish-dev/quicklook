#pragma once

#include "webview_host.h"

#include <filesystem>
#include <windows.h>

namespace flyfish {

class PreviewWindow {
public:
  bool create(HINSTANCE instance);
  void show_file(const std::filesystem::path& file);
  void hide();
  void toggle_file(const std::filesystem::path& file);
  void refresh_file(const std::filesystem::path& file);
  bool visible() const;
  const std::filesystem::path& current_file() const { return current_file_; }

private:
  static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam);
  LRESULT handle_message(UINT message, WPARAM wparam, LPARAM lparam);
  void position_near_foreground();

  HINSTANCE instance_ = nullptr;
  HWND hwnd_ = nullptr;
  WebViewHost webview_;
  std::filesystem::path current_file_;
};

}
