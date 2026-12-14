#include "Application.h"

// Optional console adapter for existing regression tests, not used by the GUI.
int main() {
    Application app;
    std::string line;
    std::cerr << "CyberShield test backend started.\n";
    while (std::getline(std::cin, line)) {
        std::string response = app.execute(line);
        std::cout << response << std::endl;
        if (response == "OK|BYE") break;
    }
    return 0;
}
