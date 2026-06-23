cmake_minimum_required(VERSION 3.24)
project(FlyfishQuickLookWin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(FlyfishQuickLookWin WIN32
  src/main.cpp
  src/app.cpp
  src/explorer_selection.cpp
  src/preview_window.cpp
  src/tray.cpp
  src/util.cpp
  src/webview_host.cpp
)

target_include_directories(FlyfishQuickLookWin PRIVATE include)
target_compile_definitions(FlyfishQuickLookWin PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(FlyfishQuickLookWin PRIVATE
  user32
  shell32
  shlwapi
  ole32
  oleaut32
  dwmapi
  runtimeobject
)

if(NOT DEFINED WEBVIEW2_NUGET_PATH)
  set(WEBVIEW2_NUGET_PATH "$ENV{WEBVIEW2_NUGET_PATH}")
endif()

if(WEBVIEW2_NUGET_PATH)
  target_include_directories(FlyfishQuickLookWin PRIVATE "${WEBVIEW2_NUGET_PATH}/build/native/include")
  if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    target_link_libraries(FlyfishQuickLookWin PRIVATE "${WEBVIEW2_NUGET_PATH}/build/native/x64/WebView2LoaderStatic.lib")
  else()
    target_link_libraries(FlyfishQuickLookWin PRIVATE "${WEBVIEW2_NUGET_PATH}/build/native/x86/WebView2LoaderStatic.lib")
  endif()
else()
  message(WARNING "WEBVIEW2_NUGET_PATH is not set. Run scripts/bootstrap-webview2.ps1 and pass -DWEBVIEW2_NUGET_PATH=...")
endif()

add_custom_command(TARGET FlyfishQuickLookWin POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:FlyfishQuickLookWin>/viewer-assets"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_LIST_DIR}/../viewer-assets/index.html"
    "${CMAKE_CURRENT_LIST_DIR}/../viewer-assets/styles.css"
    "${CMAKE_CURRENT_LIST_DIR}/../viewer-assets/app.js"
    "${CMAKE_CURRENT_LIST_DIR}/../viewer-assets/flyfish-file-viewer-web.iife.js"
    "${CMAKE_CURRENT_LIST_DIR}/../viewer-assets/flyfish-viewer-bundle.js"
    "$<TARGET_FILE_DIR:FlyfishQuickLookWin>/viewer-assets"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_LIST_DIR}/../viewer-assets/assets"
    "$<TARGET_FILE_DIR:FlyfishQuickLookWin>/viewer-assets/assets"
)
