#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <poll.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <limits.h>
#include <time.h>
#include <stdbool.h>
#include <sys/inotify.h>

#include "sync_store.h"
#include "logger.h"
#include "list.h"
#include "queue.h"

#define PIPE_IN "fss_in"
#define PIPE_OUT "fss_out"
#define MAX_WORKERS_DEFAULT 5
#define MAX_WORKERS 128

typedef struct {
    pid_t pid;
    int pipe_fd;                     // για EXEC_REPORT
    char source[PATH_MAX];
    char target[PATH_MAX];
} WorkerInfo;

typedef struct {
    char source[PATH_MAX];
    char target[PATH_MAX];
    char filename[PATH_MAX];
    char operation[32];
} Job;

int inotify_fd;
Queue pending_jobs;
WorkerInfo workers[MAX_WORKERS];
int worker_count = 0;

SyncStore *store = NULL;
char *logfile = NULL;
int worker_limit = MAX_WORKERS_DEFAULT;
int active_workers = 0;
int fd_in, fd_out;


char* timestamp() {                 // βοηθητική συνάρτηση για καταγραφή της ώρας
    
    static char buffer[32];
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", t);
    return buffer;
}

void cleanup_pipes() {              // βοηθητική συνάρτηση για διαγραφή των pipes σε περίπτωση που υπήρχαν και δημιουργία ξανά
    
    unlink(PIPE_IN);
    unlink(PIPE_OUT);
    mkfifo(PIPE_IN, 0666);
    mkfifo(PIPE_OUT, 0666);
}

void launch_worker(const char *source, const char *target, const char *filename, const char *operation) {

    if (active_workers >= worker_limit) {
        Job *job = malloc(sizeof(Job));
        strncpy(job->source, source, PATH_MAX);
        strncpy(job->target, target, PATH_MAX);
        strncpy(job->filename, filename, PATH_MAX);
        strncpy(job->operation, operation, sizeof(job->operation));
        queue_insert_back(pending_jobs, job);

        log_to_filef(logfile, "[%s] Worker limit reached (%d). Queued job: %s -> %s [%s %s]",
                     timestamp(), worker_limit, source, target, filename, operation);
        return;
    }

    int pipefd[2];
    if (pipe(pipefd) == -1) {
        perror("pipe");
        return;
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return;
    }

    if (pid == 0) {         // worker είναι παιδί
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[0]);
        execl("bin/worker", "worker", source, target, filename, operation, NULL);
        perror("exec failed");
        exit(1);
    } 
    else {                  // manager είναι πατ΄έρας
        close(pipefd[1]);
        active_workers++;

        workers[worker_count].pid = pid;
        workers[worker_count].pipe_fd = pipefd[0];
        strncpy(workers[worker_count].source, source, PATH_MAX);
        strncpy(workers[worker_count].target, target, PATH_MAX);
        worker_count++;
    }
}


void sigchld_handler(int sig) {

    (void)sig;
    int status;
    pid_t pid;

    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        active_workers--;

        for (int i = 0; i < worker_count; i++) {
            if (workers[i].pid == pid) {
                char buffer[1024];
                ssize_t bytes = read(workers[i].pipe_fd, buffer, sizeof(buffer) - 1);
                if (bytes > 0) {
                    buffer[bytes] = '\0';

                    char command[64], source[PATH_MAX], target[PATH_MAX], operation[64], result[64], details[256];
                    int rpid;
                    int fields = sscanf(buffer, "%s %s %s %d %s %s %[^\n]", command, source, target, &rpid, operation, result, details);

                    if (fields >= 6 && strcmp(command, "EXEC_REPORT") == 0) {
                        SyncInfo *info = find_by_source(store, source);
                        if (info) {
                            info->last_sync_time = time(NULL);
                            if (strcmp(result, "ERROR") == 0)
                                info->error_count++;
                        }

                        log_to_filef(logfile, "[%s] EXEC_REPORT %s -> %s (pid:%d op:%s result:%s) %s", timestamp(), source, target, rpid, operation, result, details);
                    }
                }

                close(workers[i].pipe_fd);
                break;
            }
        }

        if (queue_size(pending_jobs) > 0) {
            Job *job = queue_front(pending_jobs);
            queue_remove_front(pending_jobs);
            launch_worker(job->source, job->target, job->filename, job->operation);
            free(job);
        }
    }
}


void parse_config(const char *filename) {

    FILE *fp = fopen(filename, "r");
    if (!fp) {
        perror("Failed to open config file");
        exit(1);
    }

    char source[PATH_MAX], target[PATH_MAX];
    while (fscanf(fp, "%s %s", source, target) == 2) {
        if (add_to_store(store, source, target)) {
            log_to_filef(logfile, "Added directory: %s -> %s", source, target);
            log_to_filef(logfile, "Monitoring started for %s", source);
            launch_worker(source, target, "ALL", "FULL");

            int wd = inotify_add_watch(inotify_fd, source, IN_MODIFY | IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO);
            if (wd < 0)
                perror("inotify_add_watch");
            else {
                SyncInfo *info = find_by_source(store, source);
                if (info) info->watch_descriptor = wd;
            }
        }
    }

    fclose(fp);
}


int command_loop_step() {

    char buffer[1024];
    ssize_t bytes = read(fd_in, buffer, sizeof(buffer) - 1);
    if (bytes <= 0) return 0;

    buffer[bytes] = '\0';
    char *command = strtok(buffer, " \n");

    if (!command) return 0;

    if (strcmp(command, "add") == 0) {
        char *source = strtok(NULL, " \n");
        char *target = strtok(NULL, " \n");
        if (source && target) {
            if (add_to_store(store, source, target)) {
                log_to_filef(logfile, "Added directory: %s -> %s", source, target);
                log_to_filef(logfile, "Monitoring started for %s", source);
                launch_worker(source, target, "ALL", "FULL");

                int wd = inotify_add_watch(inotify_fd, source, IN_MODIFY | IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO);
                if (wd >= 0) {
                    SyncInfo *info = find_by_source(store, source);
                    if (info) info->watch_descriptor = wd;
                }

                dprintf(fd_out, "[%s] Added directory: %s -> %s\n", timestamp(), source, target);
            } 
            else {
                dprintf(fd_out, "[%s] Already in queue: %s\n", timestamp(), source);
            }
        }

    } 
    else if (strcmp(command, "cancel") == 0) {
        char *source = strtok(NULL, " \n");
        if (source && cancel_source(store, source)) {
            log_to_filef(logfile, "Monitoring stopped for %s", source);
            dprintf(fd_out, "[%s] Monitoring stopped for %s\n", timestamp(), source);
        } 
        else {
            dprintf(fd_out, "[%s] Directory not monitored: %s\n", timestamp(), source);
        }

    } 
    else if (strcmp(command, "sync") == 0) {
        char *source = strtok(NULL, " \n");
        SyncInfo *info = find_by_source(store, source);
        if (info && info->active) {
            launch_worker(info->source, info->target, "ALL", "FULL");
            log_to_filef(logfile, "Syncing directory: %s -> %s", info->source, info->target);
            dprintf(fd_out, "[%s] Syncing directory: %s -> %s\n", timestamp(), info->source, info->target);
        } 
        else {
            dprintf(fd_out, "[%s] Directory not monitored: %s\n", timestamp(), source);
        }
        
    } 
    else if (strcmp(command, "status") == 0) {
        char *source = strtok(NULL, " \n");
        SyncInfo *info = find_by_source(store, source);
        if (info && info->active) {
            log_to_filef(logfile, "Status requested for %s -> %s [Last Sync: %ld] [Errors: %d]", info->source, info->target, info->last_sync_time, info->error_count);
            dprintf(fd_out,
                "[%s] Status requested for %s\nDirectory: %s\nTarget: %s\nLast Sync: %ld\nErrors: %d\nStatus: Active\n",
                timestamp(), source, info->source, info->target, info->last_sync_time, info->error_count);
                // log_to_filef(logfile,
                //     "Status requested for %s -> %s [Last Sync: %ld] [Errors: %d]",
                //     info->source, info->target, info->last_sync_time, info->error_count);
        } 
        else {
            // dprintf(fd_out, "[%s] Directory not monitored: %s\n", timestamp(), source);
            dprintf(fd_out, "[%s] Directory not monitored: %s\n", timestamp(), source);
            log_to_filef(logfile, "Directory not monitored: %s", source);

        }
    
    } 
    else if (strcmp(command, "shutdown") == 0) {
        log_to_filef(logfile, "Shutting down manager...");
        dprintf(fd_out, "[%s] Shutting down manager...\n", timestamp());

        log_to_filef(logfile, "Waiting for all active workers to finish.");
        dprintf(fd_out, "[%s] Waiting for all active workers to finish.\n", timestamp());

        while (active_workers > 0)
            pause();

        if (queue_size(pending_jobs) > 0) {
            log_to_filef(logfile, "Processing remaining queued tasks.");
            dprintf(fd_out, "[%s] Processing remaining queued tasks.\n", timestamp());
        }

        while (queue_size(pending_jobs) > 0) {
            Job *job = queue_front(pending_jobs);
            queue_remove_front(pending_jobs);
            launch_worker(job->source, job->target, job->filename, job->operation);
            free(job);
            while (active_workers > 0)
                pause();
        }

        log_to_file(logfile, "Manager shutdown complete.");
        dprintf(fd_out, "[%s] Manager shutdown complete.\n", timestamp());
        return 1;
    }


return 0;
}


int main(int argc, char *argv[]) {
    char *config_file = NULL;

    // ----------- Parse arguments -----------
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-l") && i + 1 < argc)
            logfile = argv[++i];
        else if (!strcmp(argv[i], "-c") && i + 1 < argc)
            config_file = argv[++i];
        else if (!strcmp(argv[i], "-n") && i + 1 < argc)
            worker_limit = atoi(argv[++i]);
    }

    if (!logfile || !config_file) {
        fprintf(stderr, "Usage: %s -l <logfile> -c <config_file> [-n <worker_limit>]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    signal(SIGCHLD, sigchld_handler);                       // Διαχείριση σήματος

    cleanup_pipes();                                        // Δημιουργία και άνοιγμα των pipes
    fd_in = open(PIPE_IN, O_RDONLY | O_NONBLOCK);
    fd_out = open(PIPE_OUT, O_WRONLY | O_NONBLOCK);

    store = init_store();                                   // Αρχικοποίηση ουράς
    pending_jobs = queue_create(free);

    inotify_fd = inotify_init1(IN_NONBLOCK);
    if (inotify_fd < 0) {
        perror("inotify_init1");
        exit(EXIT_FAILURE);
    }

    // ----------- Parse config file & start watching dirs -----------
    parse_config(config_file);

    // ----------- Poll loop -----------
    struct pollfd fds[2];
    fds[0].fd = fd_in;
    fds[0].events = POLLIN;
    fds[1].fd = inotify_fd;
    fds[1].events = POLLIN;

    while (1) {
        int ret = poll(fds, 2, -1);
        if (ret < 0) {
            if (errno == EINTR) continue;
            perror("poll");
            break;
        }

        if (fds[0].revents & POLLIN) {
            if (command_loop_step() == 1)
                break;
        }
        

        // 🔁 inotify event
        if (fds[1].revents & POLLIN) {
            char buffer[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
            ssize_t len = read(inotify_fd, buffer, sizeof(buffer));
            if (len <= 0) continue;

            for (char *ptr = buffer; ptr < buffer + len;) {
                struct inotify_event *ev = (struct inotify_event *)ptr;

                for (ListNode node = list_first(store->list); node; node = list_next(store->list, node)) {
                    SyncInfo *info = list_node_value(store->list, node);
                    if (info->watch_descriptor == ev->wd && ev->len > 0) {
                        log_to_filef(logfile, "Detected change in %s: %s", info->source, ev->name);
                        launch_worker(info->source, info->target, ev->name, "PARTIAL");
                        break;
                    }
                }

                ptr += sizeof(struct inotify_event) + ev->len;
            }
        }
    }

    close(fd_in);                               // Κλείσιμο pipes και ουράς
    close(fd_out);
    queue_destroy(pending_jobs);
    free_store(store);
    return 0;
}