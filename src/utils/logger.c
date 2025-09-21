#include "logger.h"

int logger_init(ddos_logger_t* logger, const char* main_file, const char* attack_file) {
    if (!logger) return -1;
    
    memset(logger, 0, sizeof(ddos_logger_t));
    
    logger->main_log = fopen(main_file, "a");
    if (!logger->main_log) {
        perror("Failed to open main log file");
        return -1;
    }
    
    logger->attack_log = fopen(attack_file, "a");
    if (!logger->attack_log) {
        perror("Failed to open attack log file");
        fclose(logger->main_log);
        return -1;
    }
    
    if (pthread_mutex_init(&logger->mutex, NULL) != 0) {
        fclose(logger->main_log);
        fclose(logger->attack_log);
        return -1;
    }
    
    logger->min_level = LOG_INFO;
    
    return 0;
}

void logger_cleanup(ddos_logger_t* logger) {
    if (!logger) return;
    
    pthread_mutex_lock(&logger->mutex);
    
    if (logger->main_log) {
        fclose(logger->main_log);
        logger->main_log = NULL;
    }
    
    if (logger->attack_log) {
        fclose(logger->attack_log);
        logger->attack_log = NULL;
    }
    
    if (logger->json_log) {
        fclose(logger->json_log);
        logger->json_log = NULL;
    }
    
    if (logger->debug_log) {
        fclose(logger->debug_log);
        logger->debug_log = NULL;
    }
    
    pthread_mutex_unlock(&logger->mutex);
    pthread_mutex_destroy(&logger->mutex);
}

static const char* level_to_string(log_level_t level) {
    switch (level) {
        case LOG_DEBUG: return "DEBUG";
        case LOG_INFO: return "INFO";
        case LOG_WARN: return "WARN";
        case LOG_ERROR: return "ERROR";
        case LOG_CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

void logger_log(ddos_logger_t* logger, log_level_t level, const char* category, 
                const char* message, const char* ip) {
    if (!logger || !message || level < logger->min_level) return;
    
    pthread_mutex_lock(&logger->mutex);
    
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    char timestamp[64];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", tm_info);
    
    const char* level_str = level_to_string(level);
    const char* ip_str = ip ? ip : "N/A";
    
    // Main log
    if (logger->main_log) {
        fprintf(logger->main_log, "[%s] [%s] [%s] %s: %s\n", 
                timestamp, level_str, category, ip_str, message);
        fflush(logger->main_log);
    }
    
    // JSON log
    if (logger->json_log && logger->json_enabled) {
        fprintf(logger->json_log, 
                "{\"timestamp\":\"%s\",\"level\":\"%s\",\"category\":\"%s\","
                "\"ip\":\"%s\",\"message\":\"%s\"}\n",
                timestamp, level_str, category, ip_str, message);
        fflush(logger->json_log);
    }
    
    // Debug log
    if (logger->debug_log && logger->debug_enabled && level == LOG_DEBUG) {
        fprintf(logger->debug_log, "[%s] %s: %s\n", timestamp, ip_str, message);
        fflush(logger->debug_log);
    }
    
    pthread_mutex_unlock(&logger->mutex);
}

void logger_log_attack(ddos_logger_t* logger, const char* ip, attack_type_t attack_type, 
                       const char* details) {
    if (!logger || !logger->attack_log) return;
    
    const char* attack_names[] = {
        "NONE", "SYN_FLOOD", "HTTP_FLOOD", "SLOWLORIS", "POST_FLOOD",
        "DNS_AMP", "NTP_AMP", "UDP_FLOOD", "PING_FLOOD", "SSL_EXHAUSTION",
        "PATTERN_BASED", "BEHAVIORAL"
    };
    
    const char* attack_name = (attack_type < 12) ? attack_names[attack_type] : "UNKNOWN";
    
    pthread_mutex_lock(&logger->mutex);
    
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    char timestamp[64];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", tm_info);
    
    fprintf(logger->attack_log, "[%s] ATTACK %s from %s: %s\n", 
            timestamp, attack_name, ip ? ip : "unknown", details ? details : "");
    fflush(logger->attack_log);
    
    pthread_mutex_unlock(&logger->mutex);
}