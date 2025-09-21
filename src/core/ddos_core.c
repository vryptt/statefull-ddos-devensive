#include "ddos_core.h"

static ddos_core_t* g_ddos_core = NULL;

int ddos_core_init(ddos_core_t* core, const char* config_file) {
    if (!core) return -1;
    
    memset(core, 0, sizeof(ddos_core_t));
    g_ddos_core = core;
    
    // Initialize components
    if (config_init(&core->config) != 0) {
        printf("Failed to initialize configuration\n");
        return -1;
    }
    
    if (config_file && config_load(&core->config, config_file) != 0) {
        printf("Failed to load configuration from %s\n", config_file);
        return -1;
    }
    
    if (config_validate(&core->config) != 0) {
        printf("Configuration validation failed\n");
        return -1;
    }
    
    if (logger_init(&core->logger, "ddos_main.log", "ddos_attacks.log") != 0) {
        printf("Failed to initialize logger\n");
        return -1;
    }
    
    if (hash_table_init(&core->client_table) != 0) {
        printf("Failed to initialize client table\n");
        logger_cleanup(&core->logger);
        return -1;
    }
    
    if (pthread_mutex_init(&core->status_mutex, NULL) != 0) {
        printf("Failed to initialize status mutex\n");
        hash_table_cleanup(&core->client_table);
        logger_cleanup(&core->logger);
        return -1;
    }
    
    core->status = STATUS_STOPPED;
    LOG_INFO(&core->logger, "INIT", "DDoS Core initialized successfully", NULL);
    
    return 0;
}

ddos_status_t ddos_core_get_status(ddos_core_t* core) {
    if (!core) return STATUS_ERROR;
    
    pthread_mutex_lock(&core->status_mutex);
    ddos_status_t status = core->status;
    pthread_mutex_unlock(&core->status_mutex);
    
    return status;
}

protection_action_t ddos_core_make_decision(ddos_core_t* core, const char* client_ip,
                                           const char* request_data, int request_size) {
    if (!core || !client_ip) return ACTION_DROP;
    
    // Check if whitelisted
    if (config_is_whitelisted(&core->config, client_ip)) {
        return ACTION_ALLOW;
    }
    
    // Find or create client record
    client_info_t* client = hash_table_find(&core->client_table, client_ip);
    if (!client) {
        client = hash_table_insert(&core->client_table, client_ip);
        if (!client) {
            LOG_ERROR(&core->logger, "CORE", "Failed to create client record", client_ip);
            return ACTION_DROP;
        }
        LOG_INFO(&core->logger, "CLIENT", "New client tracked", client_ip);
    }
    
    // Update client statistics
    time_t now = time(NULL);
    client->total_requests++;
    client->last_request = now;
    
    // Simple rate limiting check
    int time_window = now - client->first_seen + 1;
    int current_rate = client->total_requests / time_window;
    
    if (current_rate > core->config.max_requests_per_second) {
        client->current_action = ACTION_RATE_LIMIT;
        LOG_WARN(&core->logger, "RATE_LIMIT", "Rate limit exceeded", client_ip);
        return ACTION_RATE_LIMIT;
    }
    
    client->current_action = ACTION_ALLOW;
    return ACTION_ALLOW;
}

void ddos_core_cleanup(ddos_core_t* core) {
    if (!core) return;
    
    LOG_INFO(&core->logger, "CLEANUP", "Starting cleanup process", NULL);
    
    // Cleanup components
    hash_table_cleanup(&core->client_table);
    logger_cleanup(&core->logger);
    config_cleanup(&core->config);
    
    pthread_mutex_destroy(&core->status_mutex);
    
    memset(core, 0, sizeof(ddos_core_t));
    g_ddos_core = NULL;
    
    printf("DDoS Core cleanup completed\n");
}

void ddos_core_signal_handler(int signal) {
    if (g_ddos_core) {
        LOG_INFO(&g_ddos_core->logger, "SIGNAL", "Shutdown signal received", NULL);
        g_ddos_core->shutdown_requested = 1;
    }
}