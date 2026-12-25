# pac_man
jeu avec min_max ai

## Format des labyrinthes

`#` représente un mur, `.` une pastille, `O` une super-pastille, un espace
une case vide, `p` le départ de Pac-Man et `g` un départ de fantôme.
Pac-Man commence avec 3 vies. Une super-pastille effraie les fantômes pendant
20 ticks de logique (200 ms par tick); manger un fantôme effrayé rapporte
10 points.
