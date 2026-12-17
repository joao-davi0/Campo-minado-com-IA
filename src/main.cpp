#include "../include/engine.hpp"
#include "../include/interface.hpp"

int main() {
    GameController gc;
    Interface interface;

    gc.pre_game_configs(interface);
    gc.render();

    while (gc.is_running()) {
        gc.process_event();
        gc.update();
        gc.render();
    }

    return 0;
}