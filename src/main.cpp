#include <cstdlib>
#include <string>

#include "App.h"

// Normal run:            main.exe
// Screenshot for README: main.exe --shot 4     (saves screenshot.png after 4 s and exits)
int main(int argc, char** argv) {
    App app;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--shot")
            app.autoScreenshot(static_cast<float>(std::atof(argv[i + 1])), "screenshot.png");
    }
    return app.run();
}