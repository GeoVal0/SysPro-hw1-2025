// test_sync_store.c

#include <stdio.h>
#include <time.h>
#include "../include/sync_store.h"  // προσαρμόζεις το path αναλόγως

void print_info(SyncInfo *info) {
    if (!info) {
        printf("Not found!\n");
        return;
    }

    printf("Source: %s\n", info->source);
    printf("Target: %s\n", info->target);
    printf("Active: %d\n", info->active);
    printf("Last Sync: %ld\n", info->last_sync_time);
    printf("Errors: %d\n", info->error_count);
    printf("-----------------------------\n");
}

int main() {
    SyncStore *store = init_store();

    // Προσθήκες
    add_to_store(store, "/home/user/docs", "/backup/docs");
    add_to_store(store, "/home/user/photos", "/backup/photos");
    add_to_store(store, "/home/user/music", "/backup/music");

    // Αναζήτηση
    SyncInfo *info1 = find_by_source(store, "/home/user/docs");
    print_info(info1);

    // Ακύρωση παρακολούθησης
    if (cancel_source(store, "/home/user/photos"))
        printf("Cancelled monitoring for /home/user/photos\n");

    SyncInfo *info2 = find_by_source(store, "/home/user/photos");
    print_info(info2);

    // Ενημέρωση πληροφοριών sync
    update_sync_info(info1, time(NULL), 2);
    print_info(info1);

    // Μη υπαρκτό
    print_info(find_by_source(store, "/home/user/unknown"));

    // Τερματισμός
    free_store(store);
    return 0;
}
