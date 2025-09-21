#!/bin/bash

# Performance Benchmark Script

set -e

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$PROJECT_ROOT"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

BENCHMARK_PORT=19080
SERVER_PID=""
RESULTS_FILE="benchmark_results.txt"

cleanup() {
    if [ ! -z "$SERVER_PID" ]; then
        kill $SERVER_PID 2>/dev/null || true
        wait $SERVER_PID 2>/dev/null || true
    fi
}

trap cleanup EXIT

start_benchmark_server() {
    echo -e "${BLUE}Starting benchmark server...${NC}"
    ./bin/ddos_protection -p $BENCHMARK_PORT > benchmark_server.log 2>&1 &
    SERVER_PID=$!
    sleep 3
    
    if ! kill -0 $SERVER_PID 2>/dev/null; then
        echo -e "${RED}Failed to start benchmark server${NC}"
        exit 1
    fi
    
    echo -e "${GREEN}Benchmark server started (PID: $SERVER_PID)${NC}"
}

run_apache_bench() {
    echo -e "${BLUE}=== Apache Bench Performance Test ===${NC}"
    
    if ! command -v ab > /dev/null; then
        echo -e "${YELLOW}Apache Bench not installed, skipping...${NC}"
        return
    fi
    
    echo "Running AB test: 10,000 requests with 100 concurrent connections..."
    ab -n 10000 -c 100 http://localhost:$BENCHMARK_PORT/ > ab_results.txt 2>&1 || true
    
    if [ -f ab_results.txt ]; then
        echo "Results:"
        grep "Requests per second" ab_results.txt || echo "No RPS data found"
        grep "Time per request" ab_results.txt | head -1 || echo "No timing data found"
        grep "Transfer rate" ab_results.txt || echo "No transfer rate data found"
        echo
    fi
}

run_wrk_benchmark() {
    echo -e "${BLUE}=== wrk Performance Test ===${NC}"
    
    if ! command -v wrk > /dev/null; then
        echo -e "${YELLOW}wrk not installed, skipping...${NC}"
        return
    fi
    
    echo "Running wrk test: 60 seconds with 50 connections..."
    wrk -t4 -c50 -d60s http://localhost:$BENCHMARK_PORT/ > wrk_results.txt 2>&1 || true
    
    if [ -f wrk_results.txt ]; then
        echo "Results:"
        cat wrk_results.txt
        echo
    fi
}

run_curl_flood_test() {
    echo -e "${BLUE}=== Curl Flood Test ===${NC}"
    
    echo "Testing rate limiting with 200 rapid requests..."
    start_time=$(date +%s)
    
    for i in {1..200}; do
        curl -s -w "%{http_code}\n" http://localhost:$BENCHMARK_PORT/ >> curl_responses.txt &
        if [ $((i % 20)) -eq 0 ]; then
            wait  # Wait every 20 requests to prevent overwhelming
        fi
    done
    wait
    
    end_time=$(date +%s)
    duration=$((end_time - start_time))
    
    echo "Completed 200 requests in ${duration} seconds"
    echo "Response code distribution:"
    sort curl_responses.txt | uniq -c
    echo
}

run_memory_usage_test() {
    echo -e "${BLUE}=== Memory Usage Test ===${NC}"
    
    if command -v pmap > /dev/null; then
        echo "Memory usage during load:"
        pmap -d $SERVER_PID | tail -1
    elif command -v ps > /dev/null; then
        echo "Process memory usage:"
        ps -o pid,vsz,rss,comm -p $SERVER_PID
    fi
    echo
}

run_connection_limit_test() {
    echo -e "${BLUE}=== Connection Limit Test ===${NC}"
    
    echo "Testing concurrent connection handling..."
    
    # Start 50 slow connections
    for i in {1..50}; do
        (sleep 10; curl -s http://localhost:$BENCHMARK_PORT/ > /dev/null) &
    done
    
    sleep 2
    
    # Test if server still responds to new connections
    if curl -s -w "%{http_code}" http://localhost:$BENCHMARK_PORT/ | grep -q "200\|429"; then
        echo -e "${GREEN}✓ Server handles concurrent connections properly${NC}"
    else
        echo -e "${RED}✗ Server failed under concurrent connection load${NC}"
    fi
    
    # Clean up background processes
    jobs -p | xargs kill 2>/dev/null || true
    wait 2>/dev/null || true
    echo
}

generate_benchmark_report() {
    echo -e "${BLUE}=== Benchmark Summary ===${NC}"
    echo "Timestamp: $(date)"
    echo "Server Configuration:"
    echo "  Port: $BENCHMARK_PORT"
    echo "  PID: $SERVER_PID"
    
    if [ -f server_stats.txt ]; then
        echo "Server Statistics:"
        cat server_stats.txt
    fi
    
    echo
    echo "Benchmark completed. Detailed results saved to individual files:"
    echo "  - ab_results.txt (Apache Bench)"
    echo "  - wrk_results.txt (wrk)"
    echo "  - curl_responses.txt (Curl flood test)"
    echo "  - benchmark_server.log (Server logs)"
}

main() {
    echo -e "${BLUE}Advanced DDoS Protection Benchmark Suite${NC}"
    echo
    
    # Build optimized version
    echo "Building optimized version..."
    make clean > /dev/null
    make release > /dev/null
    
    start_benchmark_server
    run_apache_bench
    run_wrk_benchmark
    run_curl_flood_test
    run_memory_usage_test
    run_connection_limit_test
    generate_benchmark_report
    
    echo -e "${GREEN}Benchmark completed!${NC}"
}

main "$@"
