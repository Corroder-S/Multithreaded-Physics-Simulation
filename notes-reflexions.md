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

| threads | Integration | Broad phase | Narrow phase | Solveur | Sommets  | frame_mediane_ms | gain     |
|:------- |:----------- |:----------- |:------------ |:------- |:-------- |:---------------- |:-------- |
| 1       | 0.248327    | 16.9769     | 2.07391      | 20.4513 | 0.148573 | 39.534           | 1        |
| 2       | 0.243473    | 16.6595     | 2.06034      | 20.1909 | 0.144912 | 38.507           | 1.02667  |
| 4       | 0.246826    | 16.6612     | 2.04436      | 20.1544 | 0.14589  | 38.4921          | 1.02707  |
| 8       | 0.260516    | 17.1181     | 2.08716      | 20.5265 | 0.158085 | 39.8621          | 0.991769 |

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

| threads | Integration | Broad phase | Narrow phase | Solveur | Sommets  | frame_mediane_ms | gain     |
|:------- |:----------- |:----------- |:------------ |:------- |:-------- |:---------------- |:-------- |
| 1       | 0.243988    | 16.9524     | 1.2708       | 17.1736 | 0.143525 | 34.8002          | 1        |
| 2       | 0.244196    | 16.8729     | 1.26185      | 17.0634 | 0.141568 | 34.7085          | 1.00264  |
| 4       | 0.261688    | 17.2116     | 1.30114      | 17.257  | 0.152056 | 35.5151          | 0.979868 |
| 8       | 0.253758    | 16.9544     | 1.27023      | 17.2488 | 0.147937 | 34.8781          | 0.997765 |

On a une mediane de ~35ms par frame, donc au moins 50% des frames sont au dessus de 28.5fps.

On a donc une amélioration des performances globales de 13% environ.



### BroadPhase (Sacha et Léo)

Diagnostic (Very Sleepy en Release) :

- UniformGrid::Build et Sort coûtent presque rien (~0.5%), tout le temps part dans CollisionDetector::BroadPhase (~16.95 ms).
- Dans la boucle la plus profonde, pairs.push_back empêche le compilateur d'optimiser (aliasing mémoire), ce qui force à recharger grid.CellEnd(_cell) à chaque candidat.
- Gros coût d'accès mémoire/cache : on lit des Body complets (48 octets) en sautant partout en mémoire juste pour récupérer position et radius, et pas mal de bornes/calculs invariants sont refaits à chaque tour de boucle.

Idée (Léo):
Pour pouvoir rendre le processus thread safe, il faut séparer ce qui ne peut etre que séquentiel et partagé entre les threads, et ce qui doit être parallélisé et calculé uniquement sur les threads. Pour se faire, la construction de la grille , la taille du nombre d'élément a parcourir, le nombre maximum de colonne de la grille et de ligne sont calculé sur la partie séquentielle, qui ne peut être sur plusieurs thread. Pour le reste on attribue les éléments en lecture pour la partie parallelisable. Donc donner l'index de départ, l'index de fin qui représente les index des bodys, et aussi le premier body du vecteur entier. Ensuite, la fonction du thread va creer en local un vecteur de pair ou seront ajouté toute les paires correspondant aux bodies de lindex de depart et de fin. Ce vecteur sera retourné en fin de Fonction pour être récupéré.

Optimisations appliquées (sans changer l'ordre des paires pour garder --test OK) :

- Sortie des invariants de boucle : stockage de _slotEnd = grid.CellEnd(_cell), calcul des bornes min/max en X et Y avant les boucles, et mise en variables locales (_bx, _by, _br) du corps courant.

- Compaction mémoire avec une struct BroadBody (x, y, radius en 12 octets au lieu de 48) pour éviter de saturer le cache L1/L2 pendant le parcours des 9 cellules voisines.

- Simplification du filtre de doublons entre corps mobiles avec une comparaison non signée (unsigned int).

  
  ps : en testant les trois modifs séparément, c'est surtout la sortie des invariants de boucle qui fait gagner du temps (~14.16 ms), BroadBody seul est quasi neutre à cause du coût de copie et le filtre unsigned seul fait même perdre un peu. Par contre en combinant les trois, on obtient les meilleurs performances.

  

Après optimisation mono-thread de la BroadPhase, le benchmark a donné ce .csv :

| threads | Integration | Broad phase | Narrow phase | Solveur | Sommets  | frame_mediane_ms | gain     |
|:------- |:----------- |:----------- |:------------ |:------- |:-------- |:---------------- |:-------- |
| 1       | 0.224295    | 13.6638     | 1.16222      | 15.7274 | 0.138762 | 30.1486          | 1        |
| 2       | 0.223883    | 13.6909     | 1.16683      | 15.7933 | 0.136402 | 30.2096          | 0.997984 |
| 4       | 0.22659     | 13.7465     | 1.17083      | 15.7914 | 0.139887 | 30.3805          | 0.992367 |
| 8       | 0.223348    | 13.6637     | 1.16853      | 15.7843 | 0.138522 | 30.1568          | 0.999728 |

On a une mediane de ~30.1ms par frame, donc au moins 50% des frames sont au dessus de 33fps.


Au global sur le mono-thread, on est passé de ~39.5ms à ~30.1ms (environ 24% d'amélioration). La BroadPhase et le Solveur représentent maintenant ~97% du temps de calcul d'une frame, donc c'est clairement eux qu'on va implémenter en multithread en priorité./

### Benchmark sur le pc école
#### Avant (code d'origine)

| threads | Integration | Broad phase | Narrow phase | Solveur | Sommets | frame_mediane_ms | gain |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| 1 | 0.267236 | 20.0444 | 3.41905 | 27.195 | 0.21022 | 50.0083 | 1 |
| 2 | 0.273529 | 20.0087 | 3.37993 | 27.2568 | 0.216873 | 49.6962 | 1.00628 |
| 4 | 0.275508 | 20.0442 | 3.39991 | 27.387 | 0.217553 | 50.3241 | 0.993724 |
| 8 | 0.269974 | 20.0634 | 3.41158 | 27.2505 | 0.219482 | 50.1381 | 0.99741 |

Médiane à ~50 ms par frame (~20 fps).

#### Après (opti Solveur + NarrowPhase + BroadPhase)

| threads | Integration | Broad phase | Narrow phase | Solveur | Sommets | frame_mediane_ms | gain |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| 1 | 0.280415 | 18.4268 | 1.23704 | 16.1178 | 0.221978 | 35.1752 | 1 |
| 2 | 0.276459 | 18.0631 | 1.20336 | 15.8892 | 0.20979 | 34.7974 | 1.01086 |
| 4 | 0.291435 | 18.2486 | 1.21941 | 15.9992 | 0.21444 | 34.9693 | 1.00589 |
| 8 | 0.27458 | 18.3322 | 1.21804 | 16.0892 | 0.206303 | 35.1168 | 1.00166 |

Bilan sur le PC de l'école (1 thread) :
- Solveur : 27.20 ms -> 16.12 ms (-40.7 %)
- NarrowPhase : 3.42 ms -> 1.24 ms (-63.8 %)
- BroadPhase : 20.04 ms -> 18.43 ms (-8.1 %)
- Frame médiane : 50.01 ms -> 35.18 ms (~28.4 fps, soit ~29.7 % d'amélioration globale)
