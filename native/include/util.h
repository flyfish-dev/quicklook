#pragma once

#include <filesystem>
#include <string>
#include <vector>
#include <windows.h>

namespace flyfish {

std::filesystem::path executable_dir();
std::filesystem::path viewer_assets_dir();
std::wstring quote(const std::wstring& value);
std::string to_utf8(const std::wstring& value);
std::wstring from_utf8(const std::string& value);
std::wstring file_uri(const std::filesystem::path& path);
std::wstring mime_type_for_path(const std::filesystem::path& path);
std::vector<unsigned char> read_file_bytes(const std::filesystem::path& path, size_t max_bytes = 512ull * 1024ull * 1024ull);
bool is_probably_text_file(const std::filesystem::path& path);
bool is_explorer_or_desktop_window(HWND hwnd);
std::wstring window_class_name(HWND hwnd);

}
