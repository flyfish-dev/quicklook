#pragma once

#include <filesystem>
#include <optional>
#include <windows.h>

namespace flyfish {

std::optional<std::filesystem::path> selected_file_from_explorer(HWND foreground);

}
