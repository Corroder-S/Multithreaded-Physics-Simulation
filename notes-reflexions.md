# Notes de réflexion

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

| threads | Integration | Broad phase | Narrow phase | Solveur | Sommets  | frame_mediane_ms | gain     |
|:------- |:----------- |:----------- |:------------ |:------- |:-------- |:---------------- |:-------- |
| 1       | 0.267236    | 20.0444     | 3.41905      | 27.195  | 0.21022  | 50.0083          | 1        |
| 2       | 0.273529    | 20.0087     | 3.37993      | 27.2568 | 0.216873 | 49.6962          | 1.00628  |
| 4       | 0.275508    | 20.0442     | 3.39991      | 27.387  | 0.217553 | 50.3241          | 0.993724 |
| 8       | 0.269974    | 20.0634     | 3.41158      | 27.2505 | 0.219482 | 50.1381          | 0.99741  |

Médiane à ~50 ms par frame (~20 fps).

#### Après (opti Solveur + NarrowPhase + BroadPhase)

| threads | Integration | Broad phase | Narrow phase | Solveur | Sommets  | frame_mediane_ms | gain    |
|:------- |:----------- |:----------- |:------------ |:------- |:-------- |:---------------- |:------- |
| 1       | 0.280415    | 18.4268     | 1.23704      | 16.1178 | 0.221978 | 35.1752          | 1       |
| 2       | 0.276459    | 18.0631     | 1.20336      | 15.8892 | 0.20979  | 34.7974          | 1.01086 |
| 4       | 0.291435    | 18.2486     | 1.21941      | 15.9992 | 0.21444  | 34.9693          | 1.00589 |
| 8       | 0.27458     | 18.3322     | 1.21804      | 16.0892 | 0.206303 | 35.1168          | 1.00166 |

Bilan sur le PC de l'école (1 thread) :

- Solveur : 27.20 ms -> 16.12 ms (-40.7 %)
- NarrowPhase : 3.42 ms -> 1.24 ms (-63.8 %)
- BroadPhase : 20.04 ms -> 18.43 ms (-8.1 %)
- Frame médiane : 50.01 ms -> 35.18 ms (~28.4 fps, soit ~29.7 % d'amélioration globale)

## Optimisation Multithread

### Solveur (Sacha)

Problème de départ :

- Dans la résolution des contacts, plusieurs collisions touchent souvent la même balle. Si deux threads résolvent ces contacts en même temps, ils modifient la même vitesse en parallèle (data race) et l'ordre change d'une frame à l'autre (`--test` échoue).

- Mettre un `std::mutex` par balle ou par contact est impossible : le verrou coûterait plus cher que le calcul lui-même.

Coloration de graphe et mémoire :

- En triant les contacts par couleurs avant la boucle, deux contacts d'une même couleur ne touchent jamais la même balle mobile. On peut donc les résoudre en parallèle sans aucun verrou.

- Par contre, entre deux couleurs, on retombe sur les mêmes balles : il faut attendre que tous les threads aient fini la couleur `c` avant de passer à `c+1`.

- Pour éviter de trimballer tout l'objet `Body` (48 octets) dans la boucle, on copie juste les vitesses et masses inverses dans un `SolverBody` de 12 octets, et on range les contacts à la suite par couleur (`coloredContacts` + `colorOffsets`) pour lire en continu dans le cache.

Pourquoi pas `ParallelFor` dans le solveur :

- Avec 10 itérations et environ 6 à 8 couleurs, on a ~80 attentes par sous-pas (plus de 300 par frame).

- Relancer `ParallelFor` à chaque couleur voudrait dire verrouiller la file du `ThreadPool`, réveiller les workers et les rendormir 80 fois pour des calculs qui durent parfois quelques microsecondes. Ça coûterait trop cher.

- Du coup, `SolveMulti` lance les workers une seule fois pour tout le sous-pas (le thread principal bosse aussi), et les threads se synchronisent tout seuls entre eux.

Paquets de contacts et barrière (`StepSync`) :

- Dans une couleur, les threads piochent des paquets de 128 contacts au fur et à mesure avec `nextIndex.fetch_add(128, memory_order_relaxed)`. Si un thread se fait ralentir par Windows, les autres prennent la suite automatiquement.

- À la fin d'une couleur, chaque thread fait `arrived.fetch_add(1, memory_order_release)` (pour que les autres voient bien ses modifs de vitesses) et attend dans une boucle avec `load(memory_order_acquire)`.

- Dans cette boucle, il vérifie en boucle active pendant 64 tours (si l'écart n'est que de quelques nanosecondes, il repart direct), puis il fait `std::this_thread::yield()` pour pas bloquer le CPU si un thread est en retard.

- Chaque couple `(itération, couleur)` a sa propre case dans `stepSyncs`, donc pas besoin de remettre les compteurs à zéro entre deux couleurs.

Pourquoi pas `std::barrier` :

- Techniquement `std::barrier` marcherait et passerait `--test`, mais on perdrait en perfs (surtout à 8 threads) et ce serait plus galère à gérer :

- Coût du réveil Windows : `std::barrier::arrive_and_wait()` endort vite les threads via l'OS (`WaitOnAddress`). Sur ~320 attentes par frame pour des calculs très courts, réveiller le thread via Windows coûte parfois plus cher que le calcul. Avec `StepSync`, les 64 tours d'attente active évitent ça.

- Nombre de threads variable : `std::barrier` bloque son nombre de threads à la création (on peut pas le réaugmenter sans détruire et recréer l'objet). Comme le nombre de threads utiles change d'une frame à l'autre selon le nombre de contacts (et avec Haut/Bas ou `--bench`), `ArriveAndWait(_totalThreads)` est beaucoup plus simple.

- Mémoire : `std::barrier` ne peut pas se copier ni se mettre dans un `vector` directement, et il faut gérer `nextIndex` dans un autre tableau à côté. `StepSync` met `nextIndex` et `arrived` au même endroit, aligné sur 64 octets (`alignas(64)`) pour éviter le false sharing, avec une case par tour.

Déterminisme et limites :

- Déterminisme (`--test`) : `SolveMono` et `SolveMulti` font exactement la même chose (mêmes couleurs, même ordre d'itérations). Comme les balles d'une même couleur sont indépendantes, l'ordre dans lequel les threads prennent les paquets de 128 ne change rien au résultat — le checksum reste identique.

- Fins de couleurs : les premières couleurs ont des milliers de contacts et occupent bien les 8 threads, mais les dernières couleurs (les quelques contacts restants du graphe) ont parfois moins de 128 contacts. Un seul thread prend le paquet pendant que les 7 autres attendent à la barrière : c'est pour ça que le gain plafonne à 8 threads.

- Taille des paquets : 128 contacts marche bien. Descendre à 64 pourrait réduire un peu l'attente sur les couleurs moyennes, mais en dessous (16 ou 32), les threads risquent de se gêner sur le `fetch_add`.

- Préparation séquentielle : la coloration et la copie vers `SolverBody` restent sur un seul thread. S'il y a très peu de balles, le multithread n'apporte rien, par contre dès que les 20 000 balles s'entassent ça devient rentable.

### BroadPhase (Léo)

Problème de départ:

- La BroadPhase fonctionne uniquement en mono thread, si on essaie de Multithreader le calcul et de séparer les élements du tableau en travaillant directement sur le tableau de pair, il y aura une data race, car les thread écrirons sur le même vecteur. 
- Il faut que le multithread et le monothread ai les mêmes interactions avec des variables de départ identiques, donc il faut aussi que le vecteur de pair de la broadphase sur plusieurs thread soit le même que celui en monothread. 
- La grille de position des balles(bodies) de la scène prend la taille maximale de l'écran. Il peut donc y avoir beaucoup de cellule vide qui peuvent etre traité dans le sort de la grille.
  Calcul localisé sur le thread puis synchronisé :
- Pour la partie parallélisée des threads, il faut écrire uniquement sur un vecteur localisé. Donc il faut que thread effectue les calculs et n'écris que sur son vecteur local, présent dans son scope. 
- Pour synchroniser les threads une fois que tout les threads ont terminé on récupère les valeurs en sortie et on les intègres dans le vecteur de retour de la BroadPhase qui fait parti du thread principal.
  Ordonner les valeurs:
- Il faut préserver l'ordre des valeurs de sortie, pour éviter que les thread ne place des valeurs avant d'autre thread dans le vecteur de retour de la BroadPhase, impliquant que la version monothread et la version multithread ne donnent pas le même résultat. 
- Un vecteur de vecteurs est utilisé : l'index d'itération du vecteur principal correspond au batch, et chaque sous-vecteur contient les paires trouvées par ce batch. Les sous-vecteurs sont ensuite concaténés dans le vecteur de résultat de la BroadPhase.  
  Borner la grille aux positions des balles
- Pour éviter un maximum que des zones de la grille soient vides et inutilisées et malgré tout pris en compte dans le build de celle ci, on borne la construction de la grille en minimum a la position la plus basse d'une balle, et en maximum de grille la position la plus grande d'une balle.

## Nettoyage et fin

- Découpage de `ContactSolver` : on a sorti `StepSync::Reset()`, `StepSync::ArriveAndWait()`, `SolveColor()` et `SolveRange()`, et mis `ChunkSize = 128` en constante dans la classe. Ça change rien aux perfs en Release (tout est inliné par le compilateur), mais `SolveMulti` est beaucoup plus lisible.
- Remise au propre des conventions sur tout le projet (`CollisionDetector`, `ContactSolver`, `PhysicsWorld`, `UniformGrid`) : membres en `camelCase` (`maxRow`, `maxCol`, `inverseCellSize`), paramètres et variables locales en `_camelCase` (`_firstMoving`, `_localPairs`, etc.), `FindPairs(...) const`, et suppression du code mort.
- Demain matin sur PC école en Release : lancer `--bench` (1, 2, 4, 8 threads) pour récupérer le `.csv` final et prendre la capture Perfetto (touche `T`) pour le rapport.



###Résultats multithread (tableau final)

| Threads | Integration | Broad Phase | Narrow Phase | Solveur | Frame med. | Gain |
|:-------:|:-----------:|:-----------:|:------------:|:-------:|:----------:|:----:|
| 1       | 0.25 ms     | 16.5 ms     | 1.3 ms       | 12.1 ms | 29.7 ms    | x1.0 |
| 2       | 0.24 ms     | 8.9 ms      | 1.3 ms       | 9.4 ms  | 19.5 ms    | x1.5 |
| 4       | 0.24 ms     | 4.5 ms      | 1.2 ms       | 5.5 ms  | 11.4 ms    | x2.6 |
| 8       | 0.24 ms     | 2.8 ms      | 1.2 ms       | 4.2 ms  | 8.4 ms     | x3.5 |

Bilan de 1 à 8 threads :

- **Frame médiane** : `29.7 ms` (33.7 fps) → **`8.4 ms` (119.0 fps)** (`-71.7 %`, **x3.5** sur le tableau, exact `x3.54`) — largement sous les `16.67 ms` des 60 fps (`8.27 ms` de marge pour le rendu)
- **Broad Phase** : `16.5 ms` → **`2.8 ms`** (`-83.0 %`, **x5.89**)
- **Solveur** : `12.1 ms` → **`4.2 ms`** (`-65.3 %`, **x2.88**)
- **Narrow Phase** : `1.3 ms` → **`1.2 ms`** (`-7.7 %`, **x1.08**, restée séquentielle)
- **Integration** : `0.25 ms` → **`0.24 ms`** (`-4.0 %`, **x1.04**)
- **Répartition à 8T** (sur `8.44 ms` cumulés, hors `Sommets`) : Solveur `49.8 %`, Broad Phase `33.2 %`, Narrow Phase `14.2 %`, Integration `2.8 %`

### Challenge final (60 fps)

- Mono (PC perso) : **~8 500 balles**
- Multithread (PC école) : **~23 000 balles** (**x2.71**, `+171 %` à titre indicatif car deux machines différentes — le PC école étant pourtant x1.26 plus lent en mono : `50.01 ms` vs `39.53 ms`)