// sync_store.h

#ifndef SYNC_STORE_H
#define SYNC_STORE_H

#include <time.h>
#include "list.h"

typedef struct {
    char source[512];
    char target[512];
    time_t last_sync_time;
    int active;
    int error_count;
} SyncInfo;

typedef struct {
    List list;  // generic list που περιέχει SyncInfo*
} SyncStore;

SyncStore* init_store();
void free_store(SyncStore *store);

int add_to_store(SyncStore *store, const char *source, const char *target);
SyncInfo* find_by_source(SyncStore *store, const char *source);
int cancel_source(SyncStore *store, const char *source);
void update_sync_info(SyncInfo *info, time_t now, int errors);
void set_active(SyncInfo *info, int active);

#endif
