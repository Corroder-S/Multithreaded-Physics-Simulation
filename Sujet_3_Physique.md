# Sujet 3 - Physique

## Le programme

Des milliers de balles tombent d'un silo, à gauche, traversent une forêt de picots et s'entassent au fond. Chaque corps a un matériau (acier, caoutchouc ou bois) qui fixe son rebond et son frottement.

C'est un petit moteur physique à impulsions. Chaque frame est découpée en 4 sous-pas. Un sous-pas enchaîne l'intégration des vitesses, la broad phase (une grille donne les paires de corps proches), la narrow phase (le contact exact pour chaque paire), le solveur (10 passes sur tous les contacts), puis l'intégration des positions.

Le code est réparti en petites classes : PhysicsWorld (le monde et son pipeline), CollisionDetector (broad et narrow phase), ContactSolver (le solveur), MaterialLibrary (les matériaux), BodyRenderer (les sommets), et PhysicsWindow, PhysicsTest, PhysicsBench pour les trois façons de lancer le programme. La grille vient de Common/UniformGrid.h.

Le code fonctionne et donne le bon résultat, mais il tourne sur un seul thread, et il est lent.


## Ce qui est demandé

Rendre le moteur multithread. Le mode mono doit rester disponible (touche M), et votre mono et votre multi doivent donner exactement le même résultat : le test doit afficher TEST OK. Vous pouvez changer l'ordre dans lequel les contacts sont résolus par rapport au code de départ, à condition que le mono et le multi suivent le même.

Attention : le solveur modifie les deux corps de chaque contact. Deux contacts qui partagent un corps ne peuvent pas être traités en même temps.

Ensuite, aller le plus vite possible. Le défi (touche C) ajoute des balles tant que le programme tient 60 images par seconde ; votre record sert de score.

Le code de départ contient plusieurs choix qui ne gênent pas en mono, mais qui vont casser ou ralentir votre version multithread. Vous n'avez pas à changer les algorithmes : le travail porte sur le multithreading. On ne vous dit pas où sont ces choix : c'est à vous de les trouver, en mesurant.

Pour chaque problème que vous trouvez, on attend trois choses dans le rapport : la mesure qui le met en évidence, la solution que vous avez retenue et pourquoi vous l'avez préférée aux autres, et la mesure après correction. Ajouter un mutex qui rend tout séquentiel ne compte pas comme une solution.


## Les outils

Lancez le programme avec F5 : un menu s'affiche dans la console.

- 1 ouvre la fenêtre. Le HUD affiche le temps de chaque étape et un graphe des dernières frames.
- 2 lance le test : le mono et le multi sont comparés pendant 300 frames.
- 3 lance le bench : 1, 2, 4 et 8 threads sans fenêtre, résultats dans bench_physique.csv.
- 4 enregistre une capture d'écran au bout de 120 frames, puis ferme.

Les mêmes modes existent en argument (--test, --bench, --capture), si vous préférez lancer sans menu.

Les fichiers produits (résultats du bench en .csv, captures en .png, traces en .json) sont rangés dans le dossier Resultats, à côté des sources du projet. Dans Visual Studio, les fichiers du projet sont rangés en dossiers : Application (fenêtre, test, bench, menu), les classes du sujet, et Common (le code commun).

Dans la fenêtre, T enregistre une trace dans trace_physique.json, à ouvrir sur ui.perfetto.dev. M bascule entre mono et multi, les flèches haut et bas changent le nombre de threads.

Mesurez toujours en Release. Le profileur de Visual Studio (Débogage > Profileur de performances > Utilisation du processeur) montre aussi des choses qui ne se voient pas en lisant le code.


## Quelques conseils

Faites un bench avant de modifier quoi que ce soit : ce sera votre point de comparaison.

Sur la trace, regardez si tous les threads terminent en même temps, et où ils attendent. Comptez combien de fois par frame vos threads doivent se synchroniser.

Une étape qui va moins vite à 4 threads qu'à 1, ce n'est pas une fatalité, c'est un indice.

Corriger un problème en fait parfois apparaître un autre. C'est normal.


## À rendre

Le code, qui compile en Debug et en Release et passe le test.

Un rapport de quelques pages avec, pour chaque problème trouvé, la mesure avant, la solution choisie et la mesure après. Joignez le graphe du bench (1, 2, 4 et 8 threads) et une capture de trace Perfetto.

Votre record au défi, et la soutenance.
