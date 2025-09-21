#!/bin/bash

# Dependency Installation Script for Advanced DDoS Protection

set -e

COLOR_RED='\033[0;31m'
COLOR_GREEN='\033[0;32m'
COLOR_YELLOW='\033[1;33m'
COLOR_NC='\033[0m'

echo -e "${COLOR_YELLOW}Installing dependencies for Advanced DDoS Protection...${COLOR_NC}"

# Detect OS
if command -v apt-get > /dev/null; then
    # Debian/Ubuntu
    echo -e "${COLOR_GREEN}Detected Debian/Ubuntu system${COLOR_NC}"
    sudo apt-get update
    sudo apt-get install -y \
        build-essential \
        libssl-dev \
        libgeoip-dev \
        libpcap-dev \
        cppcheck \
        clang-format \
        valgrind \
        lcov \
        doxygen \
        graphviz
        
elif command -v yum > /dev/null; then
    # RHEL/CentOS/Fedora
    echo -e "${COLOR_GREEN}Detected RHEL/CentOS/Fedora system${COLOR_NC}"
    sudo yum groupinstall -y "Development Tools"
    sudo yum install -y \
        openssl-devel \
        GeoIP-devel \
        libpcap-devel \
        cppcheck \
        clang-tools-extra \
        valgrind \
        lcov \
        doxygen \
        graphviz
        
elif command -v pacman > /dev/null; then
    # Arch Linux
    echo -e "${COLOR_GREEN}Detected Arch Linux system${COLOR_NC}"
    sudo pacman -S --needed \
        base-devel \
        openssl \
        geoip \
        libpcap \
        cppcheck \
        clang \
        valgrind \
        lcov \
        doxygen \
        graphviz
        
else
    echo -e "${COLOR_RED}Unsupported package manager${COLOR_NC}"
    echo "Please install the following dependencies manually:"
    echo "- GCC compiler and build tools"
    echo "- OpenSSL development libraries"
    echo "- GeoIP development libraries (optional)"
    echo "- libpcap development libraries (optional)"
    echo "- cppcheck, clang-format, valgrind, lcov, doxygen"
    exit 1
fi

echo -e "${COLOR_GREEN}Dependencies installed successfully!${COLOR_NC}"