#include "config.hpp"

namespace cs2tools::ui {

Config& cfg() {
    static Config c;
    return c;
}

}
