# Portage WaveX vers Radtel RT-880 — étude préliminaire

> État : analyse documentaire uniquement. Aucun firmware compilé, aucune radio connectée, aucun flash effectué.

## Configuration de la radio utilisateur

Informations communiquées par l'utilisateur, sans démontage :
- Modèle : Radtel RT-880 (pas RT-880G).
- Écran couleur, résolution annoncée : 240 × 320 pixels.
- GPS absent.
- Bluetooth absent.
- APRS absent.
- Firmware actuellement installé : firmware Radtel d'origine.
- Révision de carte et référence exacte du contrôleur LCD non confirmées physiquement.

La résolution 240 × 320 est utile pour préparer l'interface, mais ne suffit pas à confirmer le contrôleur LCD, le brochage ou la compatibilité électrique. Le dépôt RT-880 de référence utilise un pilote ST7789 ; ce point reste à vérifier pour la variante utilisateur sans ouvrir la radio.

## Cible et précautions

- Cible confirmée par le projet RT-880 étudié : Radtel RT-880 avec MCU AT32F423RCT7 (Cortex-M4).
- Le projet WaveX UV-32 vise un FT32F072 (Cortex-M0). Son binaire, son startup et son script linker ne sont pas compatibles avec le RT-880.
- Le dépôt de référence RT-880 est `https://github.com/fagci/rt880-fw`.
- Le dépôt WaveX amont est `https://github.com/uv32-wavex/wavex-uv32`.
- Ne jamais flasher un binaire WaveX UV-32 sur le RT-880.

## Constat d'architecture RT-880

Le firmware RT-880 de référence est un projet C/C++ bare-metal construit avec `arm-none-eabi-g++`, cible `-mcpu=cortex-m4 -mthumb`, définition `AT32F423RCT7`, et utilise LVGL pour l'interface.

Composants et pilotes observés :
- `src/driver/board_pins.h`, `board.cpp` : carte, GPIO, horloge, ADC, clavier et séquences d'initialisation.
- `src/driver/bk4819.*` : pilote BK4819.
- `src/driver/si473x.*` : pilote SI4732.
- `src/driver/st7789.*` et `src/ui/lv_port.*` : écran ST7789 et port LVGL.
- `src/driver/w25q32.*` : mémoire externe W25Q32.
- `src/driver/uart.*` : console série.
- `src/radio.*` : sélection de récepteur, VFO, syntonisation et audio.
- `src/modes/*` : modes radio, VFO, scanner, analyseur, canaux et réglages.
- `src/main.cpp` : initialisation et boucle principale.

Le script linker RT-880 place l'application à `0x08004800`, après les zones réservées au chargeur et au stage-2. Il déclare 256 Ko de Flash et 48 Ko de RAM, avec une limite de pile particulière. Cette carte mémoire est propre à ce projet et ne doit pas être remplacée par `src/link.ld` de WaveX.

## Carte matérielle relevée dans le dépôt RT-880

Le fichier `src/driver/board_pins.h` documente notamment :
- LCD : ST7789, rétroéclairage PA4.
- Clavier : matrice 4×4, PTT sur PB6, boutons latéraux/alarme sur une entrée ADC PC2.
- Récepteurs : deux BK4819 et un SI4732, avec commandes de sélection/audio sur GPIO.
- Mémoire externe : W25Q32 sur SPI2.
- Console : USART6 sur PA11/PA12 via l'interface USB-UART.
- Commutation antenne et alimentation RF : GPIO dédiés, dont PF0 et PC15/PB11.

Ces affectations sont des informations de la base logicielle consultée, pas une validation physique de la variante exacte de la radio de l'utilisateur. La résolution d'écran annoncée (240 × 320) ne confirme pas à elle seule le contrôleur LCD ou les broches. Éviter toute hypothèse de brochage avant un éventuel test matériel.

## Compatibilité fonctionnelle préliminaire

| Fonction WaveX | État côté RT-880 | Orientation de portage |
|---|---|---|
| VFO, fréquence, pas, modulation | Déjà présent dans `radio.*` et `modes/vfo.*` | Comparer les comportements et porter uniquement les différences UX/logiques |
| Canaux et listes de scan | Déjà présent dans `modes/channels.*` et stockage | Adapter les fonctions WaveX au modèle de données RT-880 |
| CTCSS/DCS, DTMF | Pilotes BK et logique RT-880 présents | Réutiliser les API RT-880 après tests |
| Analyseur de spectre / scanner | Déjà présent dans `modes/analyser.*` et `modes/scanner.*` | Comparaison fonctionnelle, pas réécriture matérielle |
| Écran / clavier | Écran couleur 240 × 320 confirmé par l'utilisateur ; ST7789/LVGL dans le dépôt de référence, contrôleur exact à confirmer | Conserver l'architecture d'affichage RT-880 après vérification ; adapter l'interface |
| Persistance | W25Q32 externe et stockage CRC dans le projet RT-880 | Ne pas réutiliser le format mémoire WaveX sans migration explicite |
| GPS / APRS / satellites | Absents sur la variante utilisateur | À exclure du périmètre |
| Bluetooth / application PC WaveX | Bluetooth absent sur la variante utilisateur | À exclure du périmètre |
| Radio-to-radio TEXT / modem | Dépend du chemin audio et de capacités matérielles précises | À étudier séparément ; aucune compatibilité présumée |
| Bootloader / mise à jour | Chaîne RT-880 spécifique documentée | Hors périmètre initial ; ne pas toucher au bootloader |

## Règle de séparation des couches

1. **BSP RT-880** : démarrage, horloges, interruptions, GPIO, ADC, SPI/I2C/UART, LCD et clavier. À conserver spécifique au RT-880.
2. **Drivers radio RT-880** : BK4819, SI4732, commutation RF/audio. À conserver comme couche matérielle de référence.
3. **Services communs** : VFO, canaux, scanner, décodage de tonalités, listes et logique utilisateur. C'est ici que les idées WaveX peuvent être adaptées.
4. **UI** : reprendre les fonctions et interactions WaveX progressivement dans l'architecture LVGL existante, en tenant compte de la résolution 240 × 320 et sans importer directement les accès écran/clavier UV-32.
5. **Stockage** : définir une migration versionnée ; ne jamais écraser ou interpréter les données W25Q32 sans sauvegarde et format documenté.

## Blocage juridique avant réutilisation de code RT-880

Au moment de l'inspection, l'API GitHub indique `license: null` pour `fagci/rt880-fw`, et aucun fichier `LICENSE` n'apparaît à la racine du dépôt. Le README consulté ne donne pas de licence explicite. En conséquence, cette étude ne copie aucun code de ce dépôt. Avant d'incorporer du code source RT-880 dans ce dépôt GPL-3.0 WaveX, obtenir une clarification/licence explicite de l'auteur et vérifier les licences des dépendances.

## Prochain jalon technique

Avant toute modification du code applicatif :
1. Continuer l'analyse à partir des informations accessibles sans démontage ; ne pas demander à l'utilisateur d'ouvrir la radio.
2. Obtenir une clarification de licence pour le dépôt RT-880 de référence.
3. Construire une cible de compilation RT-880 séparée, avec startup, linker, HAL et drivers dédiés ; ne pas modifier la cible UV-32 existante.
4. Faire compiler une image de test sans procédure de flash intégrée, puis valider les tailles ELF/map et les vecteurs hors radio.
5. N'envisager des essais matériels qu'avec une sauvegarde/restauration stock vérifiée et une procédure de récupération adaptée. Aucun flash n'est prévu à ce stade.

## Sources consultées

- WaveX UV-32 : https://github.com/uv32-wavex/wavex-uv32
- RT-880 firmware de référence : https://github.com/fagci/rt880-fw
- Fichiers examinés : README, Makefile, linker.ld, src/main.cpp, src/radio.h/.cpp, src/driver/board_pins.h, src/driver/board.cpp, src/driver/keyboard.cpp, arborescences src/modes et src/ui.
