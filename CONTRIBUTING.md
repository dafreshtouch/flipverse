# Contribuer à Flipverse

Merci de ton intérêt ! Les corrections, nouvelles stations radio, villes, écrans et
améliorations de la documentation sont les bienvenus.

## Avant de commencer

- Pour un changement important (nouvel écran, nouvelle app), ouvre d'abord une issue pour en
  discuter.
- Le développement se fait sur la branche **`dev`** : pars d'elle et ouvre ta pull request
  vers elle. `main` ne reçoit que les versions publiées.

## Faille de sécurité

Pas d'issue publique : signale-la en privé, voir [SECURITY.md](SECURITY.md).

## Vérifier son changement

Les deux commandes que la CI lance à chaque push :

```sh
python3 tools/version.py check     # VERSION, application.fam, badge et CHANGELOG concordent
python3 emulator/build.py --test   # les cinq apps tournent sans erreur mémoire (ASan, UBSan)
```

Pour voir le résultat sans Flipper : `python3 emulator/build.py`, puis ouvre
`emulator/dist/flipverse-emulator.html`. Les dépendances et le reste sont dans le
[README](README.fr.md#développement), section *Développement*.

## Dans la pull request

- Une ligne dans la section **[Non publié]** de `CHANGELOG.md`, sous *Ajouté*, *Modifié* ou
  *Corrigé*. Ne change pas le numéro de version : il est fixé au moment de la release.
- Des captures d'écran de l'émulateur si l'affichage change.
- Le style du code existant : style du firmware Flipper (4 espaces, `if(`, pas d'espace avant
  la parenthèse), commentaires du code des apps en français sans accents.
- Les fonctions marquées `-` dans `api_symbols.csv` du firmware ne sont pas disponibles pour
  une app (voir le README).

## Nouveau fichier

Commence-le par l'en-tête commun, avec ton nom :

```c
/*
 * Flipverse - src/mon_fichier.c
 * Utilise par : Space Shuttle
 *
 * Ce que fait le fichier, en quelques lignes.
 *
 * SPDX-FileCopyrightText: 2026 Ton Nom
 * SPDX-License-Identifier: MIT
 */
```

Ajoute-le aux `sources` de l'app concernée dans `application.fam` : l'émulateur le prendra
automatiquement. Pour une nouvelle app de l'écosystème, voir la recette dans le README
(section *Organisation du code*).

## Licence et attribution

En proposant une contribution, tu acceptes qu'elle soit distribuée sous la
[licence MIT](LICENSE) du projet. Tes commits gardent ton nom ; si tu modifies beaucoup un
fichier, ajoute ta ligne `SPDX-FileCopyrightText` dans son en-tête.

Le code ou les données repris d'ailleurs doivent avoir une licence compatible avec la MIT,
être signalés dans [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) et garder leur mention
de copyright.

Les contributions écrites avec un assistant IA sont acceptées, comme le reste du projet
(voir [AUTHORS.md](AUTHORS.md)) : relis et teste ce que tu proposes, et indique l'assistant
dans le commit, par exemple avec une ligne `Co-Authored-By:`.
