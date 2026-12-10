# Notes de réflexion JOUR 1 et 2

## Premier benchmark

Lecture de la trace sur https://ui.perfetto.dev/

Un cycle de calcul est composé de :

- 4 répétitions de la séquence de calcul de collision / position : BroadPhase -> NarrowPhase -> Solveur -> Intégration
- 1 séquence de rendu / affichage : Sommets -> Rendu -> Intégration

Sur le PC de l'école (4GHz pendant la simulation) La BroadPhase prend en moyenne 5x plus de temps que la NarrowPhase.
Le Solveur prend en moyenne 1.5x plus de temps que la BroadPhase
Les deux représentent la majeure partie du temps de calcul des collisions

Le premier benchmark en mono a donné ce .csv :

| threads | Integration | Broad phase | Narrow phase | Solveur | Sommets | frame_mediane_ms | gain |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| 1 | 0.267236 | 20.0444 | 3.41905 | 27.195 | 0.21022 | 50.0083 | 1 |
| 2 | 0.273529 | 20.0087 | 3.37993 | 27.2568 | 0.216873 | 49.6962 | 1.00628 |
| 4 | 0.275508 | 20.0442 | 3.39991 | 27.387 | 0.217553 | 50.3241 | 0.993724 |
| 8 | 0.269974 | 20.0634 | 3.41158 | 27.2505 | 0.219482 | 50.1381 | 0.99741 |


On a une mediane de ~50ms par frame, donc au moins 50% des frames sont au dessus de 20fps.


## Challenge

Après 10 lancement du challenge, on atteint systématiquement 6500 balles tenues à 60fps sur le pc de l'école.

Le rendu reste la partie du calcul global la plus lourde entre 0 et 3000 balles environ, au dela la BroadPhase et le solveur le dépasse largement.

Point intéressant : la partie rendu a un coût en performance fixe qui ne dépend pas ou peu du nombre de balles gérées (~2.5ms par frame pour 2000 balles -> ~2.5ms par frame pour 7000 balles, oscillation 2.4 - 2.8 ms par frame). Donc pas prioritaire sur l'optimisation en multithreading.


## Optimisation MonoThread

### Solver

Remarque : le solveur est appelé 10 fois pour chaque contact, ce qui explique la lourdeur du processus. En baissant le nombre d'itérations à 1, on obtient de bien meilleurs résultats (9500 billes à 60fps sur le challenge) mais donne un effet d'"écrasement" sur le rendu, donc on y touche pas.

