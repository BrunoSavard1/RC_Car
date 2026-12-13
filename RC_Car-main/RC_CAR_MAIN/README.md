## Projet 2 Mini voiture téléguidée

Projet effectué par : Bruno Savard

Ce projet consiste à concevoir une carte fille destinée à être intégrée à une mini voiture téléguidée. Cette carte comprend un capteur BMI323 permettant de détecter l'inclinaison de la voiture et de désactiver automatiquement les moteurs lorsqu'un angle trop important est atteint. Le projet comprend également la conception d'un boîtier adapté ainsi que l'ajout de fonctionnalités supplémentaires, comme un système de verrouillage et une alarme sonore.


## Requis électriques
- ESP-WROOM (MCU)
- BMI323 (accéléromètre et gyroscope)
- Buzzer (alarme sonore)
- DEL NeoPixel (indication de l'état du système)
- Alimentation de la carte mère et de la carte fille

## Requis informatiques
- Communication avec le BMI323 par bus I²C
- Détection de l'inclinaison de la voiture
- Désactivation automatique des moteurs lorsque l'angle dépasse le seuil prévu
- Communication sans fil avec la manette (mode lock)
- Programmation du ESP-WROOM


## Requis mécaniques
- Carte fille compatible avec la carte mère existante
- Connecteur entre la carte mère et la carte fille
- Boîtier adapté à la mini voiture
- Fixation des composants et de la batterie
- Dimensions compatibles avec le châssis de la voiture

## Requis optionnels
- Système de verrouillage de la voiture (mode lock)
- Alarme sonore en cas de mouvement lorsque la voiture est verrouillée
- Fonctionnalités supplémentaires contrôlées par la manette

### Matériel
**1.** Boîtier

**2.** PCB (carte fille)

**3.** Breadboard (tests préliminaires du BMI323)

### Logiciel
**1.** VS Code
   - Extension PlatformIO
   - Utilisé pour les premiers tests du BMI323 sur breadboard.

**2.** Arduino IDE
   - Utilisé pour le développement du code final et fonctionnel sur la voiture.
   - Librairie BMI323 : `7Semi_BMI323.h`
   - Communication sans fil : `esp_now.h`, `WiFi.h`
   - Communication I²C : `Wire.h`
   - Gestion des données JSON : `ArduinoJson.h`
   - Gestion des DEL NeoPixel : `Adafruit_NeoPixel.h`
   - Gestion des moteurs et des fonctions de la voiture : `rc_car.h` (librairie personnalisée)
   - Configuration du système : `user_define.h` (fichier personnalisé)

**3.** Altium Designer → Conception du PCB
   - Librairie Celestial utilisée
   - Librairie étudiante utilisée

**4.** Onshape → Modélisation 3D du boîtier

### Limitations
Le prototype actuel présente quelques limitations mécaniques et électriques. La batterie n'est pas parfaitement retenue dans son boîtier et peut se déplacer lorsque la voiture est inclinée. Le circuit de commande du buzzer pourrait également être amélioré. Finalement, l'absence de points de test sur les lignes SDA et SCL rend le dépannage du BMI323 plus difficile.

### Fonctionnalités supplémentaires

En plus des fonctionnalités prévues initialement, le prototype comprend quelques ajouts :

- **Contrôle à deux joysticks :** permet de contrôler indépendamment les déplacements de la voiture à l'aide des deux joysticks de la manette.
- **Indication de vitesse par NeoPixel :** la couleur de la DEL varie selon la vitesse et le sens de déplacement. Elle devient progressivement verte lorsque la voiture avance plus rapidement et bleu foncé lorsqu'elle recule plus rapidement.

## Structure

### 3DModels
Cette section regroupe les [modèles 3D](3DModels/) utilisés pour la conception du boîtier et l'intégration des composants dans la mini voiture.

**1.** Modèle 3D de la [carte fille](3DModels/).

![Carte fille](3DModels/PCB/Dessus.png "Carte fille")

**2.** Modèle 3D du [boîtier](3DModels/).

![Boîtier](3DModels/Boitier/RC_Car_model3D.png "Boîtier")

### Code
Cette section contient les fichiers de programmation du [ESP-WROOM](Code/).

**1.** Code Arduino IDE : programme principal permettant de gérer les fonctionnalités de la voiture, notamment la lecture du BMI323, la commande des moteurs, le système de verrouillage et l'alarme sonore.

**2.** Tests préliminaires : fichiers utilisés pour tester le BMI323 sur breadboard avec PlatformIO.

### Datasheets
Cette section contient les différentes [datasheets](Datasheets/) des composants utilisés pour la conception du circuit électrique, notamment le BMI323 et les autres composants de la carte fille.

### Journal
Cette section contient le [journal](Journal/) de bord, le cahier des charges ainsi que le post-mortem du projet.

### PCB
Cette [section](PCB/) contient le dossier de fabrication du PCB, les images de la carte fille ainsi que les fichiers du projet Altium.

### Plan de test
- Plans de test électrique, informatique et mécanique du prototype. (tous dans un même excel) 

### Schéma
La section [Schematics](Schematics/) du dépôt GitHub contient les schémas suivants :

**1.** Schéma de concept

**2.** Schéma électrique

**3.** Ordinogramme

### Guides
Cette section contient les [guides](<Guides/>) pour utilisateur et développeur.

#### Pour un utilisateur
Voir [Guide d'utilisateur](<Guides/guide_user.md>)

#### Pour un developpeur
Voir [Guide de développement](<Guides/guide_dev.md>)
