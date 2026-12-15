/*
 * Verificador independiente para Cercar la liebre.
 *
 * Método distinto al de liebre.c: índice directo (lado, liebre, máscara de 25
 * bits) sin combinatoria, y solo generación hacia delante: se repiten barridos
 * hasta que ningún valor cambia (punto fijo mínimo). No usa movimientos inversos.
 * Imprime el mismo recuento por capa y las mismas posiciones iniciales que
 * liebre.c, para comparar línea a línea.
 *
 * Opciones iguales: -t -d -r -m (sin -s ni -n).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int T = 9, RET = 1, MUL = 1;
static const char *DG = "full";
static uint8_t *V; /* V[(side*25 + h) << 25 | M]: 0 ?, 1 liebre, 2 cazadores */

#define AT(side, h, M) V[((uint64_t)((side) * 25 + (h)) << 25) | (M)]

/* líneas del tablero: para cada punto, lista de (vecino, siguiente en línea) */
static int nn[25], nbr[25][8], beyond[25][8], hok[25][8];

static int linked(int a, int b) { /* ¿hay línea entre a y b (adyacentes)? */
    int ra = a / 5, ca = a % 5, rb = b / 5, cb = b % 5;
    if (ra != rb && ca != cb) { /* diagonal */
        if (!strcmp(DG, "none")) return 0;
        if (!strcmp(DG, "long")) return (ra == ca && rb == cb) || (ra + ca == 4 && rb + cb == 4);
        return (ra + ca) % 2 == 0;
    }
    return 1;
}

static void board(void) {
    for (int a = 0; a < 25; a++) {
        nn[a] = 0;
        for (int dr = -1; dr <= 1; dr++)
            for (int dc = -1; dc <= 1; dc++) {
                if (!dr && !dc) continue;
                int r = a / 5 + dr, c = a % 5 + dc;
                if (r < 0 || r > 4 || c < 0 || c > 4) continue;
                int b = r * 5 + c;
                if (!linked(a, b)) continue;
                int r2 = r + dr, c2 = c + dc, x = -1;
                if (r2 >= 0 && r2 <= 4 && c2 >= 0 && c2 <= 4 && linked(b, r2 * 5 + c2)) x = r2 * 5 + c2;
                nbr[a][nn[a]] = b;
                beyond[a][nn[a]] = x;
                hok[a][nn[a]] = RET || dr >= 0;
                nn[a]++;
            }
    }
}

static int get(int side, int h, uint32_t M) {
    if (__builtin_popcount(M) <= T) return 1;
    return AT(side, h, M);
}

/* ¿la liebre gana con algún salto (o cadena)? ; *open = algún hijo indeciso */
static int jump_eval(uint32_t M, int h, int started, int *open) {
    int any = 0;
    for (int i = 0; i < nn[h]; i++) {
        int b = nbr[h][i], c = beyond[h][i];
        if (c < 0 || !(M >> b & 1) || (M >> c & 1)) continue;
        any = 1;
        uint32_t M2 = M & ~(1u << b);
        if (MUL == 0 || MUL == 1) {
            int x = get(1, c, M2);
            if (x == 1) return 1;
            if (x == 0) *open = 1;
        }
        if (MUL >= 1 && jump_eval(M2, c, 1, open)) return 1;
    }
    if (MUL == 2 && started && !any) {
        int x = get(1, h, M);
        if (x == 1) return 1;
        if (x == 0) *open = 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "-t")) T = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "-d")) DG = argv[i + 1];
        else if (!strcmp(argv[i], "-r")) RET = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "-m")) MUL = atoi(argv[i + 1]);
    }
    board();
    V = calloc((uint64_t)50 << 25, 1);
    if (!V) return 1;
    int changed = 1, sweeps = 0;
    while (changed) {
        changed = 0;
        sweeps++;
        for (int h = 0; h < 25; h++)
            for (uint32_t M = 0; M < (1u << 25); M++) {
                if (M >> h & 1) continue;
                int k = __builtin_popcount(M);
                if (k <= T || k > 12) continue;
                /* mueve la liebre */
                if (!AT(0, h, M)) {
                    int open = 0, win = 0;
                    for (int i = 0; i < nn[h] && !win; i++) {
                        int b = nbr[h][i];
                        if (M >> b & 1) continue;
                        int x = AT(1, b, M);
                        if (x == 1) win = 1;
                        else if (x == 0) open = 1;
                    }
                    if (!win) win = jump_eval(M, h, 0, &open);
                    if (win) { AT(0, h, M) = 1; changed = 1; }
                    else if (!open) { AT(0, h, M) = 2; changed = 1; }
                }
                /* mueven los cazadores */
                if (!AT(1, h, M)) {
                    int open = 0, win = 0, moves = 0;
                    for (uint32_t mm = M; mm && !win; mm &= mm - 1) {
                        int a = __builtin_ctz(mm);
                        for (int i = 0; i < nn[a]; i++) {
                            int b = nbr[a][i];
                            if (!hok[a][i] || b == h || (M >> b & 1)) continue;
                            moves++;
                            int x = AT(0, h, (M & ~(1u << a)) | (1u << b));
                            if (x == 2) { win = 1; break; }
                            if (x == 0) open = 1;
                        }
                    }
                    if (win) { AT(1, h, M) = 2; changed = 1; }
                    else if (!open) { AT(1, h, M) = 1; changed = 1; } /* incluye sin movimientos */
                }
            }
        fprintf(stderr, "barrido %d\n", sweeps);
    }
    for (int k = T + 1; k <= 12; k++) {
        uint64_t a = 0, b = 0, c = 0;
        for (int s = 0; s < 2; s++)
            for (int h = 0; h < 25; h++)
                for (uint32_t M = 0; M < (1u << 25); M++) {
                    if ((M >> h & 1) || __builtin_popcount(M) != k) continue;
                    int x = AT(s, h, M);
                    if (x == 1) a++; else if (x == 2) b++; else c++;
                }
        fprintf(stderr, "capa k=%2d: liebre %llu, cazadores %llu, tablas %llu\n", k,
                (unsigned long long)a, (unsigned long long)b, (unsigned long long)c);
    }
    const char *nm[3] = {"tablas", "gana la liebre", "ganan los cazadores"};
    uint32_t b10 = (1u << 10) - 1;
    printf("T=%d diag=%s retroceso=%d multisalto=%d\n", T, DG, RET, MUL);
    for (int k = T + 1; k <= 12; k++) {
        uint64_t hs = 1469598103934665603ull;
        for (int s = 0; s < 2; s++)
            for (int h = 0; h < 25; h++)
                for (uint32_t M = 0; M < (1u << 25); M++)
                    if (!(M >> h & 1) && __builtin_popcount(M) == k)
                        hs = (hs ^ AT(s, h, M)) * 1099511628211ull;
        printf("suma capa k=%d: %016llx\n", k, (unsigned long long)hs);
    }
    if (T < 12) {
        const char *pts[4] = {"a3", "b3", "d3", "e3"};
        int sq[4] = {10, 11, 13, 14};
        for (int i = 0; i < 4; i++)
            for (int j = i + 1; j < 4; j++) {
                uint32_t M = b10 | 1u << sq[i] | 1u << sq[j];
                printf("12 cazadores (extra en %s,%s) | empieza liebre: %s | empiezan cazadores: %s\n",
                       pts[i], pts[j], nm[get(0, 12, M)], nm[get(1, 12, M)]);
            }
    }
    if (T < 11) {
        int ex[4] = {10, 11, 13, 14};
        for (int e = 0; e < 4; e++) {
            uint32_t M = b10 | 1u << ex[e];
            printf("11 cazadores (extra en %c3) | empieza liebre: %s | empiezan cazadores: %s\n",
                   'a' + ex[e] - 10, nm[get(0, 12, M)], nm[get(1, 12, M)]);
        }
    }
    if (T < 10)
        printf("10 cazadores | empieza liebre: %s | empiezan cazadores: %s\n",
               nm[get(0, 12, b10)], nm[get(1, 12, b10)]);
    return 0;
}
