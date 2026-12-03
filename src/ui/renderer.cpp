#include "renderer.hpp"

ConsoleViewer::ConsoleViewer(int renderEveryNHours, std::ostream& out)
    : renderEveryNHours_(renderEveryNHours > 0 ? renderEveryNHours : 1),
      out_(out),
      open_(true) {
}

void ConsoleViewer::render(int currentHour, int population) {
    if (!open_ || currentHour % renderEveryNHours_ != 0) {
        return;
    }

    const int day = currentHour / 24;
    out_ << "[Hour " << currentHour << " | Day " << day
         << "] Population: " << population << "\n";
}

bool ConsoleViewer::isOpen() const {
    return open_;
}