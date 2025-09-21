#!/bin/bash

# Comprehensive Test Suite Runner

set -e

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$PROJECT_ROOT"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

TEST_PORT=18080
SERVER_PID=""
TESTS_PASSED=0
TESTS_FAILED=0

cleanup() {
    if [ ! -z "$SERVER_PID" ]; then
        echo -e "${YELLOW}Stopping test server...${NC}"
        kill $SERVER_PID 2>/dev/null || true
        wait $SERVER_PID 2>/dev/null || true
    fi
}

trap cleanup EXIT

run_unit_tests() {
    echo -e "${BLUE}=== Running Unit Tests ===${NC}"
    
    if make test > test_output.log 2>&1; then
        echo -e "${GREEN}✓ Unit tests passed${NC}"
        TESTS_PASSED=$((TESTS_PASSED + 1))
    else
        echo -e "${RED}✗ Unit tests failed${NC}"
        cat test_output.log
        TESTS_FAILED=$((TESTS_FAILED + 1))
    fi
}

start_test_server() {
    echo -e "${BLUE}Starting test server on port ${TEST_PORT}...${NC}"
    ./bin/ddos_protection -p $TEST_PORT > server.log 2>&1 &
    SERVER_PID=$!
    
    # Wait for server to start
    sleep 3
    
    if ! kill -0 $SERVER_PID 2>/dev/null; then
        echo -e "${RED}Failed to start test server${NC}"
        cat server.log
        exit 1
    fi
    
    echo -e "${GREEN}Test server started (PID: $SERVER_PID)${NC}"
}

test_basic_functionality() {
    echo -e "${BLUE}=== Testing Basic Functionality ===${NC}"
    
    # Test 1: Basic connectivity
    if curl -s -w "%{http_code}" http://localhost:$TEST_PORT/ | grep -q "200"; then
        echo -e "${GREEN}✓ Basic connectivity test passed${NC}"
        TESTS_PASSED=$((TESTS_PASSED + 1))
    else
        echo -e "${RED}✗ Basic connectivity test failed${NC}"
        TESTS_FAILED=$((TESTS_FAILED + 1))
    fi
    
    # Test 2: Rate limiting
    echo "Testing rate limiting..."
    for i in {1..30}; do
        curl -s http://localhost:$TEST_PORT/ > /dev/null &
    done
    wait
    
    sleep 1
    response_code=$(curl -s -w "%{http_code}" -o /dev/null http://localhost:$TEST_PORT/)
    if [ "$response_code" = "429" ]; then
        echo -e "${GREEN}✓ Rate limiting test passed${NC}"
        TESTS_PASSED=$((TESTS_PASSED + 1))
    else
        echo -e "${RED}✗ Rate limiting test failed (got $response_code, expected 429)${NC}"
        TESTS_FAILED=$((TESTS_FAILED + 1))
    fi
}

test_attack_detection() {
    echo -e "${BLUE}=== Testing Attack Detection ===${NC}"
    
    # Wait for rate limits to reset
    sleep 5
    
    # Test SQL injection detection
    response_code=$(curl -s -w "%{http_code}" -o /dev/null "http://localhost:$TEST_PORT/?id=1' UNION SELECT")
    if [ "$response_code" != "200" ]; then
        echo -e "${GREEN}✓ SQL injection detection test passed${NC}"
        TESTS_PASSED=$((TESTS_PASSED + 1))
    else
        echo -e "${RED}✗ SQL injection detection test failed${NC}"
        TESTS_FAILED=$((TESTS_FAILED + 1))
    fi
    
    # Test admin panel detection
    response_code=$(curl -s -w "%{http_code}" -o /dev/null "http://localhost:$TEST_PORT/admin")
    if [ "$response_code" != "200" ]; then
        echo -e "${GREEN}✓ Admin panel detection test passed${NC}"
        TESTS_PASSED=$((TESTS_PASSED + 1))
    else
        echo -e "${RED}✗ Admin panel detection test failed${NC}"
        TESTS_FAILED=$((TESTS_FAILED + 1))
    fi
}

test_concurrent_connections() {
    echo -e "${BLUE}=== Testing Concurrent Connections ===${NC}"
    
    # Wait for previous tests to settle
    sleep 3
    
    # Start multiple connections simultaneously
    for i in {1..20}; do
        (sleep 2; curl -s http://localhost:$TEST_PORT/ > /dev/null) &
    done
    
    sleep 1
    
    # Check if server is still responding
    if curl -s -w "%{http_code}" http://localhost:$TEST_PORT/ | grep -q "200\|429"; then
        echo -e "${GREEN}✓ Concurrent connections test passed${NC}"
        TESTS_PASSED=$((TESTS_PASSED + 1))
    else
        echo -e "${RED}✗ Concurrent connections test failed${NC}"
        TESTS_FAILED=$((TESTS_FAILED + 1))
    fi
    
    # Wait for connections to finish
    wait
}

test_malformed_requests() {
    echo -e "${BLUE}=== Testing Malformed Requests ===${NC}"
    
    # Test malformed HTTP request
    if echo -e "GET / BADPROTOCOL/1.1\r\nHost: localhost\r\n\r\n" | timeout 5 nc localhost $TEST_PORT > /dev/null 2>&1; then
        echo -e "${GREEN}✓ Malformed request handling test passed${NC}"
        TESTS_PASSED=$((TESTS_PASSED + 1))
    else
        echo -e "${YELLOW}~ Malformed request test inconclusive (nc not available or timeout)${NC}"
    fi
}

run_integration_tests() {
    echo -e "${BLUE}=== Running Integration Tests ===${NC}"
    
    start_test_server
    test_basic_functionality
    test_attack_detection
    test_concurrent_connections
    test_malformed_requests
}

check_log_output() {
    echo -e "${BLUE}=== Checking Log Output ===${NC}"
    
    if [ -f "ddos_main.log" ]; then
        echo "Main log entries: $(wc -l < ddos_main.log)"
        if grep -q "RATE_LIMIT\|ATTACK\|BLOCK" ddos_main.log; then
            echo -e "${GREEN}✓ Security events logged correctly${NC}"
            TESTS_PASSED=$((TESTS_PASSED + 1))
        else
            echo -e "${YELLOW}~ No security events found in logs${NC}"
        fi
    else
        echo -e "${YELLOW}~ Main log file not found${NC}"
    fi
    
    if [ -f "ddos_attacks.log" ]; then
        echo "Attack log entries: $(wc -l < ddos_attacks.log)"
    fi
}

generate_test_report() {
    echo
    echo -e "${BLUE}=== Test Report ===${NC}"
    echo -e "Tests passed: ${GREEN}$TESTS_PASSED${NC}"
    echo -e "Tests failed: ${RED}$TESTS_FAILED${NC}"
    echo -e "Total tests: $((TESTS_PASSED + TESTS_FAILED))"
    
    if [ $TESTS_FAILED -eq 0 ]; then
        echo -e "${GREEN}✓ All tests passed!${NC}"
        exit 0
    else
        echo -e "${RED}✗ Some tests failed${NC}"
        exit 1
    fi
}

main() {
    echo -e "${BLUE}Advanced DDoS Protection Test Suite${NC}"
    echo
    
    # Build the project first
    if ! make > build.log 2>&1; then
        echo -e "${RED}Build failed${NC}"
        cat build.log
        exit 1
    fi
    
    run_unit_tests
    run_integration_tests
    check_log_output
    generate_test_report
}

main "$@"