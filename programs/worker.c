// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <fcntl.h>
// #include <errno.h>
// #include <unistd.h>
// #include <dirent.h>
// #include <sys/stat.h>
// #include <sys/types.h>
// #include <limits.h>
// #include <time.h>

// #define BUF_SIZE 4096
// #define REPORT_MAX 8192

// char report[REPORT_MAX];
// int copied = 0, skipped = 0, errors = 0;

// void log_error(const char *filename, const char *msg) {
//     errors++;
//     char err[256];
//     snprintf(err, sizeof(err), "- File %s: %s\n", filename, msg);
//     strncat(report, err, REPORT_MAX - strlen(report) - 1);
// }

// int copy_file(const char *src, const char *dst, const char *filename) {
//     char src_path[PATH_MAX], dst_path[PATH_MAX];
//     snprintf(src_path, sizeof(src_path), "%s/%s", src, filename);
//     snprintf(dst_path, sizeof(dst_path), "%s/%s", dst, filename);

//     int fd_src = open(src_path, O_RDONLY);
//     if (fd_src < 0) {
//         log_error(filename, strerror(errno));
//         return -1;
//     }

//     int fd_dst = open(dst_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
//     if (fd_dst < 0) {
//         log_error(filename, strerror(errno));
//         close(fd_src);
//         return -1;
//     }

//     char buffer[BUF_SIZE];
//     ssize_t bytes;
//     while ((bytes = read(fd_src, buffer, BUF_SIZE)) > 0) {
//         if (write(fd_dst, buffer, bytes) != bytes) {
//             log_error(filename, "Write error");
//             close(fd_src);
//             close(fd_dst);
//             return -1;
//         }
//     }

//     if (bytes < 0)
//         log_error(filename, "Read error");

//     close(fd_src);
//     close(fd_dst);
//     return 0;
// }

// void delete_file(const char *dst, const char *filename) {
//     char path[PATH_MAX];
//     snprintf(path, sizeof(path), "%s/%s", dst, filename);
//     if (unlink(path) != 0)
//         log_error(filename, strerror(errno));
// }

// void full_sync(const char *src, const char *dst) {
//     DIR *d = opendir(src);
//     if (!d) {
//         log_error("ALL", "Could not open source dir");
//         return;
//     }

//     struct dirent *entry;
//     while ((entry = readdir(d)) != NULL) {
//         if (entry->d_type != DT_REG)
//             continue;

//         if (copy_file(src, dst, entry->d_name) == 0)
//             copied++;
//         else
//             skipped++;
//     }
//     closedir(d);
// }

// int main(int argc, char *argv[]) {
//     if (argc != 5) {
//         fprintf(stderr, "Usage: %s <src> <dst> <filename> <operation>\n", argv[0]);
//         exit(1);
//     }

//     const char *src = argv[1];
//     const char *dst = argv[2];
//     const char *filename = argv[3];
//     const char *operation = argv[4];

//     report[0] = '\0';

//     // Start report
//     printf("EXEC_REPORT_START\n");

//     if (strcmp(operation, "FULL") == 0 && strcmp(filename, "ALL") == 0) {
//         full_sync(src, dst);
//     } else if (strcmp(operation, "ADDED") == 0 || strcmp(operation, "MODIFIED") == 0) {
//         if (copy_file(src, dst, filename) == 0)
//             copied++;
//         else
//             skipped++;
//     } else if (strcmp(operation, "DELETED") == 0) {
//         delete_file(dst, filename);
//     } else {
//         log_error(filename, "Unknown operation");
//     }

//     // Status
//     if (errors > 0 && copied == 0)
//         printf("STATUS: ERROR\n");
//     else if (errors > 0)
//         printf("STATUS: PARTIAL\n");
//     else
//         printf("STATUS: SUCCESS\n");

//     // Details
//     printf("DETAILS: %d files copied, %d skipped\n", copied, skipped);

//     if (errors > 0) {
//         printf("ERRORS:\n%s", report);
//     }

//     printf("EXEC_REPORT_END\n");
//     return 0;
// }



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
#include <time.h>

#define BUF_SIZE 4096
#define REPORT_MAX 8192

char report[REPORT_MAX];
int copied = 0, skipped = 0, errors = 0;

void log_error(const char *filename, const char *msg) {
    errors++;
    char err[256];
    snprintf(err, sizeof(err), "- File %s: %s\n", filename, msg);
    strncat(report, err, REPORT_MAX - strlen(report) - 1);
}

int copy_file (const char *src, const char *dst, const char *filename) {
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

void delete_file(const char *dst, const char *filename) {
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/%s", dst, filename);
    if (unlink(path) != 0)
        log_error(filename, strerror(errno));
}

void full_sync(const char *src, const char *dst) {
    DIR *d = opendir(src);
    if (!d) {
        log_error("ALL", "Could not open source dir");
        return;
    }

    struct dirent *entry;
    while ((entry = readdir(d)) != NULL) {
        if (entry->d_type != DT_REG)
            continue;

        if (copy_file(src, dst, entry->d_name) == 0)
            copied++;
        else
            skipped++;
    }
    closedir(d);
}

// int main(int argc, char *argv[]) {
//     if (argc != 5) {
//         fprintf(stderr, "Usage: %s <src> <dst> <filename> <operation>\n", argv[0]);
//         exit(1);
//     }

//     const char *src = argv[1];
//     const char *dst = argv[2];
//     const char *filename = argv[3];
//     const char *operation = argv[4];

//     report[0] = '\0';

//     // Start report
//     printf("EXEC_REPORT_START\n");

//     if (strcmp(operation, "FULL") == 0 && strcmp(filename, "ALL") == 0) {
//         full_sync(src, dst);
//     } else if (strcmp(operation, "ADDED") == 0 || strcmp(operation, "MODIFIED") == 0) {
//         if (copy_file(src, dst, filename) == 0)
//             copied++;
//         else
//             skipped++;
//     } else if (strcmp(operation, "DELETED") == 0) {
//         delete_file(dst, filename);
//     } else {
//         log_error(filename, "Unknown operation");
//     }

//     // Status
//     if (errors > 0 && copied == 0)
//         printf("STATUS: ERROR\n");
//     else if (errors > 0)
//         printf("STATUS: PARTIAL\n");
//     else
//         printf("STATUS: SUCCESS\n");

//     // Details
//     printf("DETAILS: %d files copied, %d skipped\n", copied, skipped);

//     if (errors > 0) {
//         printf("ERRORS:\n%s", report);
//     }

//     printf("EXEC_REPORT_END\n");



//     printf("EXEC_REPORT %s %s %d %s %s copied:1\n",
//         argv[1], argv[2], getpid(), argv[4], "SUCCESS");
 
//     return 0;

int main(int argc, char* argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s <src> <tgt> <filename> <operation>\n", argv[0]);
        return 1;
    }

    const char* src = argv[1];
    const char* tgt = argv[2];
    const char* filename = argv[3];
    const char* operation = argv[4];

    // Simulate doing some work
    sleep(2);

    // Dummy alternating success/error (based on filename string hash)
    int sum = 0;
    for (int i = 0; filename[i] != '\0'; i++)
        sum += filename[i];

    const char* result = (sum % 2 == 0) ? "SUCCESS" : "ERROR";
    const char* details = (sum % 2 == 0) ? "copied:3 errors:0" : "copied:2 errors:1";

    printf("EXEC_REPORT %s %s %d %s %s %s\n",
           src, tgt, getpid(), operation, result, details);

    fflush(stdout);
    return 0;
}
