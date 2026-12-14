# ant_project
Ethan Le Neindre & Léni Sorel

Vous pouvez, ici, installer la [dernière version](https://gitlab.ecole.ensicaen.fr/le-neindre/ant_project/-/releases) en fonction de votre OS (Linux, MacOS ou Windows) sous le nom dédié. C'est mis à jour en même temps que la branche master.


## Terrain initial

`make native` puis `./build/simulator` ouvre la carte générée avec SFML 3.
La fenêtre montre le terrain entier ; molette pour zoomer, glisser avec le bouton
gauche pour déplacer la vue, touche `Home` pour revenir à la vue entière.
L'application présente l'état initial : elle ne lance pas encore les comportements
de recherche, reproduction ou combat.

Les paramètres sont regroupés dans `src/config.hpp` (`SimulationConfig`) :
dimensions impaires, capacités, nourriture, obstacles, durée et phéromones.
`seed` facultative permet de reproduire une carte avec le même générateur aléatoire.

Par défaut : 211×201 cases, nid et reine au centre, 2 unités de nourriture au nid.
Les quotas sont arrondis à l'entier le plus proche : 12 723 cases d'obstacles et
8 stocks isolés de 10 unités. Les pourcentages 50/30/10/5/4/1 portent sur le nombre
de blocs d'obstacles de 1/2/3/4/5/6 cases, avec un arrondi contraint conservant le
quota total de cases. Deux blocs distincts ne se touchent pas par un côté.
Les deux gros stocks ont chacun 5 cases compactes contenant 20 000 unités par case ;
au moins une case du bloc est à 2 cases au plus d'une bordure. Le 4-voisinage
s'applique aussi à l'isolement de la nourriture et à l'expansion du nid.
Une configuration impossible à placer est rejetée, jamais remplacée par un terrain
avec des quotas incomplets.

L'initialisation crée `evolution.txt` avec l'état réel de la colonie. L'API
`Simulator::stepHour()` actualise ensuite les métriques horaires disponibles
(population vivante, nourriture du nid, total de phéromones). Les arrivées et combats
d'esclavagistes, la restitution des larves et les naissances ne font pas partie de
la génération du terrain.