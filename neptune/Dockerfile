FROM ubuntu:latest

# Set up the `yonder` user as a sudoer
# (Xrepo/xmake will not work without a non-root user)
# Ensure the name here always matches the remote user in devcontainer.json
ARG USERNAME=yonder
ARG OLD_USERNAME=ubuntu
# Rename the default user off ubuntu. 
RUN usermod -l ${USERNAME} ${OLD_USERNAME} \
    && groupmod -n ${USERNAME} ${OLD_USERNAME}


# Install dev dependencies
RUN apt-get update -y && apt-get install -y \
        cmake build-essential ninja-build \
        git gdb curl \
        clangd clang-format clang-tidy \
        python3 python3-pip \
        xmake

# Get project dependencies
RUN apt-get install -y gpiod libgpiod-dev liblgpio-dev libserial-dev gpsd libgps-dev libeigen3-dev

WORKDIR /workspaces/Neptune
USER $USERNAME

