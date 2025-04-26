#ifndef SYNC_STORE_H
#define SYNC_STORE_H

#include <time.h>
#include "list.h"

typedef struct SyncInfo {
    char* source;
    char* target;
    time_t last_sync_time;
    int error_count;
    bool active;

    int watch_descriptor;
    struct SyncInfo* next;

} SyncInfo;


int watch_descriptor;


typedef struct {
    List list;
    SyncInfo* head;
} SyncStore;

SyncStore* init_store();

void free_store(SyncStore *store);

int add_to_store(SyncStore *store, const char *source, const char *target);

SyncInfo* find_by_source(SyncStore *store, const char *source);

int cancel_source(SyncStore *store, const char *source);

void update_sync_info(SyncInfo *info, time_t now, int errors);

void set_active(SyncInfo *info, int active);

#endif
