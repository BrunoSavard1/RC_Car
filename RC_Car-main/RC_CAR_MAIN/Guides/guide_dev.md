# Guide de développeur

## Avertissements

1. Vérifier l'orientation de la carte fille avant de l'installer sur la carte mère.
2. Vérifier attentivement la polarité de l'alimentation avant de mettre le système sous tension.
3. Vérifier les soudures et l'absence de courts-circuits sur le PCB.
4. Manipuler le BMI323 avec précaution afin d'éviter d'endommager le capteur.
5. Vérifier les connexions SDA et SCL du bus I²C avant les premiers tests.
6. S'assurer que la batterie est correctement fixée dans le boîtier.

## Environnement de développement

### Arduino IDE

Arduino IDE est utilisé pour programmer le ESP-WROOM avec le code final installé dans la voiture.

### PlatformIO

PlatformIO dans VS Code a été utilisé pour effectuer les premiers tests du BMI323 sur breadboard.

## Programmation

1. Connecter la voiture à l'ordinateur à l'aide du câble USB.
2. Ouvrir le projet dans Arduino IDE.
3. Sélectionner la carte ESP32 et le port COM correspondant.
4. Compiler le programme afin de vérifier qu'il ne contient pas d'erreurs.
5. Téléverser le programme sur le ESP-WROOM.
6. Ouvrir le moniteur série pour vérifier le fonctionnement du système.