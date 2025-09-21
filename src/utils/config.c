#include "config.h"
#include <ctype.h>

int config_init(ddos_config_t* config) {
    if (!config) return -1;
    
    memset(config, 0, sizeof(ddos_config_t));
    
    // Set default values
    config->enabled = 1;
    config->max_requests_per_second = DEFAULT_MAX_REQUESTS_PER_SECOND;
    config->blacklist_duration = DEFAULT_BLACKLIST_DURATION;
    config->cleanup_interval = DEFAULT_CLEANUP_INTERVAL;
    config->adaptive_rate_limiting = 1;
    config->behavioral_analysis = 1;
    config->challenge_response = 1;
    config->ml_enabled = 1;
    config->syn_flood_threshold = DEFAULT_SYN_FLOOD_THRESHOLD;
    config->http_flood_threshold = DEFAULT_HTTP_FLOOD_THRESHOLD;
    config->slowloris_timeout = DEFAULT_SLOWLORIS_TIMEOUT;
    config->concurrent_connection_limit = MAX_CONCURRENT_CONNECTIONS;
    config->anomaly_threshold = 0.7;
    config->verbose_logging = 1;
    
    return 0;
}

static char* trim_whitespace(char* str) {
    // Trim leading whitespace
    while (isspace(*str)) str++;
    
    // Trim trailing whitespace
    char* end = str + strlen(str) - 1;
    while (end > str && isspace(*end)) end--;
    end[1] = '\0';
    
    return str;
}

static int parse_network_cidr(const char* cidr, uint32_t* network, uint32_t* mask) {
    char ip_str[32];
    int prefix_len;
    
    if (sscanf(cidr, "%31[^/]/%d", ip_str, &prefix_len) != 2) {
        return -1;
    }
    
    if (prefix_len < 0 || prefix_len > 32) {
        return -1;
    }
    
    *network = inet_addr(ip_str);
    *mask = htonl(~((1ULL << (32 - prefix_len)) - 1));
    *network &= *mask;
    
    return 0;
}

int config_load(ddos_config_t* config, const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        printf("Warning: Config file '%s' not found, using defaults\n", filename);
        return 0;
    }
    
    char line[CONFIG_LINE_SIZE];
    int line_number = 0;
    
    while (fgets(line, sizeof(line), file)) {
        line_number++;
        
        // Skip comments and empty lines
        char* trimmed = trim_whitespace(line);
        if (*trimmed == '#' || *trimmed == '\0') continue;
        
        // Find the equals sign
        char* equals = strchr(trimmed, '=');
        if (!equals) {
            printf("Warning: Invalid line %d in config file\n", line_number);
            continue;
        }
        
        *equals = '\0';
        char* key = trim_whitespace(trimmed);
        char* value = trim_whitespace(equals + 1);
        
        // Parse configuration values
        if (strcmp(key, "enabled") == 0) {
            config->enabled = atoi(value);
        } else if (strcmp(key, "max_requests_per_second") == 0) {
            config->max_requests_per_second = atoi(value);
        } else if (strcmp(key, "blacklist_duration") == 0) {
            config->blacklist_duration = atoi(value);
        } else if (strcmp(key, "cleanup_interval") == 0) {
            config->cleanup_interval = atoi(value);
        } else if (strcmp(key, "adaptive_rate_limiting") == 0) {
            config->adaptive_rate_limiting = atoi(value);
        } else if (strcmp(key, "behavioral_analysis") == 0) {
            config->behavioral_analysis = atoi(value);
        } else if (strcmp(key, "geo_blocking") == 0) {
            config->geo_blocking = atoi(value);
        } else if (strcmp(key, "challenge_response") == 0) {
            config->challenge_response = atoi(value);
        } else if (strcmp(key, "captcha_enabled") == 0) {
            config->captcha_enabled = atoi(value);
        } else if (strcmp(key, "ml_enabled") == 0) {
            config->ml_enabled = atoi(value);
        } else if (strcmp(key, "syn_flood_threshold") == 0) {
            config->syn_flood_threshold = atoi(value);
        } else if (strcmp(key, "http_flood_threshold") == 0) {
            config->http_flood_threshold = atoi(value);
        } else if (strcmp(key, "slowloris_timeout") == 0) {
            config->slowloris_timeout = atoi(value);
        } else if (strcmp(key, "concurrent_connection_limit") == 0) {
            config->concurrent_connection_limit = atoi(value);
        } else if (strcmp(key, "anomaly_threshold") == 0) {
            config->anomaly_threshold = atof(value);
        } else if (strcmp(key, "verbose_logging") == 0) {
            config->verbose_logging = atoi(value);
        } else if (strcmp(key, "json_logging") == 0) {
            config->json_logging = atoi(value);
        } else if (strcmp(key, "pcap_logging") == 0) {
            config->pcap_logging = atoi(value);
        } else if (strncmp(key, "whitelist_", 10) == 0) {
            // Parse whitelist entry
            if (config->whitelist_count < MAX_WHITELIST_IPS) {
                whitelist_entry_t* entry = &config->whitelist[config->whitelist_count];
                if (parse_network_cidr(value, &entry->network, &entry->mask) == 0) {
                    snprintf(entry->description, sizeof(entry->description), 
                            "Config entry %d", config->whitelist_count);
                    config->whitelist_count++;
                } else {
                    printf("Warning: Invalid whitelist CIDR '%s' on line %d\n", value, line_number);
                }
            }
        } else if (strncmp(key, "pattern_", 8) == 0) {
            // Parse attack pattern
            if (config->pattern_count < MAX_PATTERN_RULES) {
                attack_pattern_t* pattern = &config->patterns[config->pattern_count];
                
                // Format: pattern|severity|type|action
                char* parts[4];
                int part_count = 0;
                char* token = strtok(value, "|");
                
                while (token && part_count < 4) {
                    parts[part_count++] = trim_whitespace(token);
                    token = strtok(NULL, "|");
                }
                
                if (part_count >= 3) {
                    strncpy(pattern->pattern, parts[0], sizeof(pattern->pattern) - 1);
                    pattern->severity = atoi(parts[1]);
                    pattern->type = atoi(parts[2]);
                    pattern->action = (part_count > 3) ? atoi(parts[3]) : ACTION_RATE_LIMIT;
                    pattern->enabled = 1;
                    config->pattern_count++;
                } else {
                    printf("Warning: Invalid pattern format on line %d\n", line_number);
                }
            }
        } else if (strncmp(key, "geo_block_", 10) == 0) {
            // Parse geographic block
            if (config->geo_block_count < MAX_GEO_BLOCKS) {
                geo_block_entry_t* entry = &config->geo_blocks[config->geo_block_count];
                
                char* pipe = strchr(value, '|');
                if (pipe) {
                    *pipe = '\0';
                    strncpy(entry->country_code, trim_whitespace(value), 2);
                    entry->country_code[2] = '\0';
                    entry->blocked = atoi(trim_whitespace(pipe + 1));
                    snprintf(entry->region, sizeof(entry->region), "Blocked via config");
                    config->geo_block_count++;
                } else {
                    printf("Warning: Invalid geo_block format on line %d\n", line_number);
                }
            }
        } else {
            printf("Warning: Unknown configuration key '%s' on line %d\n", key, line_number);
        }
    }
    
    fclose(file);
    
    printf("Configuration loaded: %d patterns, %d whitelist entries, %d geo-blocks\n",
           config->pattern_count, config->whitelist_count, config->geo_block_count);
    
    return 0;
}

int config_validate(const ddos_config_t* config) {
    if (!config) return -1;
    
    // Validate basic parameters
    if (config->max_requests_per_second <= 0 || config->max_requests_per_second > 10000) {
        printf("Error: Invalid max_requests_per_second: %d\n", config->max_requests_per_second);
        return -1;
    }
    
    if (config->blacklist_duration <= 0 || config->blacklist_duration > 86400) {
        printf("Error: Invalid blacklist_duration: %d\n", config->blacklist_duration);
        return -1;
    }
    
    if (config->anomaly_threshold < 0.0 || config->anomaly_threshold > 1.0) {
        printf("Error: Invalid anomaly_threshold: %.2f\n", config->anomaly_threshold);
        return -1;
    }
    
    return 0;
}

int config_is_whitelisted(const ddos_config_t* config, const char* ip) {
    uint32_t ip_addr = inet_addr(ip);
    
    for (int i = 0; i < config->whitelist_count; i++) {
        if ((ip_addr & config->whitelist[i].mask) == config->whitelist[i].network) {
            return 1;
        }
    }
    return 0;
}

void config_cleanup(ddos_config_t* config) {
    if (config) {
        memset(config, 0, sizeof(ddos_config_t));
    }
}