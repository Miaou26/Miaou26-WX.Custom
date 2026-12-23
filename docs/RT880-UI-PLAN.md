# Plan d'interface — Radtel RT-880 (240 × 320)

> Document de conception uniquement. Aucun pilote, firmware, binaire ou procédure de flash n'est ajouté ou modifié.

## Cible confirmée par l'utilisateur

- Radtel RT-880, pas RT-880G.
- Écran couleur annoncé en portrait : 240 × 320 pixels.
- GPS, Bluetooth et APRS absents.
- Firmware stock Radtel conservé.
- Aucun démontage demandé et aucune identification physique du contrôleur LCD effectuée.

La résolution ne prouve pas à elle seule que le contrôleur est un ST7789. Le dépôt de référence RT-880 utilise ST7789 avec LVGL 8.3, couleur 16 bits RGB565 et un buffer partiel. Il s'agit d'une piste documentaire, pas d'une confirmation de la variante matérielle utilisateur.

## Architecture logicielle à préserver

La base WaveX de ce dépôt est une cible UV-32 : `src/build.sh` compile `main.c` et `start.S` pour Cortex-M0 et utilise `src/link.ld` à l'adresse `0x08001000`. Cette chaîne ne doit pas servir à produire un binaire RT-880.

La base RT-880 de référence est différente : AT32F423/Cortex-M4, C++, linker propre commençant à `0x08004800`, pilotes de carte dédiés, écran ST7789 et LVGL. Toute future cible RT-880 doit être isolée de la cible UV-32, avec son propre startup, linker, configuration, pilotes et build.

## Proposition de structure d'écran

Coordonnées de conception en pixels, origine en haut à gauche. Les dimensions sont indicatives et devront être adaptées après validation de l'orientation, des marges et de la zone réellement visible.

### Écran principal VFO

| Zone | Position / taille indicative | Contenu |
|---|---:|---|
| Barre d'état | y=0 à 27 | Batterie, verrouillage clavier, état RX/TX, indicateur A/B |
| Ligne de contexte | y=28 à 54 | VFO actif, bande, modulation |
| Fréquence principale | y=55 à 119 | Fréquence en grands caractères |
| Réglages rapides | y=120 à 163 | Pas, décalage, CTCSS/DCS |
| Niveau de signal | y=164 à 205 | S-mètre et état du squelch |
| Informations secondaires | y=206 à 274 | Canal/mémoire, nom, fréquence secondaire ou état scan |
| Barre d'aide | y=275 à 319 | Raccourcis correspondant aux touches physiques |

Principes :
- Contraste élevé et lisibilité à distance.
- Pas de commandes tactiles supposées : navigation au clavier physique.
- Les informations TX/RX doivent être visibles sans ambiguïté.
- Ne pas afficher d'icônes GPS, Bluetooth ou APRS.
- Ne pas réduire la fréquence principale pour multiplier les décorations.

### Analyseur de spectre

Un écran distinct peut utiliser :
- En-tête compact : bande, limites basse/haute, pas de balayage.
- Graphique principal : environ 240 colonnes de niveau, avec repère de fréquence centrale.
- Bas d'écran : fréquence sélectionnée, niveau, actions clavier (pause, recentrage, sortie).

Le rendu du spectre dépend de la disponibilité de mesures radio fiables et de la cadence de balayage. La résolution d'écran ne garantit pas, à elle seule, que l'analyseur fonctionne sur la radio utilisateur. Le fonctionnement dans le firmware stock n'a pas encore été confirmé par l'utilisateur.

### Scanner et canaux

- Scanner : fréquence en cours, progression, état ouvert/occupé et commandes pause/reprise.
- Résultats : liste compacte avec fréquence et niveau, sélectionnable au clavier.
- Canaux : numéro, nom, fréquence, bande et tonalité ; listes de scan séparées.
- Édition : formulaires courts, une valeur par ligne, validation explicite.

## Fonctions dans le périmètre

À prioriser, sous réserve de compatibilité RF et de licence :
1. VFO et réglage de fréquence.
2. Canaux et listes de scan.
3. Scanner et analyseur de spectre.
4. CTCSS/DCS et DTMF.
5. S-mètre, squelch et réglages audio.
6. Menus et paramètres d'affichage.

Hors périmètre matériel confirmé :
- GPS, APRS, satellites, waypoints.
- Bluetooth et fonctions dépendantes du Bluetooth.
- Fonctions qui nécessiteraient un module absent.

## Dépendances et points non confirmés

- Contrôleur LCD exact de la radio utilisateur : non confirmé.
- Contrôleur tactile : aucune information, donc aucune interface tactile prévue.
- Révision PCB et brochage exact : non confirmés.
- Capacité exacte de l'analyseur et des modes de réception sur la variante utilisateur : à vérifier.
- Firmware stock et procédure de récupération : à préserver ; aucun essai de flash prévu.

## Licence

Le dépôt de référence `fagci/rt880-fw` expose actuellement `license: null` dans les métadonnées GitHub. Ce document ne reprend aucun code de ce dépôt. Avant toute incorporation de code source RT-880, obtenir une autorisation/licence explicite de l'auteur et vérifier les licences des dépendances, notamment LVGL et les bibliothèques constructeur.

## Étapes suivantes, sans risque matériel

1. Continuer l'étude des interfaces et des fonctions RT-880 depuis les sources publiques, sans copier de code non licencié.
2. Documenter les interfaces attendues entre UI et services radio.
3. Concevoir une cible RT-880 indépendante dans le dépôt, sans modifier la compilation UV-32.
4. Vérifier la compilation uniquement lorsque les sources et licences nécessaires seront établies.
5. Ne pas générer de binaire à flasher ni toucher au firmware stock sans demande explicite et procédure de récupération vérifiée.

## Références documentaires

- Dépôt RT-880 de référence : https://github.com/fagci/rt880-fw
- Brochage documenté dans ce dépôt : https://github.com/fagci/rt880-fw/blob/main/src/driver/board_pins.h
- Port LVGL documenté dans ce dépôt : https://github.com/fagci/rt880-fw/blob/main/src/ui/lv_port.cpp
- Documentation LVGL ST7789 : https://lvgl.io/docs/open/integration/external_display_controllers/st7789
