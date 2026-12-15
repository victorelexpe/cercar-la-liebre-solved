#!/bin/zsh
# Recalcula todo: las 18 variantes con T=9 y las comprobaciones extra con T=8,
# 10 y 11 (reglas por defecto), primero con liebre y después con el verificador
# independiente, y compara (recuentos, suma de cada capa y posiciones iniciales).
cd "$(dirname $0)"
rm -f resultados/*.txt resultados/*.log
lista() {
  for d in full long none; do for r in 1 0; do for m in 1 0 2; do echo "-t 9 -d $d -r $r -m $m"; done; done; done
  for t in 8 10 11; do echo "-t $t -d full -r 1 -m 1"; done
}
nombre='$(echo {} | tr -d " -")'
lista | xargs -P 6 -I{} zsh -c "./liebre {} > resultados/$nombre.txt 2> resultados/$nombre.log"
lista | xargs -P 6 -I{} zsh -c "./verificador {} > resultados/verif_$nombre.txt 2> resultados/verif_$nombre.log"
./compara.sh
