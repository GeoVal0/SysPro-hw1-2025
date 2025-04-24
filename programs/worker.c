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

int copy_file(const char *src, const char *dst, const char *filename) {
    char src_path[PATH_MAX], dst_path[PATH_MAX];
    snprintf(src_path, sizeof(src_path), "%s/%s", src, filename);
    snprintf(dst_path, sizeof(dst_path), "%s/%s", dst, filename);

    int fd_src = open(src_path, O_RDONLY);
    if (fd_src < 0) {
        log_error(filename, strerror(errno));
        return -1;
    }

    int fd_dst = open(dst_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_dst < 0) {
        log_error(filename, strerror(errno));
        close(fd_src);
        return -1;
    }

    char buffer[BUF_SIZE];
    ssize_t bytes;
    while ((bytes = read(fd_src, buffer, BUF_SIZE)) > 0) {
        if (write(fd_dst, buffer, bytes) != bytes) {
            log_error(filename, "Write error");
            close(fd_src);
            close(fd_dst);
            return -1;
        }
    }

    if (bytes < 0)
        log_error(filename, "Read error");

    close(fd_src);
    close(fd_dst);
    return 0;
}

void full_sync(const char *src, const char *dst) {
    DIR *dir = opendir(src);
    if (!dir) {
        log_error("ALL", "Could not open source directory");
        return;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type != DT_REG)
            continue;

        if (copy_file(src, dst, entry->d_name) == 0)
            copied++;
    }

    closedir(dir);
}

void partial_sync(const char *src, const char *dst, const char *filename) {
    if (copy_file(src, dst, filename) == 0)
        copied++;
}

int main(int argc, char* argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s <src> <tgt> <filename> <operation>\n", argv[0]);
        return 1;
    }

    const char* src = argv[1];
    const char* tgt = argv[2];
    const char* filename = argv[3];
    const char* operation = argv[4];

    report[0] = '\0'; // initialize

    if (strcmp(operation, "FULL") == 0) {
        full_sync(src, tgt);
    } else if (strcmp(operation, "PARTIAL") == 0) {
        partial_sync(src, tgt, filename);
    } else {
        log_error(filename, "Unknown operation");
    }

    const char* result = (errors == 0) ? "SUCCESS" : "ERROR";

    char details[256];
    snprintf(details, sizeof(details), "copied:%d errors:%d", copied, errors);

    printf("EXEC_REPORT %s %s %d %s %s %s\n",
           src, tgt, getpid(), operation, result, details);
    fflush(stdout);

    return 0;
}
