#include "pi-roam-monitor.hpp"
#include <iostream>

int main() {
    Monitor monitor;
    string last;
    for (;;) {
        auto status = monitor.sample();
        auto view = look(status.state);
        string tip = view.title;
        if (status.state == State::Running) tip += " · Port " + status.port;
        if (last != tip) {
            std::cout << "{\"text\":\"" << view.dot << "\",\"class\":\"" << view.style
                      << "\",\"tooltip\":\"Pi Roam · " << tip << "\\nClick for server controls\"}" << std::endl;
            last = tip;
        }
        if (!monitor.wait(status.state, -1)) return 1;
    }
}
