# Architecture logicielle indépendante — cible Radtel RT-880

> Document de conception. Cette étape ne modifie aucun fichier source UV-32, ne produit aucun binaire et ne définit aucune procédure de flash.

## 1. Objectif et règles de séparation

Créer une cible RT-880 autonome dans WaveX, sans faire de la cible UV-32 une dépendance et sans supposer que les deux radios partagent leur MCU, leur brochage, leur contrôleur LCD ou leurs puces périphériques.

Règles impératives :

- `src/`, `src/build.sh`, `src/start.S` et `src/link.ld` restent la chaîne UV-32 ; aucun changement RT-880 ne doit y être nécessaire.
- Aucun registre, adresse mémoire, brochage, séquence d'initialisation ou protocole du UV-32 ne doit être réutilisé comme valeur par défaut RT-880.
- Le matériel réel du RT-880 utilisateur reste « non confirmé » tant que la révision PCB, le MCU et les composants n'ont pas été établis par des sources fiables ou une identification volontaire.
- Le firmware stock reste préservé. Pas de flash, d'effacement, de test d'écriture mémoire ni de binaire destiné à la radio dans cette phase.
- Toute dépendance externe et tout code réutilisé doivent avoir une licence vérifiée compatible avec la licence du projet.

## 2. Structure de répertoires proposée

La cible RT-880 est ajoutée dans un arbre séparé. Les noms ci-dessous sont une proposition, pas encore des fichiers compilables.

```text
rt880/
  README.md
  CMakeLists.txt              # ou build.sh dédié, à décider après choix du toolchain
  config/
    board_config.h            # capacités et options de la carte confirmée
  startup/
    startup_rt880.S
    linker_rt880.ld
  platform/
    mcu/
    clock/
    interrupt/
    gpio/
    timers/
    storage/
  drivers/
    display/
    keypad/
    rotary/
    radio/
    audio/
    battery/
    flash/
  services/
    frequency/
    vfo/
    channels/
    scan/
    tones/
    spectrum/
    settings/
  ui/
    display_port/
    screens/
    widgets/
    input/
  app/
    main.c
    state.c
```

Aucun fichier de cet arbre ne doit être inclus par le build UV-32. La cible aura son propre point d'entrée, script de linkage, startup, configuration de compilation et liste de sources.

## 3. Couches et responsabilités

### Plateforme MCU

Responsable du démarrage, de l'horloge, des interruptions, des GPIO, des timers et des primitives critiques. Cette couche seule connaît les registres du MCU.

### Pilotes de carte

Fournissent des interfaces indépendantes du MCU pour l'écran, le clavier, le bouton PTT, le sélecteur rotatif, la puce radio, l'audio, la batterie et la mémoire externe. Les détails électriques et les séquences de bus restent confinés aux pilotes.

### Services radio

Implémentent les fonctions de produit sans dessiner l'écran et sans manipuler directement les registres :

- fréquence et pas d'accord ;
- VFO A/B et paramètres associés ;
- canaux, noms et listes de scan ;
- scan et gestion de squelch ;
- CTCSS/DCS et DTMF, si pris en charge par le matériel confirmé ;
- mesures RSSI/S-mètre ;
- acquisition de données pour l'écran spectre, si la puce radio fournit des mesures adaptées ;
- paramètres persistants avec validation et versionnement.

### Interface utilisateur

Gère les écrans, les widgets, le rendu et la navigation au clavier. Elle consomme des états et commandes des services ; elle ne connaît ni les adresses de registres radio ni le brochage de la carte.

### Application

Coordonne le cycle de vie, les événements clavier, l'état global et les transitions d'écran. Elle ne contient pas de logique de pilote.

## 4. Contrats d'interface à stabiliser

Les contrats suivants sont des interfaces conceptuelles. Ils ne préjugent pas du langage final ni de la bibliothèque graphique retenue.

| Interface | Responsabilité | Ne doit pas exposer |
|---|---|---|
| `display_init / display_flush` | Initialiser l'affichage et transférer une zone de pixels | Broches LCD, registres MCU |
| `input_read_events` | Fournir touches, PTT et encodeur sous forme d'événements | Matrice électrique du clavier |
| `radio_init / radio_set_rx / radio_set_tx` | Contrôler les états radio autorisés | Registres bruts à l'UI |
| `radio_set_frequency` | Régler une fréquence validée | Protocole série/bus de la puce |
| `radio_get_status` | Retourner RSSI, squelch, état RX/TX et erreurs | Encodage brut des registres |
| `storage_read / storage_write` | Accès borné à la mémoire persistante | Adresses physiques dans les services |
| `settings_load / settings_save` | Paramètres versionnés et valeurs par défaut | Format brut du support |

Chaque opération matérielle doit retourner un statut d'erreur explicite. Les appels susceptibles d'attendre un bus ou une puce ne doivent pas bloquer indéfiniment l'interface.

## 5. Modèle d'état minimal

L'état présenté à l'UI doit être une copie cohérente, publiée par les services :

- VFO actif (A/B), fréquence RX et fréquence TX calculée ;
- pas d'accord, décalage et sens du décalage ;
- mode de réception et largeur de filtre, si disponibles ;
- tonalité RX/TX et code DCS, si disponibles ;
- canal sélectionné, nom et indicateur mémoire/VFO ;
- état du scanner et fréquence observée ;
- RSSI brut accompagné de son statut de validité ;
- squelch ouvert/fermé ;
- état RX, TX, PTT et défaut matériel ;
- niveau batterie et indicateur de validité.

Les valeurs non prises en charge ou non mesurées doivent être représentées comme indisponibles, jamais simulées.

## 6. Politique de sécurité RF

- Le PTT doit être inactif au démarrage et après toute erreur.
- L'émission doit être refusée tant que les limites réglementaires applicables, les bandes autorisées, les conditions matérielles et les paramètres de puissance ne sont pas établis.
- La fréquence TX réellement calculée (après décalage et inversion éventuelle) doit être contrôlée, pas seulement la fréquence affichée.
- Une perte de contrôle, un timeout ou une incohérence d'état doit ramener la radio vers un état sûr, émission coupée.
- Les essais initiaux doivent rester en réception seule et, avant tout essai RF, être validés sur banc avec les protections appropriées.

## 7. Choix écran et LVGL

Le plan d'interface propose 240 × 320 en portrait. La résolution seule ne confirme ni le contrôleur, ni le bus, ni l'orientation, ni la polarité du rétroéclairage.

LVGL ne sera intégré qu'après confirmation de la mémoire disponible, du contrôleur et du mode de transfert écran. Le port d'affichage devra être isolé dans `ui/display_port/` et le pilote matériel dans `drivers/display/`. Les écrans ne devront pas dépendre directement d'une API spécifique au contrôleur LCD.

La proposition visuelle du document `RT880-UI-PLAN.md` reste une maquette fonctionnelle, pas une spécification électrique.

## 8. Informations matérielles bloquantes

Avant d'écrire les pilotes ou le startup, il faut confirmer :

1. référence exacte du MCU et fréquence d'horloge ;
2. révision PCB du RT-880 concerné ;
3. contrôleur LCD, bus, brochage, orientation et rétroéclairage ;
4. puce radio et éventuelles puces audio/FM ;
5. clavier, encodeur et ligne PTT ;
6. mémoire externe et méthode d'accès ;
7. organisation mémoire flash/RAM et mécanisme de démarrage/récupération ;
8. toolchain, SDK constructeur et licences associées.

Le dépôt de référence public peut aider à orienter l'étude, mais ses informations ne sont pas une preuve que chaque exemplaire RT-880 possède exactement le même matériel.

## 9. Plan d'implémentation sans risque

1. Établir une fiche de matériel confirmée avec sources et niveau de confiance.
2. Choisir le toolchain et documenter les licences des composants.
3. Créer le squelette RT-880 séparé avec un démarrage minimal qui ne pilote aucun périphérique.
4. Ajouter des tests hôtes pour les services purs (fréquences, canaux, scan et validation des paramètres).
5. Ajouter les pilotes un par un, d'abord avec instrumentation et sans émission.
6. Intégrer l'affichage après confirmation électrique et validation du port.
7. Compiler la cible RT-880 séparément ; vérifier que le build UV-32 reste inchangé.
8. Ne considérer un essai sur radio qu'après validation du matériel, de la récupération et des règles RF.

## 10. Critères d'acceptation de cette architecture

- Le build UV-32 ne référence aucun fichier sous `rt880/`.
- La cible RT-880 possède son propre startup, linker et configuration.
- Les services radio ne connaissent aucun registre MCU ou brochage.
- L'UI ne connaît aucun registre de puce radio.
- Les fonctions absentes du modèle matériel sont désactivées proprement.
- Aucun binaire RT-880 n'est produit ni flashé avant validation explicite des prérequis.
