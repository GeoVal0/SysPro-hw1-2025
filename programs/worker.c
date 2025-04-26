#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <limits.h>

#define BUF_SIZE 4096
#define REPORT_MAX 8192

char report[REPORT_MAX];
int copied = 0, errors = 0;

void log_error(const char *filename, const char *msg) {             // Βοηθητική συνάρτηση για errors count
    
    errors++;
    char err[256];
    snprintf(err, sizeof(err), "- File %s: %s\n", filename, msg);
    strncat(report, err, REPORT_MAX - strlen(report) - 1);
}

int copy_file(const char *source, const char *destination, const char *filename) {  // Αντιγράφει το αρχείο απο source σε target
    
    char source_path[PATH_MAX], destination_path[PATH_MAX];
    snprintf(source_path, sizeof(source_path), "%s/%s", source, filename);
    snprintf(destination_path, sizeof(destination_path), "%s/%s", destination, filename);

    int fd_source = open(source_path, O_RDONLY);
    if (fd_source < 0) {
        log_error(filename, strerror(errno));
        return -1;
    }

    int fd_destination = open(destination_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_destination < 0) {
        log_error(filename, strerror(errno));
        close(fd_source);
        return -1;
    }

    char buffer[BUF_SIZE];
    ssize_t bytes;
    while ((bytes = read(fd_source, buffer, BUF_SIZE)) > 0) {
        if (write(fd_destination, buffer, bytes) != bytes) {
            log_error(filename, "Write error");
            close(fd_source);
            close(fd_destination);
            return -1;
        }
    }

    if (bytes < 0)
        log_error(filename, "Read error");

    close(fd_source);
    close(fd_destination);
    return 0;
}

void full_sync(const char *source, const char *destination) {       // Ανοίγει τον φάκελο και για καθε κανονικό αρχείο 
    
    DIR *dir = opendir(source);
    if (!dir) {
        log_error("ALL", "Could not open source directory");
        return;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type != DT_REG)
            continue;

        if (copy_file(source, destination, entry->d_name) == 0)     // το αντιγράφει
            copied++;
    }

    closedir(dir);
}

void partial_sync(const char *source, const char *destination, const char *filename) {

    if (copy_file(source, destination, filename) == 0)      // Αντιγράφει μόνο ένα αρχείο
        copied++;
}

int main(int argc, char* argv[]) {

    if (argc != 5) {                // Ελέγχει αν δόθήκαν οι σωστοί παράμετροι
        fprintf(stderr, "Usage: %s <source> <target> <filename> <operation>\n", argv[0]);
        return 1;
    }

    const char* source = argv[1];
    const char* target = argv[2];
    const char* filename = argv[3];
    const char* operation = argv[4];

    report[0] = '\0';

    if (strcmp(operation, "FULL") == 0) {   // για κάθε εντολή καλεί τις κατάλληλες συναρτήσεις
        full_sync(source, target);
    } 
    else if (strcmp(operation, "PARTIAL") == 0) {
        partial_sync(source, target, filename);
    } 
    else {
        log_error(filename, "Unknown operation");
    }

    const char* result = (errors == 0) ? "SUCCESS" : "ERROR";

    char details[256];
    snprintf(details, sizeof(details), "copied:%d errors:%d", copied, errors);

    printf("EXEC_REPORT %s %s %d %s %s %s\n", source, target, getpid(), operation, result, details);
    fflush(stdout);

    return 0;
}