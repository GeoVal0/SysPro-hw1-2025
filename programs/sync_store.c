#include "sync_store.h"
#include "list.h"
#include <stdlib.h>
#include <string.h>

static int compare_source(Pointer a, Pointer b) {

    return strcmp(((SyncInfo*)a)->source, ((SyncInfo*)b)->source);
}

SyncStore* init_store() {

    SyncStore *store = malloc(sizeof(SyncStore));       // Δεσμεύει μνήμη για κάθε κατάλογο με τις πληροφοριες του syncinfo stuck
    store->list = list_create(free);
    return store;
}

int add_to_store(SyncStore *store, const char *source, const char *target) {    // Ελέγχει αν υπάρχει ήδη το source αλλίως το προσθέτει στη λιστα

    SyncInfo temp;
    temp.source = (char*)source;
    if (list_find(store->list, &temp, compare_source))
        return 0;

    SyncInfo* info = malloc(sizeof(SyncInfo));
    info->source = strdup(source);
    info->target = strdup(target);
    info->last_sync_time = 0;
    info->error_count = 0;
    info->active = true;
    info->watch_descriptor = -1;

    list_insert_next(store->list, NULL, info);
    return 1;
}

SyncInfo* find_by_source(SyncStore *store, const char *source) {        //Αναζήτηση στη λίστα καταλόγων

    SyncInfo temp;
    temp.source = (char*)source;
    return list_find(store->list, &temp, compare_source);
}

int cancel_source(SyncStore *store, const char *source) {       // Αν είναι ενεργός ο κατάλογος απενεργοποιει την παρακολόυθηση 

    SyncInfo *info = find_by_source(store, source);
    if (info && info->active) {
        info->active = false;
        return 1;
    }
    return 0;
}

void update_sync_info(SyncInfo *info, time_t now, int errors) {     // Ενημέρωση πεδίων

    if (info) {
        info->last_sync_time = now;
        info->error_count = errors;
    }
}

void set_active(SyncInfo *info, int active) {

    if (info)
        info->active = active;
}

void free_store(SyncStore *store) {         // Καταστροφή λίστας και syncinfo

    list_destroy(store->list);
    free(store);
}
