#include "explorer_selection.h"

#include <Unknwn.h>
#include <oaidl.h>
#include <oleauto.h>
#include <exdisp.h>
#include <shldisp.h>
#include <shlobj.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

namespace flyfish {

namespace {

bool hwnd_matches(HWND candidate, HWND foreground) {
  if (!candidate || !foreground) {
    return false;
  }
  return candidate == foreground || IsChild(candidate, foreground) || IsChild(foreground, candidate);
}

std::optional<std::filesystem::path> path_from_folder_items(FolderItems* items) {
  long count = 0;
  if (!items || FAILED(items->get_Count(&count)) || count <= 0) {
    return std::nullopt;
  }

  VARIANT index;
  VariantInit(&index);
  index.vt = VT_I4;
  index.lVal = 0;

  ComPtr<FolderItem> item;
  if (FAILED(items->Item(index, &item)) || !item) {
    return std::nullopt;
  }

  BSTR raw_path = nullptr;
  if (FAILED(item->get_Path(&raw_path)) || !raw_path) {
    return std::nullopt;
  }

  std::wstring selected(raw_path, SysStringLen(raw_path));
  SysFreeString(raw_path);
  if (selected.empty()) {
    return std::nullopt;
  }

  std::error_code ec;
  if (!std::filesystem::is_regular_file(selected, ec)) {
    return std::nullopt;
  }
  return std::filesystem::path(selected);
}

std::optional<std::filesystem::path> selected_from_dispatch(IDispatch* dispatch) {
  if (!dispatch) {
    return std::nullopt;
  }

  ComPtr<IShellFolderViewDual> view;
  if (FAILED(dispatch->QueryInterface(IID_PPV_ARGS(&view))) || !view) {
    return std::nullopt;
  }

  ComPtr<FolderItems> selected;
  if (FAILED(view->SelectedItems(&selected)) || !selected) {
    return std::nullopt;
  }
  return path_from_folder_items(selected.Get());
}

}

std::optional<std::filesystem::path> selected_file_from_explorer(HWND foreground) {
  ComPtr<IShellWindows> shell_windows;
  if (FAILED(CoCreateInstance(CLSID_ShellWindows, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&shell_windows))) || !shell_windows) {
    return std::nullopt;
  }

  long count = 0;
  if (FAILED(shell_windows->get_Count(&count))) {
    return std::nullopt;
  }

  for (long index_value = 0; index_value < count; index_value += 1) {
    VARIANT index;
    VariantInit(&index);
    index.vt = VT_I4;
    index.lVal = index_value;

    ComPtr<IDispatch> dispatch;
    if (FAILED(shell_windows->Item(index, &dispatch)) || !dispatch) {
      continue;
    }

    ComPtr<IWebBrowserApp> browser;
    if (FAILED(dispatch->QueryInterface(IID_PPV_ARGS(&browser))) || !browser) {
      continue;
    }

    SHANDLE_PTR hwnd_value = 0;
    if (FAILED(browser->get_HWND(&hwnd_value))) {
      continue;
    }

    if (!hwnd_matches(reinterpret_cast<HWND>(hwnd_value), foreground)) {
      continue;
    }

    ComPtr<IDispatch> document;
    if (FAILED(browser->get_Document(&document)) || !document) {
      continue;
    }

    if (auto selected = selected_from_dispatch(document.Get())) {
      return selected;
    }
  }

  return std::nullopt;
}

}
