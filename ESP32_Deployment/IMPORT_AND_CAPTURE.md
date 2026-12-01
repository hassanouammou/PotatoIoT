# PotatoIoT : importer et capturer maintenant

## Terminal de diagnostic des deux cartes

Depuis la racine, lancer `pwsh -File ESP32_Deployment/watch_potatoiot.ps1`.
Le script lit COM7 (CAM) et COM8 (S3) à 115200 bauds, affiche les messages
avec leur origine et enregistre un journal horodaté. Il relève l'IP réelle
du S3 dans son message de connexion au Wi-Fi. Fermer les autres moniteurs
série avant de le lancer. Appuyer sur **C** pour demander une capture réelle,
**R** pour relancer uniquement le test intégré du S3, **Q** pour libérer les ports.
Une photo effectivement publiée par le S3 est téléchargée seulement si son
identifiant de démarrage et sa version correspondent au résultat. Le JPEG
et ses métadonnées sont sauvegardés dans `received_photos/`. Le journal
distingue les images importées des images caméra ; aucun faux résultat de
capture n'est généré. Le script ne modifie pas les firmwares.

## Lancer sur le PC

Depuis la racine du projet :

```powershell
.\.venv\Scripts\python.exe ESP32_Deployment\run_potatoiot_web.py
```

Ouvrir **http://127.0.0.1:8765/**. Le bandeau « Mode PC » indique que
l'analyse tourne sur l'ordinateur avec le vrai fichier INT8 validé. Aucun
modèle n'est entraîné ou modifié. Le bouton d'import accepte JPEG, PNG et
WebP jusqu'à 8 Mo et prépare une image JPEG 320 × 240 de 60 Kio maximum.
Cette adaptation peut modifier les pixels ; elle ne reproduit pas à l'identique
l'évaluation de l'image originale. L'inférence PC utilise ensuite le même
redimensionnement TensorFlow et la même quantification que l'évaluation INT8.

Le mode PC n'est pas une démonstration de l'inférence matérielle : la capture
ESP32 y est désactivée. Le serveur écoute uniquement sur cet ordinateur.

## Utiliser les deux cartes

Les deux nouveaux sketches doivent être compilés et téléversés :

- **S3** : `PotatoIoT_ESP32/PotatoIoT_ESP32.ino`, réglages N16R8 décrits dans
  `ARDUINO_IDE.md` ; conserve le modèle V2 et les cinq opérateurs existants.
- **CAM** : `PotatoIoT_CAM/PotatoIoT_CAM.ino`, carte AI Thinker ESP32-CAM,
  Flash Mode DIO, Flash Frequency 40 MHz, Partition Scheme Huge APP,
  vitesse de téléversement 115200.

Liaisons nécessaires : **CAM GPIO14 → S3 GPIO18**, **S3 GPIO17 → CAM GPIO13**,
et **GND commun**. Les niveaux UART sont de 3,3 V.

La caméra reste éveillée, avec son capteur arrêté entre les captures. Elle
consomme donc davantage que l'ancienne version en sommeil profond. Elle
prend toujours une photo automatiquement toutes les 60 secondes ; une
capture manuelle redémarre cet intervalle. Le S3 conserve son Wi-Fi configuré
en mode station uniquement, sans point d'accès de secours. L'adresse LAN est affichée sur le port série.

La page hébergée par le S3 propose :

- **Importer une image** : reçoit le JPEG préparé et l'analyse sur le S3,
  sans utiliser la caméra ; le résultat porte le libellé « Image importée ».
- **Capturer maintenant** : demande une vraie capture par UART et attend
  son acquittement puis l'image. Le bouton est désactivé sans signal récent
  du nouveau firmware caméra. Il ne déclenche aucune image fictive.

Une opération est traitée à la fois. Les imports restent bornés en PSRAM et
sont analysés uniquement lorsque le récepteur UART ne traite pas de trame.
La réception UART dispose de 32 Kio de tampon. Les délais dépassés et les
images invalides conservent le dernier résultat valide. L'import ne remet
pas à zéro le compte à rebours des captures caméra.

## Protocole complémentaire

Le format JPEG/CRC existant reste inchangé. Hors des trames binaires :

```text
CAM -> S3 : POTATOIOT READY                  (démarrage puis toutes les 5 s)
S3 -> CAM : POTATOIOT CAPTURE <requete>
CAM -> S3 : POTATOIOT ACK <requete> <sequence_image>
CAM -> S3 : trame JPEG existante avec cette sequence et son CRC32
CAM -> S3 : POTATOIOT ERROR <requete>        (si la capture échoue)
```

Le S3 reconnaît un résultat manuel uniquement après acquittement et pour
la séquence annoncée. Une capture automatique arrivée avant l'acquittement
ne valide pas la demande manuelle. Le délai d'une commande est de 20 secondes.

L'ancien firmware caméra est sauvegardé dans
`backups/PotatoIoT_CAM_original.ino` et le sketch S3 précédent dans
`backups/PotatoIoT_ESP32_before_import.ino`.
