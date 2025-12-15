#!/bin/bash

# Setup script for Minimal RTOS Development
# Supports Ubuntu/Debian Linux

set -e  # Exit on error

echo "========================================"
echo "  Minimal RTOS Setup Script"
echo "========================================"
echo ""

# Detect OS
if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    OS="linux"
elif [[ "$OSTYPE" == "darwin"* ]]; then
    OS="macos"
else
    echo "❌ Unsupported OS: $OSTYPE"
    echo "Please install manually:"
    echo "  - ARM GCC toolchain"
    echo "  - Renode simulator"
    exit 1
fi

echo "Detected OS: $OS"
echo ""

# Function to check if command exists
command_exists() {
    command -v "$1" >/dev/null 2>&1
}

# Check for ARM GCC
echo "Checking for ARM GCC toolchain..."
if command_exists arm-none-eabi-gcc; then
    VERSION=$(arm-none-eabi-gcc --version | head -n1)
    echo "✅ ARM GCC found: $VERSION"
else
    echo "❌ ARM GCC not found"
    
    if [ "$OS" = "linux" ]; then
        echo "Installing ARM GCC..."
        sudo apt-get update
        sudo apt-get install -y gcc-arm-none-eabi
        echo "✅ ARM GCC installed"
    elif [ "$OS" = "macos" ]; then
        echo "Please install with Homebrew:"
        echo "  brew install --cask gcc-arm-embedded"
        exit 1
    fi
fi

# Check for make
echo ""
echo "Checking for make..."
if command_exists make; then
    echo "✅ Make found"
else
    echo "❌ Make not found"
    
    if [ "$OS" = "linux" ]; then
        echo "Installing make..."
        sudo apt-get install -y build-essential
        echo "✅ Make installed"
    elif [ "$OS" = "macos" ]; then
        echo "Please install Xcode Command Line Tools:"
        echo "  xcode-select --install"
        exit 1
    fi
fi

# Check for Renode
echo ""
echo "Checking for Renode..."
if command_exists renode; then
    VERSION=$(renode --version 2>&1 | head -n1)
    echo "✅ Renode found: $VERSION"
else
    echo "❌ Renode not found"
    
    if [ "$OS" = "linux" ]; then
        echo "Would you like to install Renode? (y/n)"
        read -r response
        if [[ "$response" =~ ^[Yy]$ ]]; then
            echo "Downloading Renode..."
            wget https://github.com/renode/renode/releases/download/v1.14.0/renode_1.14.0_amd64.deb
            echo "Installing Renode..."
            sudo dpkg -i renode_1.14.0_amd64.deb
            sudo apt-get install -f  # Fix any dependencies
            rm renode_1.14.0_amd64.deb
            echo "✅ Renode installed"
        else
            echo "⚠️  Skipping Renode installation"
            echo "   Download from: https://renode.io/"
        fi
    elif [ "$OS" = "macos" ]; then
        echo "Please install with Homebrew:"
        echo "  brew install --cask renode"
        exit 1
    fi
fi

# Build the project
echo ""
echo "========================================"
echo "Building Minimal RTOS..."
echo "========================================"
make clean
make

if [ $? -eq 0 ]; then
    echo ""
    echo "✅ Build successful!"
    echo ""
    echo "Next steps:"
    echo "  1. Run: renode run_rtos.resc"
    echo "  2. Watch the LED analyzers"
    echo "  3. Read README.md for more info"
    echo ""
    echo "Happy RTOS learning! 🚀"
else
    echo ""
    echo "❌ Build failed. Please check errors above."
    exit 1
fi
