#!/bin/bash

set -e

PROJECT_NAME="ddos_protection"
VERSION="2.0.0"
BUILD_TYPE="${1:-release}"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

print_header() {
    echo -e "${BLUE}================================${NC}"
    echo -e "${BLUE}  Advanced DDoS Protection${NC}"
    echo -e "${BLUE}  Build Script v${VERSION}${NC}"
    echo -e "${BLUE}================================${NC}"
    echo
}

print_status() {
    echo -e "${GREEN}[BUILD]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARN]${NC} $1"
}

check_dependencies() {
    print_status "Checking build dependencies..."
    
    local missing_deps=()
    
    if ! command -v gcc > /dev/null; then
        missing_deps+=("gcc")
    fi
    
    if ! command -v make > /dev/null; then
        missing_deps+=("make")
    fi
    
    if ! pkg-config --exists openssl; then
        print_warning "OpenSSL development libraries not found (optional)"
    fi
    
    if [ ${#missing_deps[@]} -gt 0 ]; then
        print_error "Missing required dependencies: ${missing_deps[*]}"
        echo "Please install them using your package manager:"
        echo "  Debian/Ubuntu: sudo apt-get install build-essential libssl-dev"
        echo "  RHEL/CentOS: sudo yum groupinstall 'Development Tools' && sudo yum install openssl-devel"
        exit 1
    fi
    
    print_status "All dependencies satisfied"
}

clean_build() {
    print_status "Cleaning previous builds..."
    make clean > /dev/null 2>&1 || true
    print_status "Clean completed"
}

build_project() {
    print_status "Building project (${BUILD_TYPE} mode)..."
    
    case "$BUILD_TYPE" in
        "debug")
            make debug
            ;;
        "profile")
            make profile
            ;;
        "release")
            make release
            ;;
        *)
            print_error "Invalid build type: $BUILD_TYPE"
            echo "Valid types: debug, release, profile"
            exit 1
            ;;
    esac
    
    print_status "Build completed successfully"
}

run_tests() {
    if [ "$2" = "--test" ]; then
        print_status "Running tests..."
        make test
        print_status "All tests passed"
    fi
}

main() {
    print_header
    
    check_dependencies
    clean_build
    build_project
    run_tests "$@"
    
    echo
    echo -e "${GREEN}✓ Build completed successfully!${NC}"
    echo -e "Binary: ${BLUE}bin/${PROJECT_NAME}${NC}"
    echo -e "Run with: ${YELLOW}./bin/${PROJECT_NAME} --help${NC}"
}

main "$@"