/*
 * Cercar la liebre (Libro de los juegos de Alfonso X, f. 92r): resolución por
 * análisis retrógrado.
 *
 * Tablero de alquerque 5x5, puntos 0..24 (fila*5 + columna). Fila 0 = lado de
 * los cazadores. La liebre salta sobre un cazador adyacente a un punto vacío
 * detrás (captura). Los cazadores no capturan. Ganan los cazadores si la liebre
 * no puede mover; gana la liebre si deja a los cazadores con <= T piezas.
 * Las posiciones que no se resuelven son tablas (juego infinito).
 *
 * Opciones:
 *   -t T        la liebre gana con <= T cazadores (por defecto 9)
 *   -d full|long|none   diagonales: todas, solo las dos largas, ninguna
 *   -r 0|1      los cazadores pueden retroceder (1, por defecto) o no (0)
 *   -m 0|1|2    saltos múltiples: 0 no, 1 opcionales (defecto), 2 obligatorios
 *               mientras haya salto (una vez empezado)
 *   -s 0|1      cazadores sin movimiento: 0 pierden (defecto), 1 pasan turno
 *   -n N        número máximo de cazadores a resolver (defecto 12)
 *   -e 1        en vez de los resultados, cuenta las jugadas de la liebre en las
 *               posiciones de la capa T+1 con la liebre al turno (39 = puede saltar)
 *
 * Valores: 0 = tablas/desconocido, 1 = gana la liebre, 2 = ganan los cazadores.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NP 25
enum { UNK = 0, HARE = 1, HUNT = 2 };

static int DR[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
static int DC[8] = {0, 1, 1, 1, 0, -1, -1, -1};
static int nb[NP][8];            /* vecino en dirección d, o -1 */
static int hunter_ok[NP][8];     /* el cazador puede ir de p a nb[p][d] */

static int T = 9, RETREAT = 1, MULTI = 1, PASS = 0, NMAX = 12, ESTAD = 0;
static const char *DIAG = "full";

static uint64_t C[26][26];
static uint8_t *val[NP];         /* val[k]: capa con k cazadores */
static uint64_t lsize[NP];

static int diag_edge(int r, int c, int r2, int c2) {
    if (!strcmp(DIAG, "none")) return 0;
    if (!strcmp(DIAG, "full")) return ((r + c) % 2) == 0;
    /* long: solo las dos diagonales principales */
    return (r == c && r2 == c2) || (r + c == 4 && r2 + c2 == 4);
}

static void build_board(void) {
    for (int p = 0; p < NP; p++) {
        int r = p / 5, c = p % 5;
        for (int d = 0; d < 8; d++) {
            int r2 = r + DR[d], c2 = c + DC[d];
            nb[p][d] = -1;
            hunter_ok[p][d] = 0;
            if (r2 < 0 || r2 > 4 || c2 < 0 || c2 > 4) continue;
            if ((d & 1) && !diag_edge(r, c, r2, c2)) continue;
            nb[p][d] = r2 * 5 + c2;
            hunter_ok[p][d] = RETREAT || r2 >= r;
        }
    }
    for (int n = 0; n < 26; n++) {
        C[n][0] = 1;
        for (int k = 1; k <= n; k++) C[n][k] = C[n - 1][k - 1] + (k <= n - 1 ? C[n - 1][k] : 0);
    }
}

/* máscara de 25 bits (sin la liebre) <-> máscara de 24 bits comprimida */
static inline uint32_t compress(uint32_t M, int h) {
    return (M & ((1u << h) - 1)) | ((M >> (h + 1)) << h);
}
static inline uint32_t expand(uint32_t m, int h) {
    return (m & ((1u << h) - 1)) | ((m >> h) << (h + 1));
}
static inline uint64_t rank24(uint32_t m) {
    uint64_t r = 0;
    int j = 1;
    while (m) {
        int i = __builtin_ctz(m);
        r += C[i][j++];
        m &= m - 1;
    }
    return r;
}
/* índice: ((rank*25 + h) * 2 + side); side 0 = mueve la liebre, 1 = cazadores */
static inline uint64_t idx(uint32_t M, int h, int side) {
    return (rank24(compress(M, h)) * NP + h) * 2 + side;
}

static int lookup(uint32_t M, int h, int side) {
    int k = __builtin_popcount(M);
    if (k <= T) return HARE;
    return val[k][idx(M, h, side)];
}

/* ---- saltos de la liebre: recorre los destinos de captura ---- */
typedef struct { uint32_t M; int h; } Pos;

/* conjunto de estados ya visitados en la búsqueda de saltos (dedup) */
#define HS 8192
static uint64_t hkey[HS];
static uint32_t hgen[HS], gen = 0;
static int seen(uint32_t M, int h, int depth) {
    uint64_t key = ((uint64_t)M << 6 | (uint64_t)h) << 1 | (depth > 0);
    uint64_t x = key * 0x9E3779B97F4A7C15ull;
    for (uint32_t i = x >> 51;; i = (i + 1) & (HS - 1)) {
        if (hgen[i] != gen) { hgen[i] = gen; hkey[i] = key; return 0; }
        if (hkey[i] == key) return 1;
    }
}

static void jumps(uint32_t M, int h, int depth, Pos *out, int *n) {
    if (depth == 0) gen++;
    if (seen(M, h, depth)) return;
    int any = 0;
    for (int d = 0; d < 8; d++) {
        int b = nb[h][d];
        if (b < 0 || !(M >> b & 1)) continue;
        int c = nb[b][d];
        if (c < 0 || (M >> c & 1)) continue;
        any = 1;
        uint32_t M2 = M & ~(1u << b);
        if (MULTI == 0) { out[(*n)++] = (Pos){M2, c}; continue; }
        jumps(M2, c, depth + 1, out, n);
        if (*n > 4000) { fprintf(stderr, "demasiados saltos\n"); exit(1); }
    }
    /* cada estado distinto se emite una sola vez (seen() ya filtra) */
    if (depth > 0 && (MULTI == 1 || !any)) out[(*n)++] = (Pos){M, h};
}

static void solve_layer(int k) {
    uint64_t combos = C[24][k];
    uint64_t sz = combos * NP * 2;
    lsize[k] = sz;
    uint8_t *v = calloc(sz, 1);
    uint8_t *cnt = calloc(sz, 1);
    uint32_t *q = malloc(sz * sizeof(uint32_t));
    if (!v || !cnt || !q) { fprintf(stderr, "sin memoria\n"); exit(1); }
    val[k] = v;
    uint64_t qh = 0, qt = 0;
    Pos buf[4096];

    /* pasada inicial: contadores y resultados inmediatos */
    uint32_t m = (1u << k) - 1;
    for (uint64_t r = 0; r < combos; r++) {
        for (int h = 0; h < NP; h++) {
            uint32_t M = expand(m, h);
            uint64_t base = (r * NP + h) * 2;
            /* mueve la liebre */
            {
                int c = 0, win = 0;
                for (int d = 0; d < 8; d++) {
                    int t = nb[h][d];
                    if (t >= 0 && !(M >> t & 1)) c++;
                }
                int nj = 0;
                jumps(M, h, 0, buf, &nj);
                for (int i = 0; i < nj && !win; i++) {
                    int x = lookup(buf[i].M, buf[i].h, 1);
                    if (x == HARE) win = 1;
                    else if (x == UNK) c++;
                }
                if (win) { v[base] = HARE; q[qt++] = base; }
                else if (c == 0) { v[base] = HUNT; q[qt++] = base; }
                else cnt[base] = c > 255 ? 255 : c;
            }
            /* mueven los cazadores */
            {
                int c = 0;
                for (uint32_t mm = M; mm; mm &= mm - 1) {
                    int a = __builtin_ctz(mm);
                    for (int d = 0; d < 8; d++) {
                        int t = nb[a][d];
                        if (t >= 0 && hunter_ok[a][d] && t != h && !(M >> t & 1)) c++;
                    }
                }
                if (c == 0) {
                    if (PASS) c = 1; /* el "pase" se trata abajo */
                    else { v[base + 1] = HARE; q[qt++] = base + 1; continue; }
                }
                cnt[base + 1] = c;
            }
        }
        uint32_t t = m | (m - 1);
        m = (t + 1) | (((~t & -~t) - 1) >> (__builtin_ctz(m) + 1));
    }
    if (PASS) {
        /* con pase: un cazador bloqueado pasa a la posición con la liebre en
         * juego; se resuelve iterando hasta punto fijo al final (raro). */
    }

    /* propagación */
    while (qh < qt) {
        uint64_t i = q[qh++];
        int side = i & 1;
        int h = (i >> 1) % NP;
        uint64_t r = (i >> 1) / NP;
        int res = v[i];
        /* reconstruir la máscara desde el rango (colex) */
        uint32_t mm = 0;
        uint64_t rr = r;
        for (int j = k, p = 23; j >= 1; j--) {
            while (C[p][j] > rr) p--;
            mm |= 1u << p;
            rr -= C[p][j];
            p--;
        }
        uint32_t M = expand(mm, h);
        if (side == 0) {
            /* predecesores: cazador movido de a a b (b ocupado ahora) */
            for (uint32_t bb = M; bb; bb &= bb - 1) {
                int b = __builtin_ctz(bb);
                for (int d = 0; d < 8; d++) {
                    int a = nb[b][d];
                    if (a < 0 || a == h || (M >> a & 1)) continue;
                    int dback = (d + 4) & 7; /* dirección de a a b */
                    if (!hunter_ok[a][dback]) continue;
                    uint32_t P = (M & ~(1u << b)) | (1u << a);
                    uint64_t pi = idx(P, h, 1);
                    if (v[pi]) continue;
                    if (res == HUNT || --cnt[pi] == 0) {
                        v[pi] = res == HUNT ? HUNT : HARE;
                        q[qt++] = pi;
                    }
                }
            }
        } else {
            /* predecesores: liebre movida de a a h sin capturar */
            for (int d = 0; d < 8; d++) {
                int a = nb[h][d];
                if (a < 0 || (M >> a & 1)) continue;
                uint64_t pi = idx(M, a, 0);
                if (v[pi]) continue;
                if (res == HARE || (cnt[pi] != 255 && --cnt[pi] == 0)) {
                    v[pi] = res == HARE ? HARE : HUNT;
                    q[qt++] = pi;
                }
            }
        }
    }
    uint64_t nh = 0, nu = 0, nd = 0;
    for (uint64_t i = 0; i < sz; i++) {
        if (v[i] == HARE) nh++;
        else if (v[i] == HUNT) nu++;
        else nd++;
    }
    fprintf(stderr, "capa k=%2d: %10llu posiciones | liebre %llu, cazadores %llu, tablas %llu\n",
            k, (unsigned long long)sz, (unsigned long long)nh, (unsigned long long)nu,
            (unsigned long long)nd);
    free(cnt);
    free(q);
}

static const char *name(int x) { return x == HARE ? "gana la liebre" : x == HUNT ? "ganan los cazadores" : "tablas"; }

int main(int argc, char **argv) {
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "-t")) T = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "-d")) DIAG = argv[i + 1];
        else if (!strcmp(argv[i], "-r")) RETREAT = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "-m")) MULTI = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "-s")) PASS = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "-n")) NMAX = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "-e")) ESTAD = atoi(argv[i + 1]);
        else { fprintf(stderr, "opción desconocida %s\n", argv[i]); return 1; }
    }
    if (PASS) { fprintf(stderr, "-s 1 aún no implementado\n"); return 1; }
    build_board();
    fprintf(stderr, "reglas: T=%d diagonales=%s retroceso=%d multisalto=%d\n", T, DIAG, RETREAT, MULTI);
    for (int k = T + 1; k <= NMAX; k++) solve_layer(k);

    /* posiciones iniciales: liebre en el centro (12), 10 cazadores en filas 0-1,
     * y si hay 11 o 12, los extra en la fila 2 */
    int h = 12;
    uint32_t base10 = (1u << 10) - 1;
    printf("T=%d diag=%s retroceso=%d multisalto=%d\n", T, DIAG, RETREAT, MULTI);
    if (ESTAD) {
        /* movilidad de la liebre (pasos libres; 39 si puede saltar) en la capa
         * T+1, separando las posiciones que ganan los cazadores y la liebre */
        static long hist[2][40];
        Pos b[4096];
        for (int hh = 0; hh < NP; hh++)
            for (uint32_t M = 0; M < (1u << NP); M++) {
                if ((M >> hh & 1) || __builtin_popcount(M) != T + 1) continue;
                int x = lookup(M, hh, 0);
                if (x == UNK) continue;
                int mv = 0, nj = 0;
                for (int d = 0; d < 8; d++) { int t = nb[hh][d]; if (t >= 0 && !(M >> t & 1)) mv++; }
                jumps(M, hh, 0, b, &nj);
                if (nj) mv = 39;
                hist[x == HUNT][mv]++;
            }
        printf("T=%d diag=%s retroceso=%d multisalto=%d capa=%d\n", T, DIAG, RETREAT, MULTI, T + 1);
        for (int i = 0; i < 40; i++)
            if (hist[0][i] || hist[1][i])
                printf("jugadas liebre=%d  ganan cazadores %ld  gana liebre %ld\n", i, hist[1][i], hist[0][i]);
        return 0;
    }
    /* suma de comprobación de cada capa, en orden canónico (lado, liebre,
     * máscara de 25 bits creciente), igual que en verificador.c */
    for (int k = T + 1; k <= NMAX; k++) {
        uint64_t hs = 1469598103934665603ull;
        for (int side = 0; side < 2; side++)
            for (int hh = 0; hh < NP; hh++)
                for (uint32_t M = 0; M < (1u << NP); M++) {
                    if ((M >> hh & 1) || __builtin_popcount(M) != k) continue;
                    hs = (hs ^ lookup(M, hh, side)) * 1099511628211ull;
                }
        printf("suma capa k=%d: %016llx\n", k, (unsigned long long)hs);
    }
    if (NMAX >= 12 && T < 12) {
        int extra[4] = {10, 11, 13, 14};
        for (int a = 0; a < 4; a++)
            for (int b = a + 1; b < 4; b++) {
                uint32_t M = base10 | (1u << extra[a]) | (1u << extra[b]);
                printf("12 cazadores (extra en %c3,%c3) | empieza liebre: %s | empiezan cazadores: %s\n",
                       'a' + extra[a] - 10, 'a' + extra[b] - 10, name(lookup(M, h, 0)), name(lookup(M, h, 1)));
            }
    }
    if (NMAX >= 11 && T < 11) {
        int extra[4] = {10, 11, 13, 14};
        for (int e = 0; e < 4; e++) {
            uint32_t M = base10 | (1u << extra[e]);
            printf("11 cazadores (extra en %c3) | empieza liebre: %s | empiezan cazadores: %s\n",
                   'a' + extra[e] - 10, name(lookup(M, h, 0)), name(lookup(M, h, 1)));
        }
    }
    if (NMAX >= 10 && T < 10)
        printf("10 cazadores | empieza liebre: %s | empiezan cazadores: %s\n",
               name(lookup(base10, h, 0)), name(lookup(base10, h, 1)));
    return 0;
}
