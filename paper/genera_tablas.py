#!/usr/bin/env python3
"""Genera paper/tablas.tex a partir de liebre/resultados/.

Solo usa resultados que el verificador independiente ha confirmado: para cada
variante exige que liebre y verificador den el mismo texto (resultados
iniciales y sumas de cada capa) y los mismos recuentos por capa. Si alguna no
coincide o falta, se detiene sin escribir nada.
"""
import re
import sys
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
RES = RAIZ / "liebre" / "resultados"
SALIDA = Path(__file__).resolve().parent / "tablas.tex"

LETRA = {"ganan los cazadores": "H", "gana la liebre": "R", "tablas": "D"}
DIAG = {"full": "all", "long": "long only", "none": "none"}
MULTI = {"0": "no", "1": "optional", "2": "compulsory"}


def recuentos(log, _verificador=False):
    out = []
    for l in log.read_text().splitlines():
        m = re.search(r"capa k=\s*(\d+):.*?liebre (\d+), cazadores (\d+), tablas (\d+)", l)
        if m:
            out.append(tuple(int(x) for x in m.groups()))
    return out


BORRADOR = "--borrador" in sys.argv


def comprobada(v):
    a, b = RES / f"{v}.txt", RES / f"verif_{v}.txt"
    if BORRADOR:
        return a.read_text()
    if not (a.exists() and b.exists()):
        sys.exit(f"falta {v}")
    if a.read_text() != b.read_text():
        sys.exit(f"{v}: liebre y verificador no coinciden")
    ra, rb = recuentos(RES / f"{v}.log", False), recuentos(RES / f"verif_{v}.log", True)
    if not ra or ra != rb:
        sys.exit(f"{v}: recuentos distintos")
    return a.read_text()


def inicios(texto):
    """{(n, lugares): (liebre primero, cazadores primero)}"""
    r = {}
    for l in texto.splitlines():
        m = re.match(r"(\d+) cazadores(?: \(extra en ([^)]*)\))? \| empieza liebre: (.*?) \| empiezan cazadores: (.*)", l)
        if m:
            r[(int(m[1]), m[2] or "")] = (LETRA[m[3]], LETRA[m[4]])
    return r


def celda(ini, n, lado):
    vals = {k[1]: v[lado] for k, v in ini.items() if k[0] == n}
    distintos = sorted(set(vals.values()))
    if len(distintos) == 1:
        return distintos[0]
    # resultado mayoritario y excepciones con su colocación
    resto = [f"{lug.replace('3', '')}:{x}" for lug, x in sorted(vals.items()) if x != "H"]
    return "H; " + " ".join(resto) if "H" in distintos else " ".join(f"{l}:{x}" for l, x in sorted(vals.items()))


filas = []
total_pos = 0
for d in ["full", "long", "none"]:
    for r in ["1", "0"]:
        for m in ["1", "0", "2"]:
            v = f"t9d{d}r{r}m{m}"
            ini = inicios(comprobada(v))
            total_pos += sum(sum(x[1:]) for x in recuentos(RES / f"{v}.log", False))
            c = [celda(ini, n, s) for n in (12, 11, 10) for s in (0, 1)]
            filas.append(f"{DIAG[d]} & {'yes' if r == '1' else 'no'} & {MULTI[m]} & " + " & ".join(c) + r" \\")

extra = {}
for t in (8, 10, 11):
    v = f"t{t}dfullr1m1"
    texto = comprobada(v)
    extra[t] = (inicios(texto), recuentos(RES / f"{v}.log", False))
    total_pos += sum(sum(x[1:]) for x in extra[t][1])

k9 = [x for x in extra[8][1] if x[0] == 9][0]
_, liebre9, caz9, tablas9 = k9
n9 = liebre9 + caz9 + tablas9

# movilidad de la liebre en las posiciones de 9 cazadores que ganan los cazadores
# (liebre -t 8 -e, sobre la tabla ya verificada); 39 = tiene algún salto
mov = {}
for l in (RES / "movilidad_t8dfullr1m1.txt").read_text().splitlines():
    m = re.match(r"jugadas liebre=(\d+)\s+ganan cazadores (\d+)", l)
    if m:
        mov[int(m[1])] = int(m[2])
if mov.get(39, 0):
    sys.exit("hay posiciones ganadas por los cazadores en las que la liebre puede saltar")
max_mov = max(i for i, n in mov.items() if n)

macros = {
    "NineMaxMoves": str(max_mov),
    "NinePositions": f"{n9:,}".replace(",", "\\,"),
    "NineHunterWins": f"{caz9:,}".replace(",", "\\,"),
    "NineHunterPct": f"{100 * caz9 / n9:.1f}",
    "NineHarePct": f"{100 * liebre9 / n9:.0f}",
    "NineDrawPct": f"{100 * tablas9 / n9:.0f}",
    "TotalPositions": f"{total_pos / 1e9:.1f}",
}

with open(SALIDA, "w") as f:
    f.write("% Generado por genera_tablas.py a partir de liebre/resultados. No editar a mano.\n")
    f.write("\\newcommand{\\Borrador}{%s}\n" % ("BORRADOR: resultados sin verificar del todo" if BORRADOR else ""))
    for k, val in macros.items():
        f.write(f"\\newcommand{{\\{k}}}{{{val}}}\n")
    f.write("\\newcommand{\\VariantTable}{%\n")
    f.write("\\begin{tabular}{lll cc cc cc}\n\\hline\n")
    f.write(r"& & & \multicolumn{2}{c}{12 hunters} & \multicolumn{2}{c}{11 hunters} & \multicolumn{2}{c}{10 hunters} \\" "\n")
    f.write(r"Diagonals & Retreat & Multiple jumps & R first & H first & R first & H first & R first & H first \\" "\n\\hline\n")
    f.write("\n".join(filas) + "\n\\hline\n\\end{tabular}}\n")
    # sin pérdidas (T = n - 1), reglas por defecto
    f.write("\\newcommand{\\NoLossTable}{%\n\\begin{tabular}{lcc}\n\\hline\n")
    f.write(r"Start & R first & H first \\" "\n\\hline\n")
    for (n, lug), (a, b) in sorted(extra[11][0].items()):
        f.write(f"12 hunters, extra on {lug} & {a} & {b} \\\\\n")
    for (n, lug), (a, b) in sorted(extra[10][0].items()):
        if n == 11:
            f.write(f"11 hunters, extra on {lug} & {a} & {b} \\\\\n")
    t9 = inicios(comprobada("t9dfullr1m1"))
    a, b = t9[(10, "")]
    f.write(f"10 hunters & {a} & {b} \\\\\n\\hline\n\\end{{tabular}}}}\n")
print("escrito", SALIDA)
