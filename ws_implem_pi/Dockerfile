FROM --platform=linux/arm64 ros:jazzy

ENV TZ=Europe/Paris

SHELL ["/bin/bash", "-c"]

# Install additional dependencies (customize as needed)
RUN apt-get update && apt-get install -y \
    python3-pip \
    libgpiod-dev \
    i2c-tools \
    libi2c-dev \
    libopencv-dev \
    libgpiod2 \
    gpiod \
    && rm -rf /var/lib/apt/lists/*


# Create a workspace
WORKDIR /ws_implem_pi

# Source ROS setup in bashrc
RUN echo "source /opt/ros/jazzy/setup.bash" >> ~/.bashrc

# Build your workspace (if you have packages)

CMD ["bash"]
