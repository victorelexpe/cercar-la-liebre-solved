#!/bin/zsh
# Pruebas de mutación: se introducen errores a propósito en copias de liebre.c y
# se comprueba que sus recuentos ya no coinciden con los del verificador
# independiente (resultados/verif_*.log). La copia "control" no cambia nada y
# debe coincidir. Requiere haber corrido antes el verificador en las variantes
# t9dfullr1m1 y t9dfullr0m1.
cd "$(dirname $0)"
M=$(mktemp -d)
ref() { grep "capa k=$2" resultados/verif_$1.log | sed -E 's/ +/ /g'; }
run() { "$@" 2>&1 >/dev/null | grep "capa k=" | tail -1 | sed -E 's/ +[0-9]+ posiciones \|//;s/ +/ /g'; }
mut() { # nombre, sed, capa, variante de referencia, opciones
  sed "$2" liebre.c > $M/$1.c
  [ "$1" != control ] && cmp -s liebre.c $M/$1.c && { echo "$1: la mutación no se aplicó"; return; }
  cc -O3 -w -o $M/$1 $M/$1.c
  got=$(run $M/$1 -t 9 -n $3 ${=5})
  if [ "$1" = control ]; then [ "$got" = "$(ref $4 $3)" ] && echo "control ($5): coincide, bien" || echo "control ($5): NO coincide"
  else [ "$got" = "$(ref $4 $3)" ] && echo "$1: NO DETECTADA" || echo "$1: detectada"; fi
}
mut control 's/x/x/' 10 t9dfullr1m1 ""
mut control 's/x/x/' 10 t9dfullr0m1 "-r 0"
mut salto_sin_diagonal 's/if (c < 0 || (M >> c \& 1)) continue;/if (c < 0 || (M >> c \& 1) || (d \& 1)) continue;/' 10 t9dfullr1m1 ""
mut cazador_sin_lateral 's/hunter_ok\[p\]\[d\] = RETREAT || r2 >= r;/hunter_ok[p][d] = (RETREAT || r2 >= r) \&\& r2 != r;/' 10 t9dfullr1m1 ""
mut sin_multisalto 's/RETREAT = 1, MULTI = 1,/RETREAT = 1, MULTI = 0,/' 11 t9dfullr1m1 ""
mut contador_mas_uno 's/else cnt\[base\] = c > 255 ? 255 : c;/else cnt[base] = c + 1 > 255 ? 255 : c + 1;/' 10 t9dfullr1m1 ""
mut cazador_atrapado_gana 's/else { v\[base + 1\] = HARE; q\[qt++\] = base + 1; continue; }/else { v[base + 1] = HUNT; q[qt++] = base + 1; continue; }/' 10 t9dfullr0m1 "-r 0"
rm -rf $M
