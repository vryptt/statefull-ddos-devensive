#include "ddos_protection.h"
#include <signal.h>
#include <getopt.h>

static ddos_core_t* g_core = NULL;

void signal_handler(int sig) {
    if (g_core) {
        printf("\nReceived signal %d, shutting down gracefully...\n", sig);
        ddos_core_stop(g_core);
    }
}

void print_usage(const char* program_name) {
    printf("Advanced DDoS Protection System v%s\n", "2.0.0");
    printf("Usage: %s [OPTIONS]\n\n", program_name);
    printf("Options:\n");
    printf("  -p, --port PORT       Port to listen on (default: 8080)\n");
    printf("  -c, --config FILE     Configuration file path\n");
    printf("  -d, --daemon          Run as daemon\n");
    printf("  -v, --verbose         Verbose logging\n");
    printf("  -t, --test            Test configuration and exit\n");
    printf("  -s, --status          Show system status\n");
    printf("  -h, --help            Show this help message\n");
    printf("  -V, --version         Show version information\n");
    printf("\nFeatures:\n");
    printf("  • Advanced rate limiting with ML-based adaptation\n");
    printf("  • Multi-layer attack detection (12 attack types)\n");
    printf("  • Challenge-response and CAPTCHA systems\n");
    printf("  • Geographic and behavioral blocking\n");
    printf("  • Real-time statistics and monitoring\n");
    printf("  • High-performance concurrent processing\n");
}

int main(int argc, char* argv[]) {
    int port = 8080;
    const char* config_file = "/etc/ddos_protection/ddos_protection.conf";
    int daemon_mode = 0;
    int verbose = 0;
    int test_only = 0;
    int show_status = 0;
    
    static struct option long_options[] = {
        {"port", required_argument, 0, 'p'},
        {"config", required_argument, 0, 'c'},
        {"daemon", no_argument, 0, 'd'},
        {"verbose", no_argument, 0, 'v'},
        {"test", no_argument, 0, 't'},
        {"status", no_argument, 0, 's'},
        {"help", no_argument, 0, 'h'},
        {"version", no_argument, 0, 'V'},
        {0, 0, 0, 0}
    };
    
    int opt;
    while ((opt = getopt_long(argc, argv, "p:c:dvtshV", long_options, NULL)) != -1) {
        switch (opt) {
            case 'p':
                port = atoi(optarg);
                if (port <= 0 || port > 65535) {
                    fprintf(stderr, "Error: Invalid port number %d\n", port);
                    exit(EXIT_FAILURE);
                }
                break;
            case 'c':
                config_file = optarg;
                break;
            case 'd':
                daemon_mode = 1;
                break;
            case 'v':
                verbose = 1;
                break;
            case 't':
                test_only = 1;
                break;
            case 's':
                show_status = 1;
                break;
            case 'h':
                print_usage(argv[0]);
                exit(EXIT_SUCCESS);
            case 'V':
                printf("Advanced DDoS Protection System v%s\n", "2.0.0");
                exit(EXIT_SUCCESS);
            default:
                print_usage(argv[0]);
                exit(EXIT_FAILURE);
        }
    }
    
    // Initialize core system
    ddos_core_t core;
    g_core = &core;
    
    if (ddos_core_init(&core, config_file) != 0) {
        fprintf(stderr, "Failed to initialize DDoS protection system\n");
        exit(EXIT_FAILURE);
    }
    
    if (test_only) {
        printf("Configuration test: OK\n");
        ddos_core_cleanup(&core);
        exit(EXIT_SUCCESS);
    }
    
    if (show_status) {
        ddos_core_print_stats(&core);
        ddos_core_cleanup(&core);
        exit(EXIT_SUCCESS);
    }
    
    // Setup signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    signal(SIGPIPE, SIG_IGN);
    
    // Daemonize if requested
    if (daemon_mode) {
        if (daemon(0, 0) != 0) {
            perror("daemon");
            exit(EXIT_FAILURE);
        }
    }
    
    printf("Starting Advanced DDoS Protection System on port %d...\n", port);
    
    // Start the protection system
    if (ddos_core_start(&core, port) != 0) {
        fprintf(stderr, "Failed to start DDoS protection system\n");
        ddos_core_cleanup(&core);
        exit(EXIT_FAILURE);
    }
    
    // Print final statistics
    ddos_core_print_stats(&core);
    
    // Cleanup
    ddos_core_cleanup(&core);
    
    printf("DDoS Protection System stopped.\n");
    return 0;
}