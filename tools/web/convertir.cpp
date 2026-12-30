// Para la pagina web: data.win -> carpeta vsdata (game.vsd). Lo mismo que "vsconv vsd", sin el resto del conversor.
#include "convert.h"
#include <cstdio>
int main(int argc, char** argv) {
    if (argc < 3) return 1;
    std::string err;
    if (!vs::convertVsd(argv[1], argv[2], err)) { std::printf("error: %s\n", err.c_str()); return 1; }
    return 0;
}
