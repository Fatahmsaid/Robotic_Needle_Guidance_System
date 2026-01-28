# Projet Implémentation Fatah & Ilyes 

Ce dépôt contient le code d’une **maquette robotique** basée sur **Raspberry Pi 3B+**.  
Le projet vise une implémentation complète d'un robot de guidage avec une aiguille : lecture capteurs (IMU + encodeur), commande moteur via I2C, et deux modes de guidage :
- **Mode Boussole** : asservir l’orientation d’une aiguille liée à axe/moteur vers le **Nord** mesuré par l’IMU.
- **Mode Caméra** : asservir l’orientation d'une aiguille vers une **cible noire** détectée dans l’image (centrage).

## Matériel

### Électronique
- Raspberry Pi 3B+ (Ubuntu 24.04 Server)
- **Grove Base Hat** (shield Grove pour RPi)
- **Driver moteur Grove I2C 2x DC** (adresse I2C utilisée dans le code : `0x14`, bus `/dev/i2c-1`)
- **IMU Grove 9 DOF** (magnétomètre + accéléromètre utilisés pour le cap Nord)
- Caméra USB pantitl

### Motorisation 
- Motoréducteur **30:1 FIT0481** avec encodeur (moteur “boussole/caméra”)

### GPIO encodeur
Dans le code actuel (node `compteur`), les deux canaux encodeur sont lus via **libgpiod** sur :
- `gpiochip0`, ligne **5** = A
- `gpiochip0`, ligne **6** = B

## Organisation du dépôt

Côté Rapsberry Pi:

ws_implem_pi/
src/
boussole/ # IMU -> cap Nord (topic /valeur_nord)
compteur/ # Encodeur quadrature (topic /encodeur)
moteur/ # Commande I2C du moteur (boussole / caméra)
camera/ # Vision (topic /black_pixel_center_pos)
launcher_pi/ # Launch files ROS2 (modes boussole/caméra)
char_device/ # (optionnel) driver noyau / sysfs (non utilisé par défaut)
Dockerfile # Compilation Docker + QEMU (émulation aarch64)

## Dépendances logicielles

### Requis
- Ubuntu 24.04 + **ROS 2 Jazzy**
- Outils :
  - `python3-colcon-common-extensions`
  - `i2c-tools`, `libi2c-dev`
  - `libgpiod-dev`, `gpiod`
  - `libopencv-dev` (pour le package `camera`)

### Installation rapide (sur la Raspberry)

```
sudo apt update
sudo apt install -y \
  python3-colcon-common-extensions \
  i2c-tools libi2c-dev \
  libgpiod-dev gpiod \
  libopencv-dev
```

###Préparation Raspberry Pi (I2C + droits)

# 1) Activer I2C

Vérifier que le bus existe :

ls -l /dev/i2c-1

# Scanner l’adresse du driver moteur (attendu : 14) :

sudo i2cdetect -y 1

#2) Accès GPIO (libgpiod)

Selon votre configuration, vous devrez soit :

lancer les nodes avec sudo, ou

ajouter l’utilisateur aux groupes qui vont bien (exemple) :

sudo usermod -aG gpio,i2c $USER

puis déconnexion/reconnexion (ou reboot)

# Compilation

Compiler sur l'ordinateur avec le Dockerfile:


## Utilisation

#Mode 1 — Boussole (orientation vers le Nord)

Ce que fait le mode boussole/compass_node :

initialise l’IMU,

calibre le magnétomètre pendant ~10s (“faire une figure 8”),

publie un cap en degrés sur /valeur_nord (Float32).

compteur/affichage_compteur_reel_node_v3 :

lit l’encodeur en quadrature,

publie un angle (0→360) sur /encodeur (Float32).

moteur/commande_moteur_boussole_* :

lit /valeur_nord et /encodeur,

envoie une commande I2C au driver moteur (0x14) pour tourner jusqu’à une tolérance.

# Lancer (version 1 sens)

ros2 launch launcher_pi lancer_boussole_1s.launch.py

#Lancer (version 2 sens)

ros2 launch launcher_pi lancer_boussole_2s.launch.py

# Debug (topics utiles)

ros2 topic echo /valeur_nord
ros2 topic echo /encodeur

# Mode 2 — Caméra (centrage d’une cible noire)

Ce que fait le mode

camera/camera_node_lisse :

ouvre une caméra (actuellement cap_.open(2)),

détecte les pixels sombres (seuil + morpho),

calcule le centre de masse,

publie [dx, dy] sur /black_pixel_center_pos (Int32MultiArray),

applique un lissage (moyenne glissante).

moteur/commande_moteur_camera :

lit /black_pixel_center_pos et /encodeur,

tourne pour ramener dx proche de 0 (deadband),

envoie la commande I2C (0x14).

# Lancer

ros2 launch launcher_pi lancer_camera.launch.py

# Choisir le bon index caméra

Lister les devices :

v4l2-ctl --list-devices

Puis modifier dans camera_node_lisse.cpp la ligne :

cap_.open(2);

(en 0 ou 1 typiquement selon votre /dev/videoX)

# Docker 

Un Dockerfile est fourni pour créer une image ROS2 Jazzy arm64 avec les dépendances (gpiod, i2c, opencv).

### I.3 Cablage

Veuillez vous réferez au cablage sur la photo ci-dessus.

### I.4 Structure des dossiers

Vous devez copier le dépôt gitlab sur votre ordinateur avec :

git clone https://gitlabsu.sorbonne-universite.fr/Ilyes.Elotreuch/projet-implementation-fatah-ilyes.git

### I.5 Installation sur votre ordinateur

Deux workspace ros2 sont à votre disposition : 

    - ws_implem : contient les noeuds à lancer sur votre ordinateur
    - ws_implem_pi : contient les noeuds à lancer sur votre Raspberry Pi

Pour copier ce dernier sur votre Raspberry Pi, connectez vous sur le même réseau (cf [ce_lien](https://ubuntu.com/download/raspberry-pi)), puis copiez depuis votre ordinateur : scp -r ws_implem_pi  nom_utilisateur@adresse_ip:/home/ubuntu/


### I.6 Architecture du code

                Raspberry Pi (Ubuntu + ROS2)
┌──────────────────────────────────────────────────────────┐
│  I2C /dev/i2c-1                                          │
│    ├─ IMU (AK09918 + ICM20600) ──> boussole/compass_node  │
│    │                                pub: /valeur_nord     │
│    └─ Driver moteur (addr 0x14) <── moteur/* (I2C write)  │
│                                                          │
│  GPIO (gpiod gpiochip0)                                  │
│    └─ Codeur quadrature ──> compteur/affichage_*_v3       │
│                            pub: /encodeur                 │
│                                                          │
│  USB                                                     │
│    └─ Caméra ──> camera/camera_node_lisse                 │
│                 pub: /black_pixel_center_pos = [dx,dy]    │
└──────────────────────────────────────────────────────────┘

#### I.6.1 Architecture du code - Robot - Boussole

boussole/compass_node
  pub  /valeur_nord            (std_msgs/Float32)

compteur/affichage_compteur_reel_node_v3
  pub  /encodeur               (std_msgs/Float32)

moteur/commande_moteur_boussole_1s
  sub  /valeur_nord            (std_msgs/Float32)
  sub  /encodeur               (std_msgs/Float32)
  └─> envoi commande moteur via I2C (0x14)

#### I.6.2 Architecture du code - Robot - Caméra

camera/camera_node_lisse
  pub  /black_pixel_center_pos (std_msgs/Int32MultiArray)  # [dx, dy]

compteur/affichage_compteur_reel_node_v3
  pub  /encodeur              (std_msgs/Float32)

moteur/commande_moteur_camera
  sub  /black_pixel_center_pos (std_msgs/Int32MultiArray)
  sub  /encodeur               (std_msgs/Float32)
  └─> envoi commande moteur via I2C (0x14)


## II. Utilisation - Robot - Boussole

Etape 1 : 

Etape 2 : 


## III. Utilisation - Robot - Caméra

Etape 1 : 

Etape 2 : 




## Getting started

To make it easy for you to get started with GitLab, here's a list of recommended next steps.

Already a pro? Just edit this README.md and make it your own. Want to make it easy? [Use the template at the bottom](#editing-this-readme)!

## Add your files

- [ ] [Create](https://docs.gitlab.com/ee/user/project/repository/web_editor.html#create-a-file) or [upload](https://docs.gitlab.com/ee/user/project/repository/web_editor.html#upload-a-file) files
- [ ] [Add files using the command line](https://docs.gitlab.com/topics/git/add_files/#add-files-to-a-git-repository) or push an existing Git repository with the following command:

```
cd existing_repo
git remote add origin https://gitlabsu.sorbonne-universite.fr/Ilyes.Elotreuch/projet-implementation-fatah-ilyes.git
git branch -M main
git push -uf origin main
```


## Authors and acknowledgment
Show your appreciation to those who have contributed to the project.

## License
For open source projects, say how it is licensed.

## Project status
If you have run out of energy or time for your project, put a note at the top of the README saying that development has slowed down or stopped completely. Someone may choose to fork your project or volunteer to step in as a maintainer or owner, allowing your project to keep going. You can also make an explicit request for maintainers.
