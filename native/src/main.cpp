#include "app.h"

#include <windows.h>

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show_command) {
  flyfish::QuickLookApp app;
  return app.run(instance, show_command);
}
