#include "util.h"

#include <algorithm>
#include <fstream>
#include <shlwapi.h>
#include <stdexcept>

namespace flyfish {

std::filesystem::path executable_dir() {
  wchar_t buffer[MAX_PATH]{};
  GetModuleFileNameW(nullptr, buffer, MAX_PATH);
  return std::filesystem::path(buffer).parent_path();
}

std::filesystem::path viewer_assets_dir() {
  return executable_dir() / L"viewer-assets";
}

std::wstring quote(const std::wstring& value) {
  return L"\"" + value + L"\"";
}

std::string to_utf8(const std::wstring& value) {
  if (value.empty()) return {};
  const int size = WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
  std::string result(size, '\0');
  WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), result.data(), size, nullptr, nullptr);
  return result;
}

std::wstring from_utf8(const std::string& value) {
  if (value.empty()) return {};
  const int size = MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), nullptr, 0);
  std::wstring result(size, L'\0');
  MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), result.data(), size);
  return result;
}

std::wstring file_uri(const std::filesystem::path& path) {
  std::wstring value = std::filesystem::absolute(path).wstring();
  std::replace(value.begin(), value.end(), L'\\', L'/');
  if (value.rfind(L"//", 0) == 0) {
    return L"file:" + value;
  }
  return L"file:///" + value;
}

std::wstring mime_type_for_path(const std::filesystem::path& path) {
  const auto ext = path.extension().wstring();
  if (ext == L".pdf") return L"application/pdf";
  if (ext == L".png") return L"image/png";
  if (ext == L".jpg" || ext == L".jpeg") return L"image/jpeg";
  if (ext == L".gif") return L"image/gif";
  if (ext == L".webp") return L"image/webp";
  if (ext == L".svg") return L"image/svg+xml";
  if (ext == L".mp4") return L"video/mp4";
  if (ext == L".webm") return L"video/webm";
  if (ext == L".mp3") return L"audio/mpeg";
  if (ext == L".wav") return L"audio/wav";
  if (ext == L".json") return L"application/json; charset=utf-8";
  if (is_probably_text_file(path)) return L"text/plain; charset=utf-8";
  return L"application/octet-stream";
}

std::vector<unsigned char> read_file_bytes(const std::filesystem::path& path, size_t max_bytes) {
  const auto size = std::filesystem::file_size(path);
  if (size > max_bytes) {
    throw std::runtime_error("File is too large for the in-process preview bridge.");
  }
  std::ifstream stream(path, std::ios::binary);
  if (!stream) {
    throw std::runtime_error("Could not open selected file.");
  }
  std::vector<unsigned char> data(static_cast<size_t>(size));
  stream.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
  return data;
}

bool is_probably_text_file(const std::filesystem::path& path) {
  const auto ext = path.extension().wstring();
  static const std::vector<std::wstring> text_exts = {
    L".txt", L".md", L".markdown", L".json", L".xml", L".html", L".htm", L".css",
    L".js", L".ts", L".tsx", L".jsx", L".py", L".java", L".cpp", L".c", L".h",
    L".hpp", L".cs", L".go", L".rs", L".yaml", L".yml", L".toml", L".ini",
    L".log", L".csv", L".sql", L".sh", L".ps1"
  };
  return std::find(text_exts.begin(), text_exts.end(), ext) != text_exts.end();
}

std::wstring window_class_name(HWND hwnd) {
  wchar_t class_name[256]{};
  GetClassNameW(hwnd, class_name, 256);
  return class_name;
}

bool is_explorer_or_desktop_window(HWND hwnd) {
  const auto cls = window_class_name(hwnd);
  return cls == L"CabinetWClass" || cls == L"ExploreWClass" || cls == L"Progman" || cls == L"WorkerW";
}

}
