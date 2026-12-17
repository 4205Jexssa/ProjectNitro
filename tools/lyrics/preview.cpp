// Preview en PC del renderer del Brain (no se compila con PROS: vive fuera de src/).
//   g++ -O2 -std=c++17 -Isrc/lyrics tools/lyrics/preview.cpp src/lyrics/render.cpp -o preview
//   preview frames <dir> t1 t2 ...    -> <dir>/f_<t>.ppm   (t<0 = pantalla idle con clock=-t)
//   preview video <file.rgb> <fps>    -> rgb24 crudo de toda la cancion, para ffmpeg
#include "render.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <vector>

static uint32_t fb[lyrics::W * lyrics::H];

static void writeRgb(FILE* f) {
    std::vector<unsigned char> row(lyrics::W * lyrics::H * 3);
    for (int i = 0; i < lyrics::W * lyrics::H; i++) { row[i * 3] = fb[i] >> 16; row[i * 3 + 1] = fb[i] >> 8; row[i * 3 + 2] = fb[i]; }
    fwrite(row.data(), 1, row.size(), f);
}

int main(int argc, char** argv) {
    lyrics::init();
    if (argc >= 3 && std::string_view(argv[1]) == "frames") {
        for (int i = 3; i < argc; i++) {
            float t = float(atof(argv[i]));
            auto t0 = std::chrono::steady_clock::now();
            t < 0 ? lyrics::renderIdle(fb, -t) : lyrics::render(fb, t);
            double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            char name[512]; snprintf(name, sizeof name, "%s/f_%s.ppm", argv[2], argv[i]);
            FILE* f = fopen(name, "wb"); fprintf(f, "P6 %d %d 255\n", lyrics::W, lyrics::H); writeRgb(f); fclose(f);
            printf("t=%s  %.2f ms\n", argv[i], ms);
        }
    } else if (argc >= 4 && std::string_view(argv[1]) == "video") {
        FILE* f = fopen(argv[2], "wb");
        float fps = float(atof(argv[3]));
        double worst = 0, total = 0, worstT = 0; int n = 0;
        for (float t = 0; t < lyrics::SONG_END; t += 1 / fps, n++) {
            auto t0 = std::chrono::steady_clock::now();
            lyrics::render(fb, t);
            double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            total += ms; if (ms > worst) { worst = ms; worstT = t; }
            writeRgb(f);
        }
        fclose(f);
        printf("%d frames  avg %.2f ms  worst %.2f ms @ t=%.2f\n", n, total / n, worst, worstT);
    } else { puts("uso: preview frames <dir> t...  |  preview video <file.rgb> <fps>"); return 1; }
}
