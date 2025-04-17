#include <stdio.h>
#include "../include/logger.h"

int main() {
    const char *logfile = "bin/logger_test_output.log";

    log_to_file(logfile, "This is a plain log entry with no formatting.");
    
    log_to_filef(logfile, "Sync started for %s -> %s", "/home/user/docs", "/backup/docs");
    log_to_filef(logfile, "Copied %d files, skipped %d", 7, 2);
    log_to_filef(logfile, "Error: %s", "Permission denied on file notes.txt");

    printf("Logs written to: %s\n", logfile);
    return 0;
}
