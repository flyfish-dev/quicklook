#include "webview_host.h"

#include "util.h"

#include <WebView2EnvironmentOptions.h>
#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <shlwapi.h>
#include <sstream>
#include <wrl/event.h>

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

namespace flyfish {

namespace {

std::wstring json_escape(const std::wstring& value) {
  std::wstringstream out;
  for (wchar_t ch : value) {
    switch (ch) {
      case L'\\': out << L"\\\\"; break;
      case L'"': out << L"\\\""; break;
      case L'\n': out << L"\\n"; break;
      case L'\r': out << L"\\r"; break;
      case L'\t': out << L"\\t"; break;
      default: out << ch; break;
    }
  }
  return out.str();
}

std::wstring extension_of(const std::filesystem::path& path) {
  auto ext = path.extension().wstring();
  if (!ext.empty() && ext[0] == L'.') {
    ext.erase(ext.begin());
  }
  std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
  return ext;
}

std::wstring headers_for(const std::filesystem::path& path) {
  return L"Content-Type: " + mime_type_for_path(path) +
    L"\r\nCache-Control: no-store\r\nAccess-Control-Allow-Origin: https://flyfish-assets.local";
}

}

void WebViewHost::initialize(HWND parent) {
  parent_ = parent;
  if (initialized_) {
    resize();
    return;
  }
  initialized_ = true;
  create_environment(parent);
}

void WebViewHost::create_environment(HWND parent) {
  const auto user_data = executable_dir() / L"webview-profile";
  CreateCoreWebView2EnvironmentWithOptions(
    nullptr,
    user_data.wstring().c_str(),
    nullptr,
    Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
      [this, parent](HRESULT result, ICoreWebView2Environment* environment) -> HRESULT {
        if (FAILED(result) || !environment) {
          MessageBoxW(parent, L"WebView2 environment initialization failed.", L"Flyfish QuickLook", MB_ICONERROR);
          return result;
        }
        create_controller(parent, environment);
        return S_OK;
      }).Get());
}

void WebViewHost::create_controller(HWND parent, ICoreWebView2Environment* environment) {
  environment_ = environment;
  environment->CreateCoreWebView2Controller(
    parent,
    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
      [this](HRESULT result, ICoreWebView2Controller* controller) -> HRESULT {
        if (FAILED(result) || !controller) {
          return result;
        }
        controller_ = controller;
        controller_->get_CoreWebView2(&webview_);
        configure_webview();
        resize();
        const auto url = L"https://flyfish-assets.local/index.html";
        webview_->Navigate(url);
        send_current_file();
        return S_OK;
      }).Get());
}

void WebViewHost::configure_webview() {
  if (!webview_) {
    return;
  }

  ComPtr<ICoreWebView2Settings> settings;
  if (SUCCEEDED(webview_->get_Settings(&settings)) && settings) {
    settings->put_AreDefaultContextMenusEnabled(FALSE);
    settings->put_AreDevToolsEnabled(FALSE);
    settings->put_IsStatusBarEnabled(FALSE);
  }

  ComPtr<ICoreWebView2_3> webview3;
  if (SUCCEEDED(webview_.As(&webview3)) && webview3) {
    webview3->SetVirtualHostNameToFolderMapping(
      L"flyfish-assets.local",
      viewer_assets_dir().wstring().c_str(),
      COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY_CORS);
  }

  webview_->add_NavigationStarting(
    Callback<ICoreWebView2NavigationStartingEventHandler>(
      [](ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs* args) -> HRESULT {
        PWSTR uri = nullptr;
        args->get_Uri(&uri);
        const std::wstring value = uri ? uri : L"";
        CoTaskMemFree(uri);
        const bool allowed = value.rfind(L"https://flyfish-assets.local/", 0) == 0 ||
          value.rfind(L"about:", 0) == 0;
        if (!allowed) {
          args->put_Cancel(TRUE);
        }
        return S_OK;
      }).Get(),
    nullptr);

  webview_->AddWebResourceRequestedFilter(
    L"https://flyfish-file.local/current*",
    COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL);

  webview_->add_WebResourceRequested(
    Callback<ICoreWebView2WebResourceRequestedEventHandler>(
      [this](ICoreWebView2*, ICoreWebView2WebResourceRequestedEventArgs* args) -> HRESULT {
        if (current_file_.empty() || !std::filesystem::is_regular_file(current_file_)) {
          ComPtr<ICoreWebView2WebResourceResponse> response;
          environment_->CreateWebResourceResponse(nullptr, 404, L"Not Found", L"Cache-Control: no-store", &response);
          args->put_Response(response.Get());
          return S_OK;
        }

        try {
          const auto bytes = read_file_bytes(current_file_);
          ComPtr<IStream> stream;
          stream.Attach(SHCreateMemStream(bytes.data(), static_cast<UINT>(bytes.size())));
          ComPtr<ICoreWebView2WebResourceResponse> response;
          environment_->CreateWebResourceResponse(stream.Get(), 200, L"OK", headers_for(current_file_).c_str(), &response);
          args->put_Response(response.Get());
        } catch (...) {
          ComPtr<ICoreWebView2WebResourceResponse> response;
          environment_->CreateWebResourceResponse(nullptr, 500, L"Read Error", L"Cache-Control: no-store", &response);
          args->put_Response(response.Get());
        }
        return S_OK;
      }).Get(),
    nullptr);
}

void WebViewHost::resize() {
  if (!controller_ || !parent_) {
    return;
  }
  RECT bounds{};
  GetClientRect(parent_, &bounds);
  controller_->put_Bounds(bounds);
}

void WebViewHost::preview_file(const std::filesystem::path& path) {
  current_file_ = path;
  send_current_file();
}

std::wstring WebViewHost::file_response_url() const {
  return L"https://flyfish-file.local/current?name=" + json_escape(current_file_.filename().wstring());
}

std::wstring WebViewHost::build_preview_message() const {
  std::error_code ec;
  const auto size = std::filesystem::file_size(current_file_, ec);
  std::wstringstream json;
  json << L"{\"type\":\"preview-file\","
       << L"\"name\":\"" << json_escape(current_file_.filename().wstring()) << L"\","
       << L"\"path\":\"" << json_escape(current_file_.wstring()) << L"\","
       << L"\"extension\":\"" << json_escape(extension_of(current_file_)) << L"\","
       << L"\"size\":" << (ec ? 0 : size) << L","
       << L"\"url\":\"https://flyfish-file.local/current\"}";
  return json.str();
}

void WebViewHost::send_current_file() {
  if (!webview_ || current_file_.empty()) {
    return;
  }
  webview_->PostWebMessageAsJson(build_preview_message().c_str());
}

}
