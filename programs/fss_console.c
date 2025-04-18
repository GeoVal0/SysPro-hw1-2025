// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <stdarg.h>
// #include <unistd.h>
// #include <fcntl.h>
// #include <limits.h>
// #include <errno.h>
// #include <time.h>

// #define PIPE_IN "fss_in"
// #define PIPE_OUT "fss_out"

// char *logfile = NULL;

// void log_to_console_file(const char *format, ...) {
//     FILE *fp = fopen(logfile, "a");
//     if (!fp) return;

//     time_t now = time(NULL);
//     struct tm *t = localtime(&now);
//     char timestamp[32];
//     strftime(timestamp, sizeof(timestamp), "[%Y-%m-%d %H:%M:%S]", t);
//     fprintf(fp, "%s ", timestamp);

//     va_list args;
//     va_start(args, format);
//     vfprintf(fp, format, args);
//     va_end(args);

//     fprintf(fp, "\n");
//     fclose(fp);
// }

// int main(int argc, char *argv[]) {
//     if (argc != 3 || strcmp(argv[1], "-l") != 0) {
//         fprintf(stderr, "Usage: %s -l <console-logfile>\n", argv[0]);
//         exit(1);
//     }

//     logfile = argv[2];

//     // int fd_in = open(PIPE_IN, O_WRONLY);
//     int fd_in;
// while ((fd_in = open(PIPE_IN, O_WRONLY | O_NONBLOCK)) == -1) {
//     if (errno == ENXIO || errno == ENOENT) {
//         printf("Waiting for fss_manager to open '%s'...\n", PIPE_IN);
//         sleep(1);
//     } else {
//         perror("open fss_in");
//         exit(1);
//     }
// }

//     if (fd_in < 0) {
//         perror("open fss_in");
//         exit(1);
//     }

//     int fd_out = open(PIPE_OUT, O_RDONLY | O_NONBLOCK);
//     if (fd_out < 0) {
//         perror("open fss_out");
//         close(fd_in);
//         exit(1);
//     }

//     char line[1024];
//     while (1) {
//         printf("> ");
//         fflush(stdout);

//         if (!fgets(line, sizeof(line), stdin))
//             break;

//         line[strcspn(line, "\n")] = '\0'; // remove newline

//         if (strlen(line) == 0)
//             continue;

//         log_to_console_file("Command %s", line);

//         write(fd_in, line, strlen(line));
//         write(fd_in, "\n", 1);

//         // Read response(s)
//         char response[2048];
//         ssize_t bytes = read(fd_out, response, sizeof(response) - 1);
//         if (bytes > 0) {
//             response[bytes] = '\0';
//             printf("%s", response);
//             log_to_console_file("%s", response);
//         }

//         if (strncmp(line, "shutdown", 8) == 0)
//             break;
//     }

//     close(fd_in);
//     close(fd_out);
//     return 0;
// }



// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <stdarg.h>
// #include <unistd.h>
// #include <fcntl.h>
// #include <limits.h>
// #include <errno.h>
// #include <time.h>

// #define PIPE_IN "fss_in"
// #define PIPE_OUT "fss_out"

// char *logfile = NULL;

// void log_to_console_file(const char *format, ...) {
//     FILE *fp = fopen(logfile, "a");
//     if (!fp) return;

//     time_t now = time(NULL);
//     struct tm *t = localtime(&now);
//     char timestamp[32];
//     strftime(timestamp, sizeof(timestamp), "[%Y-%m-%d %H:%M:%S]", t);
//     fprintf(fp, "%s ", timestamp);

//     va_list args;
//     va_start(args, format);
//     vfprintf(fp, format, args);
//     va_end(args);

//     fprintf(fp, "\n");
//     fclose(fp);
// }

// int main(int argc, char *argv[]) {
//     if (argc != 3 || strcmp(argv[1], "-l") != 0) {
//         fprintf(stderr, "Usage: %s -l <console-logfile>\n", argv[0]);
//         exit(1);
//     }

//     logfile = argv[2];

//     // int fd_in = open(PIPE_IN, O_WRONLY);
//     int fd_in;
// while ((fd_in = open(PIPE_IN, O_WRONLY | O_NONBLOCK)) == -1) {
//     if (errno == ENXIO || errno == ENOENT) {
//         printf("Waiting for fss_manager to open '%s'...\n", PIPE_IN);
//         sleep(1);
//     } else {
//         perror("open fss_in");
//         exit(1);
//     }
// }

//     if (fd_in < 0) {
//         perror("open fss_in");
//         exit(1);
//     }

//     int fd_out = open(PIPE_OUT, O_RDONLY | O_NONBLOCK);
//     if (fd_out < 0) {
//         perror("open fss_out");
//         close(fd_in);
//         exit(1);
//     }

//     char line[1024];
//     while (1) {
//         printf("> ");
//         fflush(stdout);

//         if (!fgets(line, sizeof(line), stdin))
//             break;

//         line[strcspn(line, "\n")] = '\0'; // remove newline

//         if (strlen(line) == 0)
//             continue;

//         log_to_console_file("Command %s", line);

//         write(fd_in, line, strlen(line));
//         write(fd_in, "\n", 1);

//         // Read response(s)
//         char response[2048];
//         ssize_t bytes = read(fd_out, response, sizeof(response) - 1);
//         if (bytes > 0) {
//             response[bytes] = '\0';
//             printf("%s", response);
//             log_to_console_file("%s", response);
//         }

//         if (strncmp(line, "shutdown", 8) == 0)
//             break;
//     }

//     close(fd_in);
//     close(fd_out);
//     return 0;
// }



#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <fcntl.h>
#include <limits.h>
#include <errno.h>
#include <time.h>

#define PIPE_IN "fss_in"
#define PIPE_OUT "fss_out"

char *logfile = NULL;

void log_to_console_file(const char *format, ...) {
    FILE *fp = fopen(logfile, "a");
    if (!fp) return;

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "[%Y-%m-%d %H:%M:%S]", t);
    fprintf(fp, "%s ", timestamp);

    va_list args;
    va_start(args, format);
    vfprintf(fp, format, args);
    va_end(args);

    fprintf(fp, "\n");
    fclose(fp);
}

int main(int argc, char *argv[]) {
    if (argc != 3 || strcmp(argv[1], "-l") != 0) {
        fprintf(stderr, "Usage: %s -l <console-logfile>\n", argv[0]);
        exit(1);
    }

    logfile = argv[2];

    int fd_in;
    while ((fd_in = open(PIPE_IN, O_WRONLY | O_NONBLOCK)) == -1) {
        if (errno == ENXIO || errno == ENOENT) {
            printf("Waiting for fss_manager to open '%s'...\n", PIPE_IN);
            sleep(1);
        } else {
            perror("open fss_in");
            exit(1);
        }
    }

    int fd_out = open(PIPE_OUT, O_RDONLY | O_NONBLOCK);
    if (fd_out < 0) {
        perror("open fss_out");
        close(fd_in);
        exit(1);
    }

    char line[1024];
    while (1) {
        printf("> ");
        fflush(stdout);

        if (!fgets(line, sizeof(line), stdin))
            break;

        line[strcspn(line, "\n")] = '\0'; // remove newline

        if (strlen(line) == 0)
            continue;

        log_to_console_file("Command %s", line);

        write(fd_in, line, strlen(line));
        write(fd_in, "\n", 1);

        // Read all available response(s)
        while (1) {
            char response[2048];
            ssize_t bytes = read(fd_out, response, sizeof(response) - 1);

            if (bytes <= 0)
                break;

            response[bytes] = '\0';
            printf("%s", response);
            log_to_console_file("%s", response);
        }

        if (strncmp(line, "shutdown", 8) == 0)
            break;
    }

    close(fd_in);
    close(fd_out);
    return 0;
}
