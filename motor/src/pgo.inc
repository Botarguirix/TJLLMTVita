// Notas para compilar con lo aprendido (PGO, solo en -DVS_PGO=gen). El compilador deja en la seccion pgo_info un puntero por
// archivo compilado; se escriben todas seguidas en un solo archivo que arm-vita-eabi-gcov-tool merge-stream reparte en el PC.
struct gcov_info;   // las funciones de libgcov (el VitaSDK no trae gcov.h)
extern "C" void __gcov_info_to_gcda(const struct gcov_info*, void (*)(const char*, void*), void (*)(const void*, unsigned, void*), void* (*)(unsigned, void*), void*);
extern "C" void __gcov_filename_to_gcfn(const char*, void (*)(const void*, unsigned, void*), void*);
#include <cstdlib>
#include <string>
extern "C" { extern const struct gcov_info* const __start_pgo_info[]; extern const struct gcov_info* const __stop_pgo_info[]; }
// se junta en memoria y se escribe de una vez: pieza a pieza (4 bytes) la tarjeta tarda tanto que el juego se cierra antes
static std::string gPgo;
static void pgoEscribe(const void* d, unsigned n, void*) { gPgo.append((const char*)d, n); }
static void pgoNombre(const char* nombre, void* arg) { __gcov_filename_to_gcfn(nombre, pgoEscribe, arg); }
static void* pgoPide(unsigned n, void*) { return std::malloc(n); }
static void pgoGuarda() {
    gPgo.clear();
    for (const struct gcov_info* const* p = __start_pgo_info; p != __stop_pgo_info; p++) if (*p) __gcov_info_to_gcda(*p, pgoNombre, pgoEscribe, pgoPide, nullptr);
    SceUID f = sceIoOpen("ux0:data/joylancer/pgo.bin", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666); if (f < 0) return;
    sceIoWrite(f, gPgo.data(), gPgo.size());
    sceIoClose(f);
    vs::logf("[pgo] notas guardadas: %u KB\n", (unsigned)(gPgo.size() / 1024));
}
