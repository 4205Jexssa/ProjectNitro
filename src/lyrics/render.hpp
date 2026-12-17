#pragma once
// Motion graphics de "Me importas tu" para el Brain. Renderer puro (no depende de PROS):
// pinta un frame 0x00RRGGBB de W*H en funcion del segundo de la cancion, sin estado.
#include <cstdint>

namespace lyrics {
constexpr int W = 480, H = 240;
constexpr float SONG_END = 92.f;

void init();                                 // layouts + atlas de glow; llamar una vez
void render(uint32_t* fb, float t);          // t = segundo de la cancion (el .lrc)
void renderIdle(uint32_t* fb, float clock);  // pantalla de espera "toca para empezar"
void play();                                 // loop en el Brain (player.cpp), no regresa
}
