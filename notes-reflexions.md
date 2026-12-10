# Notes de réflexion JOUR 1 et 2

## Premier benchmark

Lecture de la trace sur https://ui.perfetto.dev/

Un cycle de calcul est composé de :

- 4 répétitions de la séquence de calcul de collision / position : BroadPhase -> NarrowPhase -> Solveur -> Intégration
- 1 séquence de rendu / affichage : Sommets -> Rendu -> Intégration

Sur le pc personnel de Sacha, la BroadPhase prend en moyenne 8x plus de temps que la NarrowPhase d'après le benchmark en csv. (5x d'après la trace)
Le Solveur prend en moyenne 1.3x plus de temps que la BroadPhase.
Les deux représentent la majeure partie du temps de calcul global.

Le premier benchmark en mono a donné ce .csv :

| threads | Integration | Broad phase | Narrow phase | Solveur | Sommets | frame_mediane_ms | gain |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| 1 | 0.248327 | 16.9769 | 2.07391 | 20.4513 | 0.148573 | 39.534 | 1 |
| 2 | 0.243473 | 16.6595 | 2.06034 | 20.1909 | 0.144912 | 38.507 | 1.02667 |
| 4 | 0.246826 | 16.6612 | 2.04436 | 20.1544 | 0.14589 | 38.4921 | 1.02707 |
| 8 | 0.260516 | 17.1181 | 2.08716 | 20.5265 | 0.158085 | 39.8621 | 0.991769 |


On a une mediane de ~40ms par frame, donc au moins 50% des frames sont au dessus de 25fps.


## Challenge

Après 10 lancement du challenge, on atteint systématiquement 8500 balles tenues à 60fps sur le pc personnel de Sacha.

Le rendu reste la partie du calcul global la plus lourde SEULEMENT entre 0 et 3000 balles environ, au dela la BroadPhase et le solveur le dépasse largement.

Point intéressant : la partie rendu a un coût en performance fixe qui ne dépend pas ou peu du nombre de balles gérées (~1.8ms par frame pour 2000 balles -> ~1.9ms par frame pour 7000 balles, oscillation 1.8 -> 2 ms par frame). Donc pas prioritaire sur l'optimisation en multithreading.


## Optimisation MonoThread

### Solver (Sacha)

Remarque : le solveur est appelé 10 fois pour chaque contact, ce qui explique la lourdeur du processus. En baissant le nombre d'itérations à 1, on obtient de bien meilleurs résultats (12154 balles à 60fps sur le challenge contre 8500 en temps normal) mais ça donne un effet d'"écrasement" sur le rendu, donc on n'y touche pas (le sujet impose de garder l'algo tel quel).

Diagnostic (Profileur VS en Release + .pdb ) :
- ContactSolver::Solve prend ~50 % du temps CPU total sur 1 thread.
- Dans la boucle des 10 itérations (SolveContact), on paie à chaque contact des copies de shared_ptr< const Material > et un sqrt() recalculé 10 fois de suite

Optimisations appliquées (sans changer le calcul physique) :
- Suppression des copies de shared_ptr : utilisation de références constantes (const Material&) dans NarrowPhase et retrait de l'accès aux matériaux dans SolveContact (évite les incréments atomiques du compteur de références et les sauts mémoire).
ps : ça a aussi optimisé la partie Narrow Phase

- Précalcul du frottement : calcul de sqrt(frictionA * frictionB) une seule fois en NarrowPhase (stocké dans Contact) au lieu de le refaire à chacune des 10 itérations.


Après  une première optimisation mono-thread du solveur, le benchmark a donné ce .csv :

| threads | Integration | Broad phase | Narrow phase | Solveur | Sommets | frame_mediane_ms | gain |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| 1 | 0.243988 | 16.9524 | 1.2708 | 17.1736 | 0.143525 | 34.8002 | 1 |
| 2 | 0.244196 | 16.8729 | 1.26185 | 17.0634 | 0.141568 | 34.7085 | 1.00264 |
| 4 | 0.261688 | 17.2116 | 1.30114 | 17.257 | 0.152056 | 35.5151 | 0.979868 |
| 8 | 0.253758 | 16.9544 | 1.27023 | 17.2488 | 0.147937 | 34.8781 | 0.997765 |

On a une mediane de ~35ms par frame, donc au moins 50% des frames sont au dessus de 28.5fps.

On a donc une amélioration des performances globales de 14% environ.


