# Cercar la liebre, solved

[![Note DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.25241832.svg)](https://doi.org/10.5281/zenodo.25241832) [![Code DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.25241237.svg)](https://doi.org/10.5281/zenodo.25241237)

*Cercar la liebre* ("corner the hare") is described on fol. 91v of Alfonso X's *Libro de los juegos* (Escorial, MS T.I.6, 1283). Murray called it "the earliest example of a hunt-game". One player has a single hare that cannot be captured. The other has twelve, eleven or ten hunters that must trap it.

This repository solves the game by retrograde analysis, under every reading of the rules that the source leaves open, and checks every result with a second, independent program.

**Result.** With twelve hunters, the hunters win in all 18 rule variants, for every placement of the extra hunters and whoever moves first. With eleven or ten they win in every variant in which hunters may move backwards. The hare wins from the initial position in no variant. This confirms the manuscript: the hunters can trap the hare with twelve, eleven or ten pieces "if they know how to play it well".

The note is [`paper/note.pdf`](paper/note.pdf) (source `paper/note.tex`), archived on Zenodo: [doi:10.5281/zenodo.25241832](https://doi.org/10.5281/zenodo.25241832). The code and results are archived separately: [doi:10.5281/zenodo.25241237](https://doi.org/10.5281/zenodo.25241237).

## The source

Critical transcription in Golladay (2007, p. 1372); the English translation given there is on p. 625.

> El iuego que llaman de cercar la liebre quesse iuega otrossi en ell alquerque de doze. [...] toman un trebeio & ponenlo en medio dell Alquerque. & ponen doze dotra color en Az a sso el o onze o diez segunt ponen entressi so postura aquellos quel an de iogar. Et iuegan lo desta guisa ha de andar primero aquell trebeio. & los otros quantos quier que sean luego empos ell. Et aquel trebeio solo es atreguado quel no an de leuar mas an lo de encerrar en una casa; de guisa que no haya otra do yr. Et el leuara delos otros quantos pudiere passando sobrellos; segunt dixiemos duna raya a otra en derecho. & depues que aquel trebeio leuare uno delos otros; nol podran encerrar. pero si los trebeios fueren doze; por leuar uno fican onze. & pueden lo leuar con ellos alli do quieren. esso mismo faran con diez silo bien sopieren iogar. mas si delos diez leuare uno; los nueue que fincan nunqua lo pueden encerrar en ninguna manera. & pierden por y el iuego.

What the text fixes:

- The hare starts in the centre and **moves first**.
- There are 12, 11 or 10 hunters "en Az a sso el", in formation below the hare, as the players agree. The text does not say on which points.
- The hare cannot be captured ("atreguado"). The hunters must enclose it until it has nowhere to go.
- The hare captures by jumping in a straight line and takes "quantos pudiere", as many as it can.
- With 12 hunters, losing one does not matter. With 10 the hunters can still win "silo bien sopieren iogar", if they play well. With 9 they "nunqua lo pueden encerrar en ninguna manera", never can trap it in any way.

What it leaves open: whether hunters may step backwards, which diagonals the board has, whether multiple jumps are allowed, and where the extra hunters stand.

## Rules solved

- 5×5 alquerque board, points a1–e5, rank 1 on the hunters' side.
- Both sides step to an adjacent empty point along a line.
- The hare captures by leaping over an adjacent hunter to the empty point beyond. Captures are not compulsory. Hunters do not capture.
- Start: hare on c3; ten hunters on ranks 1–2; extra hunters on rank 3 (every placement is tried).
- The hunters win when the hare cannot move. The hare wins when at most T hunters remain (T = 9 in the source).
- A player who cannot move loses; this can only happen to the hunters when they may not step backwards.
- Positions that neither side can force are draws.

Options of both programs:

| Option | Values | Open point |
|---|---|---|
| `-d` | `full` / `long` / `none` | Diagonals: all, only the two long ones, none |
| `-r` | `1` / `0` | Hunters may step backwards, or not |
| `-m` | `1` / `0` / `2` | Multiple jumps: optional, not allowed, compulsory once started |
| `-t` | number | The hare wins with at most T hunters left |
| `-n` | number | Largest number of hunters to solve (default 12) |

The value is reported for both sides moving first, so there is no option for it.

The Ludii rule sets fall among these variants. "Alfonso X" is `-d full -r 1 -m 0`, "Murray" is `-d full -r 1 -m 1`, and the "Less Diagonal" board is `-d long`.

## Programs

- `liebre/liebre.c`: the solver. It works layer by layer on the number of hunters, with combinatorial indexing and move counters, and propagates through un-moves. One variant is about 360 million positions and takes about three minutes on a laptop, with about 1 GB of memory.
- `liebre/verificador.c`: an independent verifier that shares no code with the solver. It indexes positions by bitmask and sweeps forward to a fixed point, without un-moves. It needs about 1.7 GB of memory.
- `liebre/todo.sh`: runs both programs on the 18 variants with T = 9 and on three extra thresholds (T = 8, 10, 11), then calls `compara.sh`.
- `liebre/compara.sh`: compares solver and verifier: counts per layer, a checksum of every layer's value table, and every starting position.
- `liebre/mutaciones.sh`: plants five deliberate bugs in copies of the solver and checks that the comparison catches each of them.
- `paper/genera_tablas.py`: builds the tables of the note from `liebre/resultados/`. It refuses to run unless every result is verified.

Code comments and program output are in Spanish.

```sh
cd liebre
cc -O3 -o liebre liebre.c
cc -O3 -o verificador verificador.c
./liebre -t 9 -d full -r 1 -m 1      # one variant
./todo.sh                            # everything, then the comparison
./mutaciones.sh                      # mutation tests
cd ../paper && python3 genera_tablas.py && tectonic note.tex
```

## Results

The full table is in the note. In short, with T = 9:

- **12 hunters:** the hunters win in all 18 variants, for all 6 placements of the extra hunters, whoever moves first.
- **11 and 10 hunters:** the hunters win in every variant with backward moves. Without backward moves, some starting positions are draws:
  - All diagonals: draw with 10 hunters. Draw with 11 when the extra hunter is on b3 or d3 and the hare moves first.
  - Long diagonals only: draw with 10 hunters when the hunters move first.
- The hare wins from the initial position in no variant.

With Murray's reading (all diagonals, backward moves, optional multiple jumps), twelve hunters with the extras on a3+e3, a3+b3 or d3+e3 win without losing a single piece. With the other placements the hare can take at least one hunter.

With nine hunters (T = 8), the hunters win only 1.0% of positions (674,492 of 65,375,200), in all of which the hare is already nearly enclosed. The hare wins 47% and 52% are draws. So Alfonso's "never in any way" holds for all but these few positions.

**Verification:** in all 21 runs, the solver and the verifier agree on every count, every layer checksum and every starting position: about 7.3 billion position values. All five planted bugs are detected.

## References

- S. Musser Golladay, *Los libros de acedrex dados e tablas: Historical, artistic and metaphysical dimensions of Alfonso X's Book of Games*, PhD dissertation, University of Arizona, 2007.
- H. J. R. Murray, *A History of Board-Games Other Than Chess*, Oxford, 1952.
- Ludii Portal, [Cercar La Liebre](https://ludii.games/details.php?keyword=Cercar%20La%20Liebre).

## How to cite

V. H. Elexpe Ahamri, *Cercar la liebre, the hunt game of Alfonso X's Libro de los juegos (1283), is a win for the hunters*, 2026. Zenodo, [doi:10.5281/zenodo.25241832](https://doi.org/10.5281/zenodo.25241832). Code and results: [doi:10.5281/zenodo.25241237](https://doi.org/10.5281/zenodo.25241237).

## License

Code (`liebre/*.c`, `liebre/*.sh`, `paper/genera_tablas.py`): MIT, see `LICENSE`. Note and results (`paper/note.tex`, `paper/note.pdf`, `paper/tablas.tex`, `liebre/resultados/`): CC BY 4.0, see `LICENSE-CC-BY-4.0`.
