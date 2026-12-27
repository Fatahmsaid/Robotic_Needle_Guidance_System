# Robotic Needle Guidance System

This repository contains the implementation of a robotic needle-guidance prototype based on a **Raspberry Pi 3B+** and **ROS 2 Jazzy**.

The system controls the orientation of a motorized needle using two guidance modes:

- **Compass Mode:** Aligns the needle with the North direction measured by an IMU.
- **Camera Mode:** Aligns the needle with a black target detected by a USB camera.

The project includes sensor acquisition, image processing, encoder feedback, motor control, and ROS 2 communication.

## 1. System Architecture

The system is divided into two ROS 2 workspaces:

- `ws_implem/`: Nodes intended to run on a computer for simulation and development.
- `ws_implem_pi/`: Nodes intended to run directly on the Raspberry Pi to interface with the hardware.

The main components are:

- **IMU:** Measures the magnetic heading.
- **Encoder:** Measures the motor shaft rotation.
- **USB Camera:** Detects the black target.
- **Motor Driver:** Controls the DC motor through I2C.
- **Raspberry Pi:** Executes the hardware control nodes.

![System Architecture](architecture_projet_implem_2.png)

### Hardware Components

| Component | Description |
|---|---|
| Raspberry Pi 3B+ | Main embedded computer |
| Grove Base Hat | Grove expansion board |
| Grove I2C DC Motor Driver | Motor control (I2C address: `0x14`) |
| Grove 9-DOF IMU | Magnetometer and accelerometer |
| USB Camera | Target detection |
| FIT0481 DC Motor | 30:1 geared motor with encoder |

### Electrical Wiring

The motor encoder is read in quadrature mode using `libgpiod`:

| Encoder Signal | GPIO Chip | Line |
|---|---|---|
| Channel A | `gpiochip0` | 5 |
| Channel B | `gpiochip0` | 6 |

The motor driver communicates through I2C on `/dev/i2c-1`.

![Electrical Wiring](cablage_projet_implementation.jpeg)

## 2. Software Requirements

The project uses the following environment:

- Ubuntu 24.04
- ROS 2 Jazzy
- Python 3
- C++17 (depending on the package configuration)
- Docker and QEMU (for ARM64 cross-platform builds)

### Dependencies

Install the required system packages:

```bash
sudo apt update

sudo apt install -y \
    python3-colcon-common-extensions \
    i2c-tools \
    libi2c-dev \
    libgpiod-dev \
    gpiod \
    libopencv-dev
```

## 3. Raspberry Pi Configuration

### 3.1 Enable I2C

Check that the I2C bus is available:

```bash
ls -l /dev/i2c-1
```

Scan the I2C bus to detect the motor driver:

```bash
sudo i2cdetect -y 1
```

The expected motor driver address is `0x14` (displayed as `14` by `i2cdetect`).

### 3.2 GPIO and I2C Permissions

GPIO and I2C access may require additional permissions.

One option is to add the current user to the appropriate groups:

```bash
sudo usermod -aG gpio,i2c $USER
```

Log out and log back in, or reboot the Raspberry Pi, for the changes to take effect.

Depending on the system configuration, running the nodes with elevated privileges may also be necessary.

## 4. Installation and Compilation

### 4.1 Clone the Repository

```bash
git clone https://github.com/Fatahmsaid/projet_implem.git
cd projet_implem
```

### 4.2 Build the ROS 2 Workspaces

Two workspaces are provided:

| Workspace | Purpose |
|---|---|
| `ws_implem` | Computer-side simulation and development |
| `ws_implem_pi` | Raspberry Pi hardware implementation |

To build the computer workspace:

```bash
cd ws_implem

source /opt/ros/jazzy/setup.bash

colcon build
```

To build the Raspberry Pi workspace:

```bash
cd ws_implem_pi

source /opt/ros/jazzy/setup.bash

colcon build
```

### 4.3 ARM64 Cross-Compilation with Docker and QEMU

Docker and QEMU can be used to emulate an ARM64 environment and build the project for the Raspberry Pi.

A Dockerfile is provided to create a ROS 2 Jazzy ARM64 environment with the required dependencies, including GPIO, I2C, and OpenCV libraries.

Once the project has been built, connect the computer and Raspberry Pi to the same network and transfer the workspace:

```bash
scp -r ws_implem_pi username@ip_address:/home/ubuntu/
```

Replace `username` and `ip_address` with the Raspberry Pi credentials and network address.

## 5. Operating Modes

### 5.1 Compass Mode – North Orientation

This mode controls the motorized needle to align it with magnetic North.

**Control pipeline:**

1. The IMU initializes and calibrates the magnetometer for approximately 10 seconds. During calibration, move the sensor in a figure-eight pattern.
2. The compass node publishes the measured heading on `/valeur_nord`.
3. The encoder node reads the motor position in quadrature mode and publishes its angular position on `/encodeur`.
4. The motor controller compares the target heading with the current encoder position.
5. An I2C command is sent to the motor driver (`0x14`) to correct the needle orientation.

**Main ROS 2 nodes:**

| Node | Function |
|---|---|
| `compass_node` | IMU initialization, calibration, and heading estimation |
| `affichage_compteur_reel_node_v3` | Encoder acquisition and angular position estimation |
| `commande_moteur_boussole_*` | Motor control and orientation correction |

**ROS 2 topics:**

| Topic | Message Type | Description |
|---|---|---|
| `/valeur_nord` | `Float32` | Measured magnetic heading (degrees) |
| `/encodeur` | `Float32` | Motor angular position (0–360°) |

### 5.2 Camera Mode – Black Target Centering

This mode controls the needle orientation to align it with a black target detected by the USB camera.

**Control pipeline:**

1. The camera node acquires images from the USB camera.
2. Dark pixels are detected using image thresholding and morphological operations.
3. The center of mass of the detected region is calculated.
4. The target position is published as a pixel offset on `/black_pixel_center_pos`.
5. A moving average filter smooths the measurements.
6. The motor controller uses the horizontal offset (`dx`) and encoder feedback to align the needle with the target.
7. The motor driver receives the corresponding I2C commands.

**Main ROS 2 nodes:**

| Node | Function |
|---|---|
| `camera_node_lisse` | Black target detection, center-of-mass estimation, and smoothing |
| `affichage_compteur_reel_node_v3` | Encoder acquisition |
| `commande_moteur_camera` | Motor control based on camera feedback |

**ROS 2 topics:**

| Topic | Message Type | Description |
|---|---|---|
| `/black_pixel_center_pos` | `Int32MultiArray` | Target pixel offset `[dx, dy]` |
| `/encodeur` | `Float32` | Motor angular position (0–360°) |

### 5.3 Camera Device Configuration

To identify the available camera devices:

```bash
v4l2-ctl --list-devices
```

Then modify the camera index in `camera_node_lisse.cpp`:

```cpp
cap_.open(2);
```

Change the index according to the available `/dev/videoX` device (typically `0` or `1`).

## 6. Running the Application

### 6.1 Compass Mode

**On the Computer (Simulation)**

Navigate to the computer workspace:

```bash
cd ws_implem

source /opt/ros/jazzy/setup.bash
source install/setup.bash

ros2 launch robot_boussole display.launch.py
```

**On the Raspberry Pi (Hardware)**

Navigate to the Raspberry Pi workspace:

```bash
cd ws_implem_pi

source /opt/ros/jazzy/setup.bash
source install/setup.bash

ros2 launch launcher_pi lancer_boussole_1s.launch.py
```

### 6.2 Camera Mode

**On the Computer (Simulation and Camera Processing)**

Start the simulation:

```bash
cd ws_implem

source /opt/ros/jazzy/setup.bash
source install/setup.bash

ros2 launch robot_boussole display.launch.py
```

In another terminal, launch the camera node:

```bash
source /opt/ros/jazzy/setup.bash
source install/setup.bash

ros2 run camera camera_node_lisse
```

**On the Raspberry Pi (Hardware)**

```bash
cd ws_implem_pi

source /opt/ros/jazzy/setup.bash
source install/setup.bash

ros2 launch launcher_pi lancer_camera.launch.py
```

## 7. Repository Structure

```text
projet_implem/
│
├── ws_implem/
│   └── ROS 2 workspace for computer-side simulation
│
├── ws_implem_pi/
│   └── ROS 2 workspace for Raspberry Pi hardware
│
├── architecture_projet_implem_2.png
│   └── System architecture diagram
│
├── cablage_projet_implementation.jpeg
│   └── Electrical wiring diagram
│
├── .gitignore
└── README.md
```

## 8. Troubleshooting

| Issue | Possible solution |
|---|---|
| `/dev/i2c-1` not found | Enable I2C on the Raspberry Pi |
| Motor driver not detected | Check wiring and run `sudo i2cdetect -y 1` |
| GPIO permission denied | Check user groups or execution permissions |
| Camera not detected | Run `v4l2-ctl --list-devices` and update the camera index |
| ROS 2 package not found | Source the ROS 2 environment and workspace |
| Build errors | Check dependencies and ensure the correct architecture is used |

---

**Project:** Robotic Needle Guidance System  
**Platform:** Raspberry Pi 3B+  
**Middleware:** ROS 2 Jazzy  
**Programming Languages:** C++, Python
