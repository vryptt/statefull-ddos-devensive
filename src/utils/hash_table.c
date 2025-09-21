#include "hash_table.h"

int hash_table_init(hash_table_t* ht) {
    if (!ht) return -1;
    
    memset(ht, 0, sizeof(hash_table_t));
    
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        if (pthread_rwlock_init(&ht->locks[i], NULL) != 0) {
            // Cleanup already initialized locks
            for (int j = 0; j < i; j++) {
                pthread_rwlock_destroy(&ht->locks[j]);
            }
            return -1;
        }
    }
    
    ht->last_cleanup = time(NULL);
    return 0;
}

void hash_table_cleanup(hash_table_t* ht) {
    if (!ht) return;
    
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        pthread_rwlock_wrlock(&ht->locks[i]);
        
        client_info_t* current = ht->buckets[i];
        while (current) {
            client_info_t* next = current->next;
            free(current);
            current = next;
        }
        ht->buckets[i] = NULL;
        
        pthread_rwlock_unlock(&ht->locks[i]);
        pthread_rwlock_destroy(&ht->locks[i]);
    }
    
    ht->total_entries = 0;
}

unsigned int hash_table_hash(const char* key) {
    unsigned int hash = 5381;
    for (int i = 0; key[i]; i++) {
        hash = ((hash << 5) + hash) + key[i];
    }
    return hash % HASH_TABLE_SIZE;
}

client_info_t* hash_table_find(hash_table_t* ht, const char* ip) {
    if (!ht || !ip) return NULL;
    
    unsigned int hash = hash_table_hash(ip);
    
    pthread_rwlock_rdlock(&ht->locks[hash]);
    
    client_info_t* current = ht->buckets[hash];
    while (current) {
        if (strcmp(current->ip, ip) == 0) {
            pthread_rwlock_unlock(&ht->locks[hash]);
            return current;
        }
        current = current->next;
    }
    
    pthread_rwlock_unlock(&ht->locks[hash]);
    return NULL;
}

client_info_t* hash_table_insert(hash_table_t* ht, const char* ip) {
    if (!ht || !ip) return NULL;
    
    unsigned int hash = hash_table_hash(ip);
    
    pthread_rwlock_wrlock(&ht->locks[hash]);
    
    // Check if already exists
    client_info_t* current = ht->buckets[hash];
    while (current) {
        if (strcmp(current->ip, ip) == 0) {
            pthread_rwlock_unlock(&ht->locks[hash]);
            return current;
        }
        current = current->next;
    }
    
    // Create new entry
    client_info_t* new_client = calloc(1, sizeof(client_info_t));
    if (!new_client) {
        pthread_rwlock_unlock(&ht->locks[hash]);
        return NULL;
    }
    
    strncpy(new_client->ip, ip, INET_ADDRSTRLEN - 1);
    new_client->first_seen = time(NULL);
    new_client->last_request = new_client->first_seen;
    new_client->reputation_score = 50; // Neutral
    new_client->trust_level = 1;
    new_client->current_action = ACTION_ALLOW;
    
    // Insert at head of chain
    new_client->next = ht->buckets[hash];
    ht->buckets[hash] = new_client;
    ht->total_entries++;
    
    pthread_rwlock_unlock(&ht->locks[hash]);
    return new_client;
}

int hash_table_remove(hash_table_t* ht, const char* ip) {
    if (!ht || !ip) return -1;
    
    unsigned int hash = hash_table_hash(ip);
    
    pthread_rwlock_wrlock(&ht->locks[hash]);
    
    client_info_t** current = &ht->buckets[hash];
    while (*current) {
        if (strcmp((*current)->ip, ip) == 0) {
            client_info_t* to_remove = *current;
            *current = (*current)->next;
            free(to_remove);
            ht->total_entries--;
            pthread_rwlock_unlock(&ht->locks[hash]);
            return 0;
        }
        current = &(*current)->next;
    }
    
    pthread_rwlock_unlock(&ht->locks[hash]);
    return -1; // Not found
}

void hash_table_cleanup_expired(hash_table_t* ht, time_t max_age) {
    if (!ht) return;
    
    time_t now = time(NULL);
    int cleaned = 0;
    
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        pthread_rwlock_wrlock(&ht->locks[i]);
        
        client_info_t** current = &ht->buckets[i];
        while (*current) {
            if ((now - (*current)->last_request) > max_age) {
                client_info_t* to_remove = *current;
                *current = (*current)->next;
                free(to_remove);
                ht->total_entries--;
                cleaned++;
            } else {
                current = &(*current)->next;
            }
        }
        
        pthread_rwlock_unlock(&ht->locks[i]);
    }
    
    ht->last_cleanup = now;
    printf("Hash table cleanup: removed %d expired entries\n", cleaned);
}

int hash_table_size(hash_table_t* ht) {
    return ht ? ht->total_entries : 0;
}

double hash_table_load_factor(hash_table_t* ht) {
    if (!ht) return 0.0;
    return (double)ht->total_entries / HASH_TABLE_SIZE;
}