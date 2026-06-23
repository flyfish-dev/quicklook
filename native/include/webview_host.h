#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <windows.h>
#include <Unknwn.h>
#include <wrl/client.h>
#include <WebView2.h>

namespace flyfish {

class WebViewHost {
public:
  void initialize(HWND parent);
  void resize();
  void preview_file(const std::filesystem::path& path);

private:
  void create_environment(HWND parent);
  void create_controller(HWND parent, ICoreWebView2Environment* environment);
  void configure_webview();
  void send_current_file();
  std::wstring build_preview_message() const;
  std::wstring file_response_url() const;

  HWND parent_ = nullptr;
  Microsoft::WRL::ComPtr<ICoreWebView2Environment> environment_;
  Microsoft::WRL::ComPtr<ICoreWebView2Controller> controller_;
  Microsoft::WRL::ComPtr<ICoreWebView2> webview_;
  std::filesystem::path current_file_;
  bool initialized_ = false;
};

}
