// Funciones integradas de GameMaker Studio 1.x que pide el data.win de The Joylancer y que el motor no tenia.
// Son la API publica de GameMaker (y las de la biblioteca de musica SGAudio): aqui no hay datos ni archivos del juego.
#include "runtime.h"
#include "gfx.h"
#include "audio.h"
#include "bgio.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <set>
#include <sys/stat.h>
#include <vector>

namespace vs {
#define NADA(f) VS_FN(f) { return Value(); }
#define CERO(f) VS_FN(f) { return Value(0.0); }
#define VACIO(f) VS_FN(f) { return Value::str(""); }

// ---- d3d_transform_*: sin camara 3D ni profundidad, todo acaba en el plano de la pantalla: basta una matriz de 3x4 en la CPU
static double gT[3][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}};
static void ponModelo() {
    if (gT[0][0] == 1 && gT[0][1] == 0 && gT[0][3] == 0 && gT[1][0] == 0 && gT[1][1] == 1 && gT[1][3] == 0) { gfx::setModel(nullptr); return; }
    const float m[6] = {(float)gT[0][0], (float)gT[0][1], (float)gT[0][3], (float)gT[1][0], (float)gT[1][1], (float)gT[1][3]}; gfx::setModel(m);
}
static void identidad() { for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) gT[i][j] = i == j; }
static void trasla(double x, double y, double z) { gT[0][3] += x; gT[1][3] += y; gT[2][3] += z; }
static void gira(int p, int q, double grados) {   // gira el plano (p, q) despues de lo que ya hubiera
    const double r = grados * M_PI / 180, c = std::cos(r), s = std::sin(r);
    for (int j = 0; j < 4; j++) { const double a = gT[p][j], b = gT[q][j]; gT[p][j] = a * c + b * s; gT[q][j] = -a * s + b * c; }
}
VS_FN(d3d_transform_set_identity) { identidad(); ponModelo(); return Value(); }
VS_FN(d3d_transform_set_translation) { identidad(); trasla(a[0].num(), a[1].num(), a[2].num()); ponModelo(); return Value(); }
VS_FN(d3d_transform_add_translation) { trasla(a[0].num(), a[1].num(), a[2].num()); ponModelo(); return Value(); }
VS_FN(d3d_transform_add_scaling) { for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) gT[i][j] *= a[i].num(); ponModelo(); return Value(); }
VS_FN(d3d_transform_add_rotation_x) { gira(1, 2, a[0].num()); ponModelo(); return Value(); }
VS_FN(d3d_transform_add_rotation_y) { gira(2, 0, a[0].num()); ponModelo(); return Value(); }
VS_FN(d3d_transform_add_rotation_z) { gira(0, 1, a[0].num()); ponModelo(); return Value(); }
// Sin d3d_start no hay z-buffer: la profundidad, la luz y los modelos sueltos no cambian la imagen
NADA(d3d_set_depth) NADA(d3d_set_lighting) NADA(d3d_set_zwriteenable) NADA(d3d_model_primitive_begin) NADA(d3d_model_primitive_end) NADA(d3d_model_vertex_texture)

// ---- formas
VS_FN(draw_ellipse) {
    const int N = 24; const double cx = (a[0].num() + a[2].num()) / 2, cy = (a[1].num() + a[3].num()) / 2, rx = std::fabs(a[2].num() - a[0].num()) / 2, ry = std::fabs(a[3].num() - a[1].num()) / 2;
    static double cs[N + 1], sn[N + 1]; static bool hecho = false; if (!hecho) { hecho = true; for (int k = 0; k <= N; k++) { cs[k] = std::cos(k * 2 * M_PI / N); sn[k] = std::sin(k * 2 * M_PI / N); } }
    double q[4]; if (gfx::cameraRect(q) && (cx + rx + 2 < q[0] || cx - rx - 2 > q[2] || cy + ry + 2 < q[1] || cy - ry - 2 > q[3])) return Value();
    float xy[N * 6], al[N * 3]; uint32_t cc[N * 3];
    for (int k = 0; k < N; k++) {
        float* p = xy + k * 6; p[0] = (float)cx; p[1] = (float)cy; p[2] = (float)(cx + rx * cs[k]); p[3] = (float)(cy + ry * sn[k]); p[4] = (float)(cx + rx * cs[k + 1]); p[5] = (float)(cy + ry * sn[k + 1]);
        for (int j = 0; j < 3; j++) { cc[k * 3 + j] = g.drawColour; al[k * 3 + j] = (float)g.drawAlpha; }
        if (a[4].truthy()) gfx::line(p[2], p[3], p[4], p[5], g.drawColour, g.drawColour, (float)g.drawAlpha, 1);
    }
    if (!a[4].truthy()) gfx::tris(-1, N * 3, xy, nullptr, cc, al);
    return Value();
}
VS_FN(draw_primitive_begin) { g.primKind = a[0].ival(); g.prim.clear(); g.primTex = -1; return Value(); }
VS_FN(draw_vertex) { g.prim.push_back(Game::PrimVert{(float)a[0].num(), (float)a[1].num(), 0, 0, g.drawColour, (float)g.drawAlpha}); return Value(); }

// ---- texturas (numero de textura: sprite * 1024 + imagen, como sprite_get_texture)
static const SFrame* marcoTex(Game& g, const Value& v) {
    const int t = v.ival(); if (t < 0 || t >= 1 << 28) return nullptr; const int s = t / 1024, f = t % 1024;
    return s < (int)g.sprites.size() && f < (int)g.sprites[s].frames.size() ? &g.sprites[s].frames[f] : nullptr;
}
static void medida(const SFrame* f, int& w, int& h) { w = h = 1; if (f && !gfx::texSize(f->tex, w, h)) { w = f->texW; h = f->texH; } if (w < 1) w = 1; if (h < 1) h = 1; }
VS_FN(sprite_get_uvs) {
    Value r = Value::newArr(); const int s = a[0].ival(); if (s < 0 || s >= (int)g.sprites.size() || g.sprites[s].frames.empty()) { for (int k = 0; k < 8; k++) r.set(0, k, Value(0.0)); return r; }
    const int nf = (int)g.sprites[s].frames.size(); const SFrame& f = g.sprites[s].frames[((a[1].ival() % nf) + nf) % nf]; int w, h; medida(&f, w, h);
    const double q[8] = {(double)f.sx / w, (double)f.sy / h, (double)(f.sx + f.sw) / w, (double)(f.sy + f.sh) / h, (double)f.tx, (double)f.ty, f.bw ? (double)f.sw / f.bw : 1.0, f.bh ? (double)f.sh / f.bh : 1.0};
    for (int k = 0; k < 8; k++) r.set(0, k, Value(q[k]));
    return r;
}
VS_FN(texture_get_texel_width) { int w, h; medida(marcoTex(g, a[0]), w, h); return Value(1.0 / w); }
VS_FN(texture_get_texel_height) { int w, h; medida(marcoTex(g, a[0]), w, h); return Value(1.0 / h); }
NADA(texture_set_interpolation_ext)

// ---- numeros, tiempo y texto
VS_FN(tan) { return Value(std::tan(a[0].num())); }
VS_FN(is_string) { return Value(a[0].isStr() ? 1.0 : 0.0); }
VS_FN(get_timer) {   // microsegundos desde el arranque
    if (g.det) return Value(g.frame * 1e6 / 60);
    static const auto t0 = std::chrono::steady_clock::now(); return Value((double)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count());
}
static size_t corte(const std::string& s) { const size_t p = s.find_last_of("/\\"); return p == std::string::npos ? 0 : p + 1; }
VS_FN(filename_name) { const std::string s = a[0].toString(); return Value::str(s.substr(corte(s))); }
VS_FN(filename_path) { const std::string s = a[0].toString(); return Value::str(s.substr(0, corte(s))); }
VACIO(get_open_filename_ext) VACIO(get_save_filename_ext)   // ventanas de Windows: como si se cancelaran
CERO(clipboard_has_text)
VACIO(joystick_name) CERO(joystick_buttons)   // mandos antiguos: no hay (el juego usa gamepad_*)

// ---- buscar archivos: primero las partidas y luego los que trae el juego, por orden alfabetico como Windows
static std::vector<std::string> gBusca; static size_t gBuscaK = 0;
static std::string minus(std::string s) { for (char& ch : s) ch = (char)std::tolower((unsigned char)ch); return s; }
static bool casa(const char* p, const char* s) {
    if (!*p) return !*s;
    if (*p == '*') { for (;; s++) { if (casa(p + 1, s)) return true; if (!*s) return false; } }
    return *s && (*p == '?' || *p == *s) && casa(p + 1, s + 1);
}
static Value buscaSig() { return Value::str(gBuscaK < gBusca.size() ? gBusca[gBuscaK++] : std::string()); }
VS_FN(file_find_first) {
    std::string m = a[0].toString(); for (char& ch : m) if (ch == '\\') ch = '/';
    m.erase(0, std::min(m.size(), m.find_first_not_of('/')));
    const size_t p = corte(m); const std::string dir = m.substr(0, p), pat = minus(m.substr(p)); gBusca.clear(); gBuscaK = 0; std::set<std::string> vistos;
    bgio::flush();   // lo que se este guardando tambien cuenta
    for (const std::string& raiz : {g.saveDir + "/" + dir, g.gameDir + "/" + dir}) {
        std::string r = raiz; while (r.size() > 1 && r.back() == '/') r.pop_back();
        if (DIR* d = opendir(r.c_str())) {
            while (dirent* e = readdir(d)) { const std::string n = e->d_name, q = minus(n); if (n == "." || n == ".." || !casa(pat.c_str(), q.c_str()) || !vistos.insert(q).second) continue; gBusca.push_back(n); }
            closedir(d);
        }
    }
    std::sort(gBusca.begin(), gBusca.end(), [](const std::string& x, const std::string& y) { return minus(x) < minus(y); });
    return buscaSig();
}
VS_FN(file_find_next) { return buscaSig(); }
VS_FN(file_find_close) { gBusca.clear(); gBuscaK = 0; return Value(); }

// ---- listas: orden y texto (el mismo formato que GameMaker, para que valgan las partidas del PC)
static std::vector<Value>* lista(Game& g, const Value& v) { const int i = v.ival(); return i >= 0 && i < (int)g.dsLists.size() ? g.dsLists[i].get() : nullptr; }
static bool menorQue(const Value& p, const Value& q) { if (p.isStr() != q.isStr()) return q.isStr(); return p.isStr() ? p.sref() < q.sref() : p.num() < q.num(); }
VS_FN(ds_list_sort) { if (auto* l = lista(g, a[0])) { const bool asc = a[1].truthy(); std::stable_sort(l->begin(), l->end(), [&](const Value& p, const Value& q) { return asc ? menorQue(p, q) : menorQue(q, p); }); } return Value(); }
VS_FN(ds_list_write) {
    std::string o; auto hex = [&](const void* p, size_t k) { static const char* H = "0123456789ABCDEF"; for (size_t i = 0; i < k; i++) { const uint8_t b = ((const uint8_t*)p)[i]; o += H[b >> 4]; o += H[b & 15]; } };
    auto* l = lista(g, a[0]); const uint32_t cab = 301, cuantos = l ? (uint32_t)l->size() : 0; hex(&cab, 4); hex(&cuantos, 4);
    if (l) for (const Value& v : *l) {
        const uint32_t tipo = v.isStr() ? 1 : 0; hex(&tipo, 4);
        if (tipo) { const uint32_t k = (uint32_t)v.sref().size(); hex(&k, 4); hex(v.sref().data(), k); } else { const double d = v.num(); hex(&d, 8); }
    }
    return Value::str(o);
}
VS_FN(ds_list_read) {
    auto* l = lista(g, a[0]); if (!l) return Value(); const std::string s = a[1].toString(); std::vector<uint8_t> b; b.reserve(s.size() / 2);
    auto val = [](char ch) { return ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : -1; };
    for (size_t k = 0; k + 1 < s.size(); k += 2) { const int h = val(s[k]), j = val(s[k + 1]); if (h < 0 || j < 0) break; b.push_back((uint8_t)(h << 4 | j)); }
    size_t p = 0; auto lee = [&](void* d, size_t k) { if (p + k > b.size()) return false; std::memcpy(d, &b[p], k); p += k; return true; };
    uint32_t cab = 0, cuantos = 0; if (!lee(&cab, 4) || cab < 300 || cab > 303 || !lee(&cuantos, 4)) return Value();   // texto ajeno: se deja como estaba
    l->clear();
    for (uint32_t k = 0; k < cuantos; k++) {
        uint32_t tipo; if (!lee(&tipo, 4)) break;
        if (tipo == 1) { uint32_t q; if (!lee(&q, 4) || p + q > b.size()) break; l->push_back(Value::str(std::string((const char*)&b[0] + p, q))); p += q; } else { double d; if (!lee(&d, 8)) break; l->push_back(Value(d)); }
    }
    return Value();
}

// ---- colas de prioridad
struct Cola { bool viva = false; std::vector<std::pair<double, Value>> v; }; static std::vector<Cola> gCola;
static Cola* cola(const Value& v) { const int i = v.ival(); return i >= 0 && i < (int)gCola.size() && gCola[i].viva ? &gCola[i] : nullptr; }
static int extremo(const Cola& q, bool mayor) { int m = -1; for (size_t k = 0; k < q.v.size(); k++) if (m < 0 || (mayor ? q.v[k].first > q.v[m].first : q.v[k].first < q.v[m].first)) m = (int)k; return m; }
static Value saca(const Value& id, bool mayor, bool borra) {
    Cola* q = cola(id); const int k = q ? extremo(*q, mayor) : -1; if (k < 0) return Value(0.0);
    Value r = q->v[k].second; if (borra) q->v.erase(q->v.begin() + k); return r;
}
VS_FN(ds_priority_create) { size_t k = 0; while (k < gCola.size() && gCola[k].viva) k++; if (k == gCola.size()) gCola.emplace_back(); gCola[k].viva = true; gCola[k].v.clear(); return Value((double)k); }
VS_FN(ds_priority_destroy) { if (Cola* q = cola(a[0])) { q->viva = false; q->v.clear(); } return Value(); }
VS_FN(ds_priority_add) { if (Cola* q = cola(a[0])) q->v.push_back({a[2].num(), a[1]}); return Value(); }
VS_FN(ds_priority_size) { Cola* q = cola(a[0]); return Value(q ? (double)q->v.size() : 0.0); }
VS_FN(ds_priority_find_min) { return saca(a[0], false, false); }
VS_FN(ds_priority_find_max) { return saca(a[0], true, false); }
VS_FN(ds_priority_delete_min) { return saca(a[0], false, true); }
VS_FN(ds_priority_delete_max) { return saca(a[0], true, true); }

// ---- caminos: punto en la posicion 0..1
static bool punto(Game& g, Value* a, float& x, float& y) { float s; const int p = a[0].ival(); x = y = 0; return p >= 0 && p < (int)g.paths.size() && g.pathPos(p, std::clamp((float)a[1].num(), 0.f, 1.f), x, y, s); }
VS_FN(path_get_x) { float x, y; punto(g, a, x, y); return Value((double)x); }
VS_FN(path_get_y) { float x, y; punto(g, a, x, y); return Value((double)y); }

// ---- sonido: el juego deja siempre al oyente en el centro
NADA(audio_listener_set_orientation) NADA(audio_listener_set_position) NADA(audio_listener_set_velocity)

// ---- musica: el juego usa SGAudio.dll, una biblioteca de Windows. external_define da un numero por funcion y external_call la imita
struct Musica { bool viva = false; std::string ruta; int voz = 0; bool bucle = false; float vol = 1, tono = 1; }; static std::vector<Musica> gMus;
static float gGrupo[32]; static bool gGrupoOk = false;
static std::vector<std::string> gDll;
static Musica* mus(const Value& v) { const int k = v.ival(); return k >= 0 && k < (int)gMus.size() && gMus[k].viva ? &gMus[k] : nullptr; }
static int musNueva(const std::string& r) { size_t k = 0; while (k < gMus.size() && gMus[k].viva) k++; if (k == gMus.size()) gMus.emplace_back(); gMus[k] = Musica(); gMus[k].viva = true; gMus[k].ruta = r; return (int)k; }
static void musPara(Musica& m) { if (m.voz > 0) audio::stop(m.voz); m.voz = 0; }
static void musSuena(Game& g, Musica& m) {
    if (m.voz > 0 && audio::playing(m.voz)) { audio::pause(m.voz, -1, false); return; }
    std::string n = m.ruta; for (char& ch : n) if (ch == '\\') ch = '/';
    n.erase(0, std::min(n.size(), n.find_first_not_of('/'))); std::string p = g.saveDir + "/" + n; struct stat st;
    if (stat(p.c_str(), &st) != 0) p = g.gameDir + "/" + n;   // musica propia del jugador, o la del juego
    m.voz = audio::play(p, true, m.bucle, m.vol, m.tono, -1000);
}
VS_FN(external_define) { const std::string f = a[1].toString(); for (size_t k = 0; k < gDll.size(); k++) if (gDll[k] == f) return Value((double)k); gDll.push_back(f); return Value((double)(gDll.size() - 1)); }
NADA(external_free)
VS_FN(external_call) {
    const int k = a[0].ival(); if (k < 0 || k >= (int)gDll.size()) return Value(0.0);
    const std::string& f = gDll[k]; Value* p = a + 1; const int np = n - 1; if (!gGrupoOk) { gGrupoOk = true; for (float& v : gGrupo) v = 1; }
    if (f == "sga_CreateEmitter") return Value((double)musNueva(p[0].toString()));
    if (f == "sga_TrackPlay") {   // emisor (-1 = nuevo), archivo, bucle, tipo
        Musica* m = mus(p[0]); int id = p[0].ival(); if (!m) { id = musNueva(""); m = &gMus[id]; }
        musPara(*m); m->ruta = p[1].toString(); m->bucle = p[2].truthy(); musSuena(g, *m); return Value((double)id);
    }
    if (f == "sga_GetGroupVolume") { const int q = p[0].ival(); return Value(q >= 0 && q < 32 ? (double)gGrupo[q] : 1.0); }
    if (f == "sga_SetGroupVolume") { const int q = p[0].ival(); if (q >= 0 && q < 32) gGrupo[q] = (float)p[1].num(); return Value(1.0); }
    if (np < 1) return Value(0.0);
    Musica* m = mus(p[0]); if (!m) return Value(0.0);
    if (f == "sga_DestroyEmitter") { musPara(*m); m->viva = false; }
    else if (f == "sga_Play") musSuena(g, *m);
    else if (f == "sga_Pause") { if (m->voz > 0) audio::pause(m->voz, -1, true); }
    else if (f == "sga_Stop") musPara(*m);
    else if (f == "sga_Rewind") { if (m->voz > 0) audio::seek(m->voz, 0); }
    else if (f == "sga_IsPlaying") return Value(m->voz > 0 && audio::playing(m->voz) && !audio::paused(m->voz, -1) ? 1.0 : 0.0);
    else if (f == "sga_SetVolume") { const float v = std::max(0.f, (float)p[1].num()); if (v != m->vol) { m->vol = v; if (m->voz > 0) audio::setGain(m->voz, v, 0); } }
    else if (f == "sga_GetVolume") return Value((double)m->vol);
    else if (f == "sga_FadeVolume") { m->vol = std::max(0.f, (float)p[1].num()); if (m->voz > 0) audio::setGain(m->voz, m->vol, (int)(p[2].num() * 1000)); }
    else if (f == "sga_SetLooping") m->bucle = p[1].truthy();
    else if (f == "sga_SetPitch") { m->tono = std::max(0.01f, (float)p[1].num()); if (m->voz > 0) audio::setPitch(m->voz, m->tono); }
    else if (f == "sga_SetPlayOffset") { if (m->voz > 0) audio::seek(m->voz, p[1].num()); }
    else if (f == "sga_GetPlayOffset") return Value(m->voz > 0 ? audio::position(m->voz) : 0.0);
    return Value(1.0);
}

// ---- scripts hechos aqui: pal_swap_set (cambio de colores) se llama decenas de veces por frame
static Value natPalSet(Game&, Ctx&, Value* a, int n) {
    if (n > 3 && a[3].truthy()) { static bool dicho = false; if (!dicho) { dicho = true; logf("[paleta] paleta desde una superficie: no hecho\n"); } return Value(); }
    if (n > 2) gfx::paletaPon(a[1].ival(), (float)a[2].num());
    return Value();
}
// ---- mandos de la Vita. El juego nace para teclado: aqui el jugador 1 lleva siempre el mando de la consola y, ADEMAS de las
// combinaciones del original (abajo + lanza, abajo + salto...), que siguen valiendo, tiene cada accion en un boton:
//   X saltar | cuadrado lanza | circulo esquivar | triangulo cargar el motor | L deslizarse | R lanzar objeto y burla (como SELECT)
// Un boton deja de ser atajo si el jugador lo pone a otra cosa en las opciones del juego.
static int cOrig[16]; static int vTipo = -1, vIndice, vUso, vHk[4], vEstilo, vOpcion, vSetAll, vFreeze;
static bool gConMando = false;
static Value original(Game& g, Ctx& c, Value* a, int n, int cod) { const Game::AotFn f = g.aot[cod]; g.aot[cod] = nullptr; Value r = g.call(cod, c, a, n); g.aot[cod] = f; return r; }
static double glo(Game& g, int v, int i, int j = -1) { return j < 0 ? g.globals[v].get(0, i).num() : g.globals[v].get(i, j).num(); }
static bool atajo(Game& g, int p, int hk, bool mantener) {
    if (p != 0 || glo(g, vTipo, 0) != 1) return false;
    const double e = glo(g, vHk[hk - 1], 0); if (mantener ? e < 2 : e != 1) return false;
    const std::string t = "HOTKEY " + std::to_string(hk);
    for (int m = 0; m < 50; m++) { const int o = (int)glo(g, vEstilo, 0, m); if (o > 0) { const Value v = g.globals[vOpcion].get(m, o); if (v.isStr() && v.s->s == t) return false; } }
    return true;
}
#define CON_ATAJO(nombre, idx, hk, mant) static Value nombre(Game& g, Ctx& c, Value* a, int n) { const int p = n ? a[0].ival() : -1; const bool m = (mant); Value r = original(g, c, a, n, cOrig[idx]); return r.truthy() || !atajo(g, p, hk, m) ? r : Value(1.0); }
CON_ATAJO(natEsquiva, 0, 1, false)
CON_ATAJO(natDesliza, 1, 3, false)
CON_ATAJO(natObjeto, 2, 4, false)
CON_ATAJO(natBurla, 3, 4, n > 1 && a[1].truthy())
CON_ATAJO(natCargaMant, 4, 2, true)
static Value natCarga(Game& g, Ctx& c, Value* a, int n) {   // el segundo argumento repite la carga mientras se mantiene
    const int p = n ? a[0].ival() : -1; const bool rep = n > 1 && a[1].truthy(); Value r = original(g, c, a, n, cOrig[5]);
    if (r.truthy()) return r;
    return atajo(g, p, 2, false) || (rep && g.frame % 10 == 0 && atajo(g, p, 2, true)) ? Value(1.0) : r;
}
static Value natCancela(Game& g, Ctx& c, Value* a, int n) {   // circulo tambien vuelve atras en los menus
    Value r = original(g, c, a, n, cOrig[6]); const int p = n ? a[0].ival() : -1;
    return r.truthy() || p != 0 || glo(g, vFreeze, 0) > 0 || glo(g, vTipo, 0) != 1 || glo(g, vHk[0], 0) != 1 ? r : Value(1.0);
}
static void ponMando(Game& g) {
    if (!gConMando) return;
    g.globals[vTipo].set(0, 0, Value(1.0)); g.globals[vIndice].set(0, 0, Value(1.0)); g.globals[vUso].set(0, 1, Value(0.0));
    if (glo(g, vSetAll, 0, 1) == 32771) g.globals[vSetAll].set(0, 1, Value(32772.0));   // el original repite cuadrado en HOTKEY 2 y deja triangulo sin usar
}
static Value natIniciaMandos(Game& g, Ctx& c, Value* a, int n) { Value r = original(g, c, a, n, cOrig[7]); ponMando(g); return r; }
static Value natLeeTeclas(Game& g, Ctx& c, Value* a, int n) { Value r = original(g, c, a, n, cOrig[8]); ponMando(g); return r; }
static Value natIndice(Game& g, Ctx& c, Value* a, int n) {   // en la Vita no hay teclado: el jugador 1 no puede quedarse sin mando
    if (gConMando && n > 1 && a[0].ival() == 0 && a[1].ival() == 0) { Value b[2] = {a[0], Value(1.0)}; return original(g, c, b, 2, cOrig[9]); }
    return original(g, c, a, n, cOrig[9]);
}
static Value natLeePerfil(Game& g, Ctx& c, Value* a, int n) {   // perfil nuevo: X acepta en los menus (se cambia en las opciones: MENU INPUT)
    static int vPerfil = -1; if (vPerfil < 0) for (size_t k = 0; k < g.d.varNames.size(); k++) if (g.d.varNames[k] == "name") vPerfil = (int)k;
    Value r = original(g, c, a, n, cOrig[10]); if (!gConMando || !n) return r;
    static int vPl = -1; if (vPl < 0) for (size_t k = 0; k < g.d.varNames.size(); k++) if (g.d.varNames[k] == "player_profile") vPl = (int)k;
    std::string f; if (vPl >= 0 && vPerfil >= 0) { const Value q = g.globals[vPl].get(0, a[0].ival()); if (Instance* i = g.findInstance(q.ival())) if (const Value* w = i->vars.get(vPerfil)) f = g.savePath("profiles/" + w->toString() + ".ini"); }
    bool hay = false; if (!f.empty()) { bgio::flush(); if (FILE* h = std::fopen(f.c_str(), "rb")) { char b[512]; while (std::fgets(b, sizeof b, h)) if (std::strstr(b, "MOVE n0")) { hay = true; break; } std::fclose(h); } }
    if (!hay) g.globals[vEstilo].set(a[0].ival(), 0, Value(1.0));
    return r;
}
static Value natNombreBoton(Game& g, Ctx& c, Value* a, int n) {
    if (gConMando && n) switch (a[0].ival()) {
        case 32769: return Value::str("CROSS"); case 32770: return Value::str("CIRCLE"); case 32771: return Value::str("SQUARE"); case 32772: return Value::str("TRIANGLE");
        case 32773: return Value::str("L"); case 32774: return Value::str("R"); default: break; }
    return original(g, c, a, n, cOrig[11]);
}
static Value natFase(Game& g, Ctx& c, Value* a, int n) {   // el cuestionario inicial pregunta teclado o mando: en la Vita, un resumen de los botones
    if (!gConMando || n < 6 || a[0].ival() != 1) return original(g, c, a, n, cOrig[12]);
    std::vector<Value> b(a, a + n); b[5] = Value(0.0);
    b[2] = Value::str("PS Vita controls:#Left stick or D-Pad: move#CROSS: jump     SQUARE: lance     CIRCLE: dodge#TRIANGLE: rev-up     L: slide     R or SELECT: item / taunt#The original button combinations also work.");
    return original(g, c, b.data(), n, cOrig[12]);
}
static Value natOpcion(Game& g, Ctx& c, Value* a, int n) {
    if (gConMando && n > 2 && a[0].ival() == 1) { Value b[3] = {a[0], a[1], Value::str(a[1].ival() == 0 ? "GOT IT!" : "")}; return original(g, c, b, 3, cOrig[13]); }
    return original(g, c, a, n, cOrig[13]);
}
// ---- atajos de velocidad: rutinas del juego rehechas a mano. Son codigo derivado del juego, asi que no estan en el
// repositorio; si cada persona los tiene en privado/ (git lo ignora) se compilan con -DVS_ATAJOS=ON.
#ifdef VS_ATAJOS
#include "atajos_joylancer.inc"
#else
static void atajosVelocidad(Game&) {}
static void atajosHojas(Game&) {}
#endif
void joyNativos(Game& g) {
    auto pon = [&](const char* nombre, Game::AotFn f) { for (auto& s : g.d.scripts) if (s.name == nombre && s.code >= 0 && s.code < (int)g.aot.size()) { g.aot[s.code] = f; g.aotEnabled = true; return; } logf("[joylancer] falta el script %s\n", nombre); };
    pon("pal_swap_set", natPalSet); atajosVelocidad(g); atajosHojas(g);
#ifdef __vita__
    gConMando = true;
#else
    gConMando = std::getenv("VS_FAKEPAD") != nullptr;   // en PC, como en la Vita solo si se pide
#endif
    auto var = [&](const char* t) { for (size_t k = 0; k < g.d.varNames.size(); k++) if (g.d.varNames[k] == t) return (int)k; logf("[joylancer] falta la variable %s\n", t); return -1; };
    vTipo = var("ctrl_type"); vIndice = var("ctrl_index"); vUso = var("ctrl_use"); vSetAll = var("ctrl_hotkey2"); vEstilo = var("style_use"); vOpcion = var("styleop_name"); vFreeze = var("input_freeze");
    bool ok = vTipo >= 0 && vIndice >= 0 && vUso >= 0 && vSetAll >= 0 && vEstilo >= 0 && vOpcion >= 0 && vFreeze >= 0;
    for (int k = 0; k < 4; k++) { vHk[k] = var(("inp_hotkey" + std::to_string(k + 1)).c_str()); ok = ok && vHk[k] >= 0; }
    if (!ok) return;
    static const struct { const char* n; Game::AotFn f; } T[14] = {{"scr_ctrlcom_dodge", natEsquiva}, {"scr_ctrlcom_slide", natDesliza}, {"scr_ctrlcom_item", natObjeto}, {"scr_ctrlcom_taunt", natBurla},
        {"scr_ctrlcom_chargehold", natCargaMant}, {"scr_ctrlcom_charge", natCarga}, {"scr_ctrlcom_menu_cancel", natCancela}, {"scr_ctrlsys_init", natIniciaMandos}, {"scr_keybinds_load", natLeeTeclas},
        {"scr_ctrlsys_set_index", natIndice}, {"scr_ctrlsys_load", natLeePerfil}, {"scr_ctrlsys_data_gamepad", natNombreBoton}, {"scr_add_setup_phase", natFase}, {"scr_add_setup_choice", natOpcion}};
    for (int k = 0; k < 14; k++) { cOrig[k] = -1; for (auto& s : g.d.scripts) if (s.name == T[k].n) cOrig[k] = s.code; if (cOrig[k] >= 0) pon(T[k].n, T[k].f); else logf("[joylancer] falta el script %s\n", T[k].n); }
}

// carpetas que el juego espera encontrar hechas (en Windows las crea ini_close)
void joyPrepara(const std::string& saveDir) {
    const std::string d = saveDir + "/profiles";
#ifdef _WIN32
    mkdir(d.c_str());
#else
    mkdir(d.c_str(), 0777);
#endif
}
} // namespace vs
