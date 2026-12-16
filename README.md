# Multithreaded Physics Simulation (S1P5 - Sujet 3)

Moteur physique 2D à impulsions (C++20 / SFML 3) parallélisé sur CPU - **Sacha & Léo** (GTech 3).

## Compilation

- **Configuration recommandée :** `Release` (`x64`) pour les mesures de performance (également testé en `Debug`).
- Ouvrir la solution Visual Studio générée par CMake et compiler `09_Physics_SFML`.

## Lancement et contrôles

Au lancement sans argument, un menu console propose les 4 modes (aussi disponibles en ligne de commande) :

| Option | Argument    | Description                                                                    |
|:------ |:----------- |:------------------------------------------------------------------------------ |
| `1`    | aucun       | Mode fenêtré interactif avec HUD de temps par étape                            |
| `2`    | `--test`    | Comparaison mono vs multi sur 300 frames (vérification déterministe `TEST OK`) |
| `3`    | `--bench`   | Benchmark sur 1, 2, 4 et 8 threads (`Resultats/bench_physique.csv`)            |
| `4`    | `--capture` | Capture d'écran au bout de 120 frames (`Resultats/`)                           |

**Raccourcis clavier (mode fenêtre) :**

- `M` : basculer entre mono-thread et multithread
- `Flèche Haut` / `Flèche Bas` : changer le nombre de threads
- `C` : lancer/arrêter le mode Défi (ajout continu de balles tant que la simulation tient 60 FPS)
- `T` : enregistrer une trace (`Resultats/trace_physique.json` pour `ui.perfetto.dev`)

## Architecture multithread

- **Broad Phase (`CollisionDetector::BroadPhase`) :** grille uniforme ajustée dynamiquement à la boîte englobante des corps (`UniformGrid`), compaction mémoire (`BroadBody`, 12 octets) et recherche des paires parallélisée par lots de 256 corps via `ThreadPool::ParallelFor` avec fusion ordonnée (`memcpy`) pour garantir le déterminisme.
- **Narrow Phase (`CollisionDetector::NarrowPhase`) :** passage des matériaux par référence constante (`const Material&`) et précalcul du frottement combiné.
- **Solveur de contacts (`ContactSolver::SolveMulti`) :** coloration de graphe par masques binaires 64 bits (aucun mutex entre contacts d'une même couleur), structure compacte `SolverBody` (12 octets), distribution dynamique par paquets de 128 contacts et barrière utilisateur *spin-then-yield* (`StepSync`, alignée sur 64 octets).

## Record au Défi (60 FPS)

- **Score :** `[A_COMPLETER]` balles maintenues à 60 FPS en Release.