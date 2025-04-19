// // sync_store.c (με χρήση της list)

// #include "sync_store.h"
// #include "list.h"     // από τη βιβλιοθήκη σου
// #include <stdlib.h>
// #include <string.h>

// static int compare_source(Pointer a, Pointer b) {
//     return strcmp(((SyncInfo*)a)->source, ((SyncInfo*)b)->source);
// }

// SyncStore* init_store() {
//     SyncStore *store = malloc(sizeof(SyncStore));
//     store->list = list_create(free);  // κάθε SyncInfo θα γίνεται free αυτόματα
//     return store;
// }

// int add_to_store(SyncStore *store, const char *src, const char *tgt) {

//     SyncInfo* info = malloc(sizeof(SyncInfo));
// info->source = strdup(src);
// info->target = strdup(tgt);
// info->last_sync_time = 0;
// info->error_count = 0;
// info->active = true;
// info->watch_descriptor = -1;    // init
// info->next = store->head;
// store->head = info;

//     // SyncInfo *info = malloc(sizeof(SyncInfo));
//     // strcpy(info->source, src);
//     // strcpy(info->target, tgt);
//     // info->last_sync_time = 0;
//     // info->active = 1;
//     // info->error_count = 0;

//     // if (list_find(store->list, info, compare_source)) {
//     //     free(info);
//     //     return 0;  // ήδη υπάρχει
//     // }

//     // list_insert_next(store->list, NULL, info);
//     // return 1;
// }

// SyncInfo* find_by_source(SyncStore *store, const char *src) {
//     SyncInfo key;
//     strcpy(key.source, src);
//     return list_find(store->list, &key, compare_source);
// }

// int cancel_source(SyncStore *store, const char *src) {
//     SyncInfo *info = find_by_source(store, src);
//     if (info && info->active) {
//         info->active = 0;
//         return 1;
//     }
//     return 0;
// }

// void update_sync_info(SyncInfo *info, time_t now, int errors) {
//     if (info) {
//         info->last_sync_time = now;
//         info->error_count = errors;
//     }
// }

// void set_active(SyncInfo *info, int active) {
//     if (info)
//         info->active = active;
// }

// void free_store(SyncStore *store) {
//     list_destroy(store->list);
//     free(store);
// }


#include "sync_store.h"
#include "list.h"
#include <stdlib.h>
#include <string.h>

static int compare_source(Pointer a, Pointer b) {
    return strcmp(((SyncInfo*)a)->source, ((SyncInfo*)b)->source);
}

SyncStore* init_store() {
    SyncStore *store = malloc(sizeof(SyncStore));
    store->list = list_create(free);  // θα κάνει free τα SyncInfo
    return store;
}

int add_to_store(SyncStore *store, const char *src, const char *tgt) {
    // Check if source already exists
    SyncInfo temp;
    temp.source = (char*)src;
    if (list_find(store->list, &temp, compare_source))
        return 0;

    SyncInfo* info = malloc(sizeof(SyncInfo));
    info->source = strdup(src);
    info->target = strdup(tgt);
    info->last_sync_time = 0;
    info->error_count = 0;
    info->active = true;
    info->watch_descriptor = -1;

    list_insert_next(store->list, NULL, info);
    return 1;
}

SyncInfo* find_by_source(SyncStore *store, const char *src) {
    SyncInfo temp;
    temp.source = (char*)src;
    return list_find(store->list, &temp, compare_source);
}

int cancel_source(SyncStore *store, const char *src) {
    SyncInfo *info = find_by_source(store, src);
    if (info && info->active) {
        info->active = false;
        return 1;
    }
    return 0;
}

void update_sync_info(SyncInfo *info, time_t now, int errors) {
    if (info) {
        info->last_sync_time = now;
        info->error_count = errors;
    }
}

void set_active(SyncInfo *info, int active) {
    if (info)
        info->active = active;
}

void free_store(SyncStore *store) {
    list_destroy(store->list);
    free(store);
}
