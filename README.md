This repository contains the code for a robotic prototype based on a Raspberry Pi 3B+.

The project aims to implement a complete needle-guidance robot, including sensor readings (IMU + encoder), motor control via I2C, and two guidance modes:

Compass Mode: controls the orientation of a needle connected to a shaft/motor, pointing it towards the North measured by the IMU.
Camera Mode: controls the orientation of a needle towards a black target detected in the image (centering).
Hardware
Electronics
Raspberry Pi 3B+ (Ubuntu 24.04 Server)
Grove Base Hat (Grove shield for Raspberry Pi)
Grove I2C 2x DC Motor Driver (I2C address used in the code: 0x14, bus /dev/i2c-1)
Grove 9-DOF IMU (magnetometer + accelerometer used for North detection)
USB camera (pan/tilt)
Motorization
30:1 FIT0481 geared DC motor with encoder (compass/camera motor)
Encoder GPIO

In the current code (compteur node), the two encoder channels are read using libgpiod on:

gpiochip0, line 5 = A
gpiochip0, line 6 = B
Software Dependencies
Requirements
Ubuntu 24.04 + ROS 2 Jazzy
Tools:
python3-colcon-common-extensions
i2c-tools, libi2c-dev
libgpiod-dev, gpiod
libopencv-dev (for the camera package)
Quick Installation (on the Raspberry Pi)
bash
sudo apt update
sudo apt install -y \
  python3-colcon-common-extensions \
  i2c-tools libi2c-dev \
  libgpiod-dev gpiod \
  libopencv-dev

Raspberry Pi Setup (I2C + Permissions)
1) Enable I2C

Check that the bus exists:

ls -l /dev/i2c-1

2) Scan the motor driver address (expected: 14):

sudo i2cdetect -y 1

3) GPIO Access (libgpiod)

Depending on your configuration, you will either need to:

Run the nodes using sudo, or add your user to the appropriate groups (example):

sudo usermod -aG gpio,i2c $USER

Then log out and log back in (or reboot).

Usage
Mode 1: Compass (North Orientation)
What the compass/compass_node mode does:
Initializes the IMU.
Calibrates the magnetometer for approximately 10 seconds ("perform a figure-eight motion").
Publishes a heading in degrees on /valeur_nord (Float32).

compteur/affichage_compteur_reel_node_v3:

Reads the encoder in quadrature mode.
Publishes an angle (0→360) on /encodeur (Float32).
moteur/commande_moteur_boussole_*:
Reads /valeur_nord and /encodeur.
Sends an I2C command to the motor driver (0x14) to rotate the motor until the target tolerance is reached.
Mode 2: Camera (Black Target Centering)
What the camera/camera_node_lisse node does:
Opens a camera (currently cap_.open(2)).
Detects dark pixels (thresholding + morphological operations).
Calculates the center of mass.
Publishes [dx, dy] on /black_pixel_center_pos (Int32MultiArray).
Applies smoothing using a moving average.
moteur/commande_moteur_camera:
Reads /black_pixel_center_pos and /encodeur.
Rotates the motor to bring dx close to 0 (deadband).
Sends the I2C command (0x14).
Choosing the Correct Camera Index

List the available devices:

v4l2-ctl --list-devices

Then modify the following line in camera_node_lisse.cpp:

cap_.open(2);

(typically set it to 0 or 1, depending on your /dev/videoX device).

Compilation Using Docker + QEMU

We use Docker + QEMU to emulate an aarch64 architecture.

A Dockerfile is provided to create a ROS 2 Jazzy ARM64 image with the required dependencies (gpiod, I2C, OpenCV).

Build the project on your computer using the Dockerfile.

Then connect to the same Wi-Fi network as the Raspberry Pi.

Copy the project to the Raspberry Pi using:

scp -r ws_implem_pi username@ip_address:/home/ubuntu/

Directory Structure

Clone the GitLab repository to your computer using:

git clone https://gitlabsu.sorbonne-universite.fr/Ilyes.Elotreuch/projet-implementation-fatah-ilyes.git

Installation on Your Computer

Two ROS 2 workspaces are available:

ws_implem: contains the nodes to be launched on your computer.
ws_implem_pi: contains the nodes to be launched on your Raspberry Pi.
Code Architecture

<p align="center">
<img src="architecture_projet_implem_2.png" width="500">
</p>

II. Usage – Robot – Compass
On the Computer (Simulation)

Step 1: cd ws_implem

Step 2: Source the ROS 2 environment and the workspace:

source /opt/ros/jazzy/setup.bash

source install/setup.bash

Step 3: Launch the simulation:

ros2 launch robot_boussole display.launch.py

On the Raspberry Pi

Step 1: cd ws_implem_pi

Step 2: Source the ROS 2 environment and the workspace:

source /opt/ros/jazzy/setup.bash

source install/setup.bash

Step 3: Launch the compass mode:

ros2 launch launcher_pi lancer_boussole_1s.launch.py

III. Usage – Robot – Camera
On the Computer (Simulation)

Step 1: cd ws_implem

Step 2: Source the ROS 2 environment and the workspace:

source /opt/ros/jazzy/setup.bash

source install/setup.bash

Step 3: Launch the simulation:

ros2 launch robot_boussole display.launch.py

Step 4: Run the camera node:

ros2 run camera camera_node_lisse.launch.py

On the Raspberry Pi

Step 1: Source the ROS 2 environment and the workspace:

source /opt/ros/jazzy/setup.bash

source install/setup.bash

Step 2: Launch the camera mode:

ros2 launch launcher_pi lancer_camera.launch.py
