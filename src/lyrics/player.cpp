// Loop del Brain: pantalla de espera hasta que toquen la pantalla, entonces corre la cancion.
// Dale play a la cancion y toca la pantalla al mismo tiempo. Tocar de nuevo reinicia (para re-sincronizar).
#include "main.h"
#include "render.hpp"

namespace lyrics {

// Ajuste fino de sincronia: positivo adelanta la letra (segundos)
constexpr float SYNC_OFFSET = 0.0f;

static uint32_t frame[W * H];

void play() {
    init();
    int32_t presses = pros::screen::touch_status().press_count;
    bool playing = false;
    uint32_t start = 0, idleStart = pros::millis(), wake = pros::millis();
    while (true) {
        int32_t p = pros::screen::touch_status().press_count;
        if (p != presses) {
            presses = p;
            playing = true;
            start = pros::millis();
        }
        // el tiempo sale del reloj, no de contar frames: si un frame tarda, la letra no se desfasa
        if (playing) {
            float t = (pros::millis() - start) / 1000.f + SYNC_OFFSET;
            if (t > SONG_END) { playing = false; idleStart = pros::millis(); }
            else render(frame, t);
        }
        if (!playing) renderIdle(frame, (pros::millis() - idleStart) / 1000.f);
        pros::screen::copy_area(0, 0, W - 1, H - 1, frame, W);
        pros::Task::delay_until(&wake, 33);
    }
}

}  // namespace lyrics
