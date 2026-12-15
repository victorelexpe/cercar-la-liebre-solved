#!/bin/zsh
# Compara cada variante del solver con el verificador independiente.
cd "$(dirname $0)/resultados"
for f in t[0-9]*.txt; do
  v=${f%.txt}
  [ -s verif_$v.txt ] || { echo "PENDIENTE $v"; continue; }
  a=$(grep capa $v.log | sed -E 's/ +[0-9]+ posiciones \|//;s/ +/ /g')
  b=$(grep capa verif_$v.log | sed -E 's/ +/ /g')
  if [ -n "$a" ] && [ "$a" = "$b" ] && diff -q $v.txt verif_$v.txt >/dev/null; then echo "IGUAL $v"; else echo "DISTINTO $v"; fi
done
