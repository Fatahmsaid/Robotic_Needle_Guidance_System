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

### Préparation Raspberry Pi (I2C + droits)

##### 1) Activer I2C

Vérifier que le bus existe :

`ls -l /dev/i2c-1`

##### 2) Scanner l’adresse du driver moteur (attendu : 14) :

`sudo i2cdetect -y 1`

##### 3) Accès GPIO (libgpiod)

Selon votre configuration, vous devrez soit :

lancer les nodes avec sudo, ou ajouter l’utilisateur aux groupes qui vont bien (exemple) :

`sudo usermod -aG gpio,i2c $USER`

puis déconnexion/reconnexion (ou reboot)


### Utilisation

#### Mode 1 : Boussole (orientation vers le Nord)

##### Ce que fait le mode boussole/compass_node :

initialise l’IMU,

calibre le magnétomètre pendant ~10s (“faire une figure 8”),

publie un cap en degrés sur /valeur_nord (Float32).

compteur/affichage_compteur_reel_node_v3 :

lit l’encodeur en quadrature,

publie un angle (0→360) sur /encodeur (Float32).

##### moteur/commande_moteur_boussole_* :

lit /valeur_nord et /encodeur,

envoie une commande I2C au driver moteur (0x14) pour tourner jusqu’à une tolérance.


#### Mode 2 : Caméra (centrage d’une cible noire)

##### Ce que fait le mode camera/camera_node_lisse :

ouvre une caméra (actuellement cap_.open(2)),

détecte les pixels sombres (seuil + morpho),

calcule le centre de masse,

publie [dx, dy] sur /black_pixel_center_pos (Int32MultiArray),

applique un lissage (moyenne glissante).

##### moteur/commande_moteur_camera :

lit /black_pixel_center_pos et /encodeur,

tourne pour ramener dx proche de 0 (deadband),

envoie la commande I2C (0x14).


### Choisir le bon index caméra

Lister les devices :

`v4l2-ctl --list-devices`

Puis modifier dans camera_node_lisse.cpp la ligne :

`cap_.open(2);`

(en 0 ou 1 typiquement selon votre /dev/videoX)

### Compilation avec Docker + QEMU

On utilise un Docker + QEMU pour émuler une architecture aarch64.

Un Dockerfile est fourni pour créer une image ROS2 Jazzy arm64 avec les dépendances (gpiod, i2c, opencv).

Compiler sur l'ordinateur avec le Dockerfile.

Puis connectez vous sur le même réseau wifi que la Raspberry.

Puis copier sur la Raspberry avec:

`scp -r ws_implem_pi  nom_utilisateur@adresse_ip:/home/ubuntu/`


### Structure des dossiers

Vous devez copier le dépôt gitlab sur votre ordinateur avec :

`git clone https://gitlabsu.sorbonne-universite.fr/Ilyes.Elotreuch/projet-implementation-fatah-ilyes.git`

### Installation sur votre ordinateur

Deux workspace ros2 sont à votre disposition : 

    - ws_implem : contient les noeuds à lancer sur votre ordinateur
    - ws_implem_pi : contient les noeuds à lancer sur votre Raspberry Pi


### Architecture du code

<p align="center">
  <img src="architecture_projet_implem_2.png" width="500">
</p>


## II. Utilisation - Robot - Boussole

### Sur l'ordi (simulation) : 

Etape 1 : cd ws_implem

Etape 2 : source /opt/ros/jazzy/setup.bash et source install/setup.bash

Etape 3 : ros2 launch robot_boussole display.launch.py


### Sur la raspberry : 

Etape 1 : cd ws_implem_pi

Etape 2 : source /opt/ros/jazzy/setup.bash et source install/setup.bash

Etape 3 : ros2 launch launcher_pi lancer_boussole_1s.launch.py


## III. Utilisation - Robot - Caméra

### Sur l'ordi (simulation) : 

Etape 1 : cd ws_implem

Etape 2 : source /opt/ros/jazzy/setup.bash et source install/setup.bash

Etape 3 : ros2 launch robot_boussole display.launch.py

Etape 4 : ros2 run camera camera_node_lisse.launch.py

### Sur la raspberry : 

Etape 1 : source /opt/ros/jazzy/setup.bash et source install/setup.bash

Etape 2 : ros2 launch launcher_pi lancer_camera.launch.py

### Cablage

Veuillez vous réferez au cablage sur la photo ci-dessus :

<p align="center">
  <img src="cablage_projet_implementation.jpeg" width="500">
</p>

