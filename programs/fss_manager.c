// // #include <stdio.h>
// // #include <stdlib.h>
// // #include <string.h>
// // #include <fcntl.h>
// // #include <errno.h>
// // #include <unistd.h>
// // #include <dirent.h>
// // #include <sys/stat.h>
// // #include <sys/types.h>
// // #include <limits.h>
// // #include <time.h>


// // #define WORKER_LIMIT 5

// // int main(int argc, char* argv[]){
// //     if (argc != 4){

// //     }
// //     pid_t pid;
// //     mkfifo("fss_in", 0666);
// //     mkfifo("fss_out", 0666);

// //     if (mkfifo("fss_in", 0666) < 0 && errno != EEXIST)
// //         perror("cant create named pipe fss_in"); 

// //     if (mkfifo("fss_out", 0666) < 0 && errno != EEXIST)
// //         perror("cant create named pipe fss_out"); 

// //     open("fss_in", O_RDONLY);
// //     open("fss_out", O_WRONLY);

// // }




// // #include <stdio.h>
// // #include <stdlib.h>
// // #include <string.h>
// // #include <unistd.h>
// // #include <fcntl.h>
// // #include <errno.h>
// // #include <signal.h>
// // #include <sys/wait.h>
// // #include <sys/stat.h>
// // #include <limits.h>
// // #include "sync_store.h"
// // #include "logger.h"

// // #define PIPE_IN "fss_in"
// // #define PIPE_OUT "fss_out"
// // #define MAX_WORKERS_DEFAULT 5

// // SyncStore *store = NULL;
// // char *logfile = NULL;
// // int worker_limit = MAX_WORKERS_DEFAULT;
// // int active_workers = 0;

// // void sigchld_handler(int sig) {
// //     (void)sig;
// //     int status;
// //     pid_t pid;

// //     while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
// //         // worker τελείωσε
// //         active_workers--;
// //         // TODO: διάβασε από pipe, ενημέρωσε sync_store, log
// //     }
// // }

// // void cleanup_pipes() {
// //     unlink(PIPE_IN);
// //     unlink(PIPE_OUT);
// //     mkfifo(PIPE_IN, 0666);
// //     mkfifo(PIPE_OUT, 0666);
// // }

// // void parse_config(const char *filename) {
// //     FILE *fp = fopen(filename, "r");
// //     if (!fp) {
// //         perror("Failed to open config file");
// //         exit(1);
// //     }

// //     char src[PATH_MAX], tgt[PATH_MAX];
// //     while (fscanf(fp, "%s %s", src, tgt) == 2) {
// //         add_to_store(store, src, tgt);
// //     }
// //     for (SyncInfo *s = store->head; s; s = s->next) {
// //         log_to_filef(logfile, "Added directory: %s -> %s", s->source, s->target);
// //         log_to_filef(logfile, "Monitoring started for %s", s->source);
    
// //         printf("[manager] Monitoring started for %s\n", s->source);  // προσωρινό για debug
    
// //         launch_worker(s->source, s->target, "ALL", "FULL");
// //     }
    

// //     fclose(fp);
// // }

// // void launch_worker(const char *src, const char *tgt, const char *filename, const char *operation) {
// //     if (active_workers >= worker_limit) {
// //         // TODO: queue job
// //         return;
// //     }

// //     int pipefd[2];
// //     pipe(pipefd);
// //     pid_t pid = fork();

// //     if (pid == 0) {
// //         dup2(pipefd[1], STDOUT_FILENO);
// //         close(pipefd[0]);
// //         execl("./worker", "./worker", src, tgt, filename, operation, NULL);
// //         perror("exec failed");
// //         exit(1);
// //     } else {
// //         close(pipefd[1]);
// //         active_workers++;
// //         // TODO: save pid, src/tgt info για αργότερα processing
// //     }
// // }

// // int main(int argc, char *argv[]) {
// //     char *config_file = NULL;

// //     // parsing args
// //     for (int i = 1; i < argc; i++) {
// //         if (!strcmp(argv[i], "-l") && i+1 < argc)
// //             logfile = argv[++i];
// //         else if (!strcmp(argv[i], "-c") && i+1 < argc)
// //             config_file = argv[++i];
// //         else if (!strcmp(argv[i], "-n") && i+1 < argc)
// //             worker_limit = atoi(argv[++i]);
// //     }

// //     if (!logfile || !config_file) {
// //         fprintf(stderr, "Usage: %s -l <logfile> -c <config_file> [-n <worker_limit>]\n", argv[0]);
// //         exit(1);
// //     }

// //     signal(SIGCHLD, sigchld_handler);
// //     cleanup_pipes();

// //     store = init_store();
// //     parse_config(config_file);

// //     // FULL SYNC αρχικών dirs
// //     for (SyncInfo *s = store->head; s; s = s->next) {
// //         log_to_file(logfile, "Added directory: %s -> %s\n", s->source, s->target);
// //         // log_to_file(logfile, "Monitoring started for %s\n", s->source);
// //         log_to_filef(logfile, "Monitoring started for %s", s->source);

// //         launch_worker(s->source, s->target, "ALL", "FULL");
// //     }

// //     // TODO: inotify, pipes, command loop

// //     pause(); // προσωρινά
// //     return 0;
// // }





// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <fcntl.h>
// #include <errno.h>
// #include <signal.h>
// #include <sys/wait.h>
// #include <sys/stat.h>
// #include <limits.h>
// #include <time.h>

// #include "../include/sync_store.h"
// #include "../include/logger.h"

// #define PIPE_IN "fss_in"
// #define PIPE_OUT "fss_out"
// #define MAX_WORKERS_DEFAULT 5

// SyncStore *store = NULL;
// char *logfile = NULL;
// int worker_limit = MAX_WORKERS_DEFAULT;
// int active_workers = 0;
// int fd_in, fd_out;

// void cleanup_pipes() {
//     unlink(PIPE_IN);
//     unlink(PIPE_OUT);
//     mkfifo(PIPE_IN, 0666);
//     mkfifo(PIPE_OUT, 0666);
// }

// void sigchld_handler(int sig) {
//     (void)sig;
//     int status;
//     pid_t pid;
//     while ((pid = waitpid(-1, &status, WNOHANG)) > 0)
//         active_workers--;
// }

// void launch_worker(const char *src, const char *tgt, const char *filename, const char *operation) {
//     if (active_workers >= worker_limit) {
//         // Θα υλοποιηθεί queue αργότερα
//         return;
//     }

//     int pipefd[2];
//     pipe(pipefd);
//     pid_t pid = fork();

//     if (pid == 0) {
//         dup2(pipefd[1], STDOUT_FILENO);
//         close(pipefd[0]);
//         execl("bin/worker", "worker", src, tgt, filename, operation, NULL);
//         perror("exec failed");
//         exit(1);
//     } else {
//         close(pipefd[1]);
//         active_workers++;
//         // TODO: διάβασε exec_report από pipefd[0]
//     }
// }

// void parse_config(const char *filename) {
//     FILE *fp = fopen(filename, "r");
//     if (!fp) {
//         perror("Failed to open config file");
//         exit(1);
//     }

//     char src[PATH_MAX], tgt[PATH_MAX];
//     while (fscanf(fp, "%s %s", src, tgt) == 2) {
//         if (add_to_store(store, src, tgt)) {
//             log_to_filef(logfile, "Added directory: %s -> %s", src, tgt);
//             log_to_filef(logfile, "Monitoring started for %s", src);
//             launch_worker(src, tgt, "ALL", "FULL");
//         }
//     }
//     fclose(fp);
// }

// char* timestamp_now() {
//     static char buf[32];
//     time_t now = time(NULL);
//     struct tm *t = localtime(&now);
//     strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", t);
//     return buf;
// }

// void send_response(const char *msg) {
//     dprintf(fd_out, "%s\n", msg);
// }

// void command_loop() {
//     char buffer[1024];
//     while (1) {
//         ssize_t bytes = read(fd_in, buffer, sizeof(buffer) - 1);
//         // if (bytes <= 0) continue;
//         if (bytes <= 0) {
//             usleep(50000); // 50ms
//             continue;
//         }

//         buffer[bytes] = '\0';
//         char *cmd = strtok(buffer, " \n");

//         if (!cmd) continue;

//         if (strcmp(cmd, "add") == 0) {
//             char *src = strtok(NULL, " \n");
//             char *tgt = strtok(NULL, " \n");
//             if (src && tgt) {
//                 if (add_to_store(store, src, tgt)) {
//                     log_to_filef(logfile, "Added directory: %s -> %s", src, tgt);
//                     log_to_filef(logfile, "Monitoring started for %s", src);
//                     launch_worker(src, tgt, "ALL", "FULL");
//                     dprintf(fd_out, "[%s] Added directory: %s -> %s\n", timestamp_now(), src, tgt);
//                     dprintf(fd_out, "[%s] Monitoring started for %s\n", timestamp_now(), src);
//                 } else {
//                     dprintf(fd_out, "[%s] Already in queue: %s\n", timestamp_now(), src);
//                 }
//             }
//         } else if (strcmp(cmd, "cancel") == 0) {
//             char *src = strtok(NULL, " \n");
//             if (src) {
//                 if (cancel_source(store, src)) {
//                     log_to_filef(logfile, "Monitoring stopped for %s", src);
//                     dprintf(fd_out, "[%s] Monitoring stopped for %s\n", timestamp_now(), src);
//                 } else {
//                     dprintf(fd_out, "[%s] Directory not monitored: %s\n", timestamp_now(), src);
//                 }
//             }
//         } else if (strcmp(cmd, "status") == 0) {
//             char *src = strtok(NULL, " \n");
//             SyncInfo *info = find_by_source(store, src);
//             if (info && info->active) {
//                 dprintf(fd_out,
//                     "[%s] Status requested for %s\nDirectory: %s\nTarget: %s\nLast Sync: %ld\nErrors: %d\nStatus: Active\n",
//                     timestamp_now(), src, info->source, info->target,
//                     info->last_sync_time, info->error_count);
//             } else {
//                 dprintf(fd_out, "[%s] Directory not monitored: %s\n", timestamp_now(), src);
//             }
//         } else if (strcmp(cmd, "sync") == 0) {
//             char *src = strtok(NULL, " \n");
//             SyncInfo *info = find_by_source(store, src);
//             if (info && info->active) {
//                 launch_worker(info->source, info->target, "ALL", "FULL");
//                 log_to_filef(logfile, "Syncing directory: %s -> %s", info->source, info->target);
//                 dprintf(fd_out, "[%s] Syncing directory: %s -> %s\n", timestamp_now(), info->source, info->target);
//             } else {
//                 dprintf(fd_out, "[%s] Directory not monitored: %s\n", timestamp_now(), src);
//             }
//         } else if (strcmp(cmd, "shutdown") == 0) {
//             dprintf(fd_out, "[%s] Shutting down manager...\n", timestamp_now());
//             dprintf(fd_out, "[%s] Waiting for all active workers to finish.\n", timestamp_now());
//             while (active_workers > 0) pause();
//             dprintf(fd_out, "[%s] Manager shutdown complete.\n", timestamp_now());
//             log_to_file(logfile, "Manager shutdown complete.");
//             break;
//         }
//     }
// }


// int main(int argc, char *argv[]) {
//     char *config_file = NULL;

//     for (int i = 1; i < argc; i++) {
//         if (!strcmp(argv[i], "-l") && i+1 < argc)
//             logfile = argv[++i];
//         else if (!strcmp(argv[i], "-c") && i+1 < argc)
//             config_file = argv[++i];
//         else if (!strcmp(argv[i], "-n") && i+1 < argc)
//             worker_limit = atoi(argv[++i]);
//     }

//     if (!logfile || !config_file) {
//         fprintf(stderr, "Usage: %s -l <logfile> -c <config_file> [-n <worker_limit>]\n", argv[0]);
//         exit(1);
//     }

//     signal(SIGCHLD, sigchld_handler);
//     cleanup_pipes();

//     mkfifo("fss_in", 0666);
//     mkfifo("fss_out", 0666);

//     fd_in = open(PIPE_IN, O_RDONLY | O_NONBLOCK);
//     fd_out = open(PIPE_OUT, O_WRONLY | O_NONBLOCK);

//     store = init_store();
//     parse_config(config_file);

//     // Open dummy write to prevent blocking open on fss_in from console
// int dummy_fd = open(PIPE_IN, O_WRONLY | O_NONBLOCK);
// if (dummy_fd < 0) {
//     perror("dummy write open failed (not critical)");
// }

//     command_loop();
//     if (dummy_fd >= 0) close(dummy_fd);


//     close(fd_in);
//     close(fd_out);
//     free_store(store);
//     return 0;
// }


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


// #define WORKER_LIMIT 5

// int main(int argc, char* argv[]){
//     if (argc != 4){

//     }
//     pid_t pid;
//     mkfifo("fss_in", 0666);
//     mkfifo("fss_out", 0666);

//     if (mkfifo("fss_in", 0666) < 0 && errno != EEXIST)
//         perror("cant create named pipe fss_in"); 

//     if (mkfifo("fss_out", 0666) < 0 && errno != EEXIST)
//         perror("cant create named pipe fss_out"); 

//     open("fss_in", O_RDONLY);
//     open("fss_out", O_WRONLY);

// }




// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <fcntl.h>
// #include <errno.h>
// #include <signal.h>
// #include <sys/wait.h>
// #include <sys/stat.h>
// #include <limits.h>
// #include "sync_store.h"
// #include "logger.h"

// #define PIPE_IN "fss_in"
// #define PIPE_OUT "fss_out"
// #define MAX_WORKERS_DEFAULT 5

// SyncStore *store = NULL;
// char *logfile = NULL;
// int worker_limit = MAX_WORKERS_DEFAULT;
// int active_workers = 0;

// void sigchld_handler(int sig) {
//     (void)sig;
//     int status;
//     pid_t pid;

//     while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
//         // worker τελείωσε
//         active_workers--;
//         // TODO: διάβασε από pipe, ενημέρωσε sync_store, log
//     }
// }

// void cleanup_pipes() {
//     unlink(PIPE_IN);
//     unlink(PIPE_OUT);
//     mkfifo(PIPE_IN, 0666);
//     mkfifo(PIPE_OUT, 0666);
// }

// void parse_config(const char *filename) {
//     FILE *fp = fopen(filename, "r");
//     if (!fp) {
//         perror("Failed to open config file");
//         exit(1);
//     }

//     char src[PATH_MAX], tgt[PATH_MAX];
//     while (fscanf(fp, "%s %s", src, tgt) == 2) {
//         add_to_store(store, src, tgt);
//     }
//     for (SyncInfo *s = store->head; s; s = s->next) {
//         log_to_filef(logfile, "Added directory: %s -> %s", s->source, s->target);
//         log_to_filef(logfile, "Monitoring started for %s", s->source);
    
//         printf("[manager] Monitoring started for %s\n", s->source);  // προσωρινό για debug
    
//         launch_worker(s->source, s->target, "ALL", "FULL");
//     }
    

//     fclose(fp);
// }

// void launch_worker(const char *src, const char *tgt, const char *filename, const char *operation) {
//     if (active_workers >= worker_limit) {
//         // TODO: queue job
//         return;
//     }

//     int pipefd[2];
//     pipe(pipefd);
//     pid_t pid = fork();

//     if (pid == 0) {
//         dup2(pipefd[1], STDOUT_FILENO);
//         close(pipefd[0]);
//         execl("./worker", "./worker", src, tgt, filename, operation, NULL);
//         perror("exec failed");
//         exit(1);
//     } else {
//         close(pipefd[1]);
//         active_workers++;
//         // TODO: save pid, src/tgt info για αργότερα processing
//     }
// }

// int main(int argc, char *argv[]) {
//     char *config_file = NULL;

//     // parsing args
//     for (int i = 1; i < argc; i++) {
//         if (!strcmp(argv[i], "-l") && i+1 < argc)
//             logfile = argv[++i];
//         else if (!strcmp(argv[i], "-c") && i+1 < argc)
//             config_file = argv[++i];
//         else if (!strcmp(argv[i], "-n") && i+1 < argc)
//             worker_limit = atoi(argv[++i]);
//     }

//     if (!logfile || !config_file) {
//         fprintf(stderr, "Usage: %s -l <logfile> -c <config_file> [-n <worker_limit>]\n", argv[0]);
//         exit(1);
//     }

//     signal(SIGCHLD, sigchld_handler);
//     cleanup_pipes();

//     store = init_store();
//     parse_config(config_file);

//     // FULL SYNC αρχικών dirs
//     for (SyncInfo *s = store->head; s; s = s->next) {
//         log_to_file(logfile, "Added directory: %s -> %s\n", s->source, s->target);
//         // log_to_file(logfile, "Monitoring started for %s\n", s->source);
//         log_to_filef(logfile, "Monitoring started for %s", s->source);

//         launch_worker(s->source, s->target, "ALL", "FULL");
//     }

//     // TODO: inotify, pipes, command loop

//     pause(); // προσωρινά
//     return 0;
// }




// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <fcntl.h>
// #include <errno.h>
// #include <signal.h>
// #include <sys/wait.h>
// #include <sys/stat.h>
// #include <limits.h>
// #include <time.h>
// #include <sys/inotify.h>
// #include <poll.h>


// #include "../include/sync_store.h"
// #include "../include/logger.h"
// #include "../include/queue.h"
// #include "../include/list.h"

// #define PIPE_IN "fss_in"
// #define PIPE_OUT "fss_out"
// #define MAX_WORKERS_DEFAULT 5

// int inotify_fd;
// Queue pending_jobs;


// typedef struct {
//     pid_t pid;
//     int pipe_fd;          // το pipe από όπου διαβάζουμε EXEC_REPORT
//     char source[PATH_MAX];
//     char target[PATH_MAX];
// } WorkerInfo;


// typedef struct {
//     char src[PATH_MAX];
//     char tgt[PATH_MAX];
//     char filename[PATH_MAX];
//     char operation[32];
// } Job;



// #define MAX_WORKERS 128
// WorkerInfo workers[MAX_WORKERS];
// int worker_count = 0;


// SyncStore *store = NULL;
// char *logfile = NULL;
// int worker_limit = MAX_WORKERS_DEFAULT;
// int active_workers = 0;
// int fd_in, fd_out;

// void cleanup_pipes() {
//     unlink(PIPE_IN);
//     unlink(PIPE_OUT);
//     mkfifo(PIPE_IN, 0666);
//     mkfifo(PIPE_OUT, 0666);
// }

// char* timestamp_now() {
//     static char buf[32];
//     time_t now = time(NULL);
//     struct tm *t = localtime(&now);
//     strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", t);
//     return buf;
// }

// // void sigchld_handler(int sig) {
// //     (void)sig;
// //     int status;
// //     pid_t pid;
// //     while ((pid = waitpid(-1, &status, WNOHANG)) > 0)
// //         active_workers--;
// // }

// void launch_worker(const char *src, const char *tgt, const char *filename, const char *operation) {
//     // if (active_workers >= worker_limit) return;

//     if (active_workers >= worker_limit) {
//         Job* job = malloc(sizeof(Job));
//         strncpy(job->src, src, PATH_MAX);
//         strncpy(job->tgt, tgt, PATH_MAX);
//         strncpy(job->filename, filename, PATH_MAX);
//         strncpy(job->operation, operation, sizeof(job->operation));
    
//         queue_insert_back(pending_jobs, job);
    
//         log_to_filef(logfile, "Worker limit reached. Queued job: %s -> %s [%s %s]",
//                      src, tgt, filename, operation);
//         return;
//     }
    

//     int pipefd[2];
//     pipe(pipefd);
//     pid_t pid = fork();

//     if (pid == 0) {
//         dup2(pipefd[1], STDOUT_FILENO); // write προς manager
//         close(pipefd[0]);
//         execl("bin/worker", "worker", src, tgt, filename, operation, NULL);
//         perror("exec failed");
//         exit(1);
//     } else {
//         close(pipefd[1]);  // manager διαβάζει από pipefd[0]
//         active_workers++;

//         // Αποθήκευση info
//         workers[worker_count].pid = pid;
//         workers[worker_count].pipe_fd = pipefd[0];
//         strncpy(workers[worker_count].source, src, PATH_MAX);
//         strncpy(workers[worker_count].target, tgt, PATH_MAX);
//         worker_count++;
//     }
// }

// void sigchld_handler(int sig) {
//     (void)sig;
//     int status;
//     pid_t pid;
    

//     while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
//         active_workers--;

//         for (int i = 0; i < worker_count; i++) {
//             if (workers[i].pid == pid) {
//                 char buffer[1024];
//                 ssize_t bytes = read(workers[i].pipe_fd, buffer, sizeof(buffer) - 1);
//                 if (bytes > 0) {
//                     buffer[bytes] = '\0';

//                     // Περιμένουμε: EXEC_REPORT src tgt pid op result details
//                     char cmd[64], src[PATH_MAX], tgt[PATH_MAX], op[64], result[64], details[256];
//                     int rpid;
//                     int fields = sscanf(buffer, "%s %s %s %d %s %s %[^\n]",
//                                         cmd, src, tgt, &rpid, op, result, details);

//                     if (fields >= 6 && strcmp(cmd, "EXEC_REPORT") == 0) {
//                         // Βρίσκουμε το αντίστοιχο SyncInfo και το ενημερώνουμε
//                         SyncInfo *info = find_by_source(store, src);
//                         if (info) {
//                             info->last_sync_time = time(NULL);
//                             if (strcmp(result, "ERROR") == 0)
//                                 info->error_count++;
//                         }

//                         log_to_filef(logfile,
//                             "[%s] EXEC_REPORT %s -> %s (pid:%d op:%s result:%s) %s",
//                             timestamp_now(), src, tgt, rpid, op, result, details);
//                     }
//                 }
//                 close(workers[i].pipe_fd);
//                 break;
//             }
//         }
//         if (queue_size(pending_jobs) > 0) {
//             Job* job = queue_front(pending_jobs);
//             queue_remove_front(pending_jobs);
        
//             launch_worker(job->src, job->tgt, job->filename, job->operation);
//             free(job);
//         }
        
//     }
// }


// // void launch_worker(const char *src, const char *tgt, const char *filename, const char *operation) {
// //     if (active_workers >= worker_limit) {
// //         // Θα υλοποιηθεί queue αργότερα
// //         return;
// //     }

// //     int pipefd[2];
// //     pipe(pipefd);
// //     pid_t pid = fork();

// //     if (pid == 0) {
// //         dup2(pipefd[1], STDOUT_FILENO);
// //         close(pipefd[0]);
// //         execl("bin/worker", "worker", src, tgt, filename, operation, NULL);
// //         perror("exec failed");
// //         exit(1);
// //     } else {
// //         close(pipefd[1]);
// //         active_workers++;
// //         // TODO: διάβασε exec_report από pipefd[0]
// //     }
// // }





// void parse_config(const char *filename) {
//     FILE *fp = fopen(filename, "r");
//     if (!fp) {
//         perror("Failed to open config file");
//         exit(1);
//     }

//     char src[PATH_MAX], tgt[PATH_MAX];
//     while (fscanf(fp, "%s %s", src, tgt) == 2) {
//         if (add_to_store(store, src, tgt)) {
//             log_to_filef(logfile, "Added directory: %s -> %s", src, tgt);
//             log_to_filef(logfile, "Monitoring started for %s", src);
//             launch_worker(src, tgt, "ALL", "FULL");
//         }
//         int wd = inotify_add_watch(inotify_fd, src,
//             IN_MODIFY | IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO);
        
//         if (wd < 0)
//             perror("inotify_add_watch");
//         else {
//             SyncInfo* info = find_by_source(store, src);
//             if (info) info->watch_descriptor = wd;  // 👉 χρειάζεται νέο πεδίο στο struct
//         }
        
//     }
//     fclose(fp);
// }



// void send_response(const char *msg) {
//     dprintf(fd_out, "%s\n", msg);
// }

// void command_loop_step() {
//     char buffer[1024];
//     while (1) {
//         ssize_t bytes = read(fd_in, buffer, sizeof(buffer) - 1);
//         // if (bytes <= 0) continue;
//         if (bytes <= 0) {
//             usleep(50000); // 50ms
//             continue;
//         }

//         buffer[bytes] = '\0';
//         char *cmd = strtok(buffer, " \n");

//         if (!cmd) continue;

//         if (strcmp(cmd, "add") == 0) {
//             char *src = strtok(NULL, " \n");
//             char *tgt = strtok(NULL, " \n");
//             if (src && tgt) {
//                 if (add_to_store(store, src, tgt)) {
//                     log_to_filef(logfile, "Added directory: %s -> %s", src, tgt);
//                     log_to_filef(logfile, "Monitoring started for %s", src);
//                     launch_worker(src, tgt, "ALL", "FULL");
//                     dprintf(fd_out, "[%s] Added directory: %s -> %s\n", timestamp_now(), src, tgt);
//                     dprintf(fd_out, "[%s] Monitoring started for %s\n", timestamp_now(), src);
//                 } else {
//                     dprintf(fd_out, "[%s] Already in queue: %s\n", timestamp_now(), src);
//                 }
//             }
//         } else if (strcmp(cmd, "cancel") == 0) {
//             char *src = strtok(NULL, " \n");
//             if (src) {
//                 if (cancel_source(store, src)) {
//                     log_to_filef(logfile, "Monitoring stopped for %s", src);
//                     dprintf(fd_out, "[%s] Monitoring stopped for %s\n", timestamp_now(), src);
//                 } else {
//                     dprintf(fd_out, "[%s] Directory not monitored: %s\n", timestamp_now(), src);
//                 }
//             }
//         } else if (strcmp(cmd, "status") == 0) {
//             char *src = strtok(NULL, " \n");
//             SyncInfo *info = find_by_source(store, src);
//             if (info && info->active) {

//                 dprintf(fd_out,
//                     "[%s] Status requested for %s\nDirectory: %s\nTarget: %s\nLast Sync: %ld\nErrors: %d\nStatus: Active\n",
//                     timestamp_now(), src, info->source, info->target,
//                     info->last_sync_time, info->error_count);
                
//                 // dprintf(fd_out,
//                 //     "[%s] Status requested for %s\nDirectory: %s\nTarget: %s\nLast Sync: %s\nErrors: %d\nStatus: Active\n",
//                 //     timestamp_now(), src,
//                 //     info->source, info->target,
//                 //     ctime(&(info->last_sync_time)),  // 👈 κάνει format το time_t σε string
//                 //     info->error_count);
                
//                 // dprintf(fd_out,
//                 //     "[%s] Status requested for %s\nDirectory: %s\nTarget: %s\nLast Sync: %ld\nErrors: %d\nStatus: Active\n",
//                 //     timestamp_now(), src, info->source, info->target,
//                 //     info->last_sync_time, info->error_count);
//             } else {
//                 dprintf(fd_out, "[%s] Directory not monitored: %s\n", timestamp_now(), src);
//             }
//         } else if (strcmp(cmd, "sync") == 0) {
//             char *src = strtok(NULL, " \n");
//             SyncInfo *info = find_by_source(store, src);
//             if (info && info->active) {
//                 launch_worker(info->source, info->target, "ALL", "FULL");
//                 log_to_filef(logfile, "Syncing directory: %s -> %s", info->source, info->target);
//                 dprintf(fd_out, "[%s] Syncing directory: %s -> %s\n", timestamp_now(), info->source, info->target);
//             } else {
//                 dprintf(fd_out, "[%s] Directory not monitored: %s\n", timestamp_now(), src);
//             }
//         } else if (strcmp(cmd, "shutdown") == 0) {
//             dprintf(fd_out, "[%s] Shutting down manager...\n", timestamp_now());
//             dprintf(fd_out, "[%s] Waiting for all active workers to finish.\n", timestamp_now());
//             while (active_workers > 0) pause();
//             dprintf(fd_out, "[%s] Manager shutdown complete.\n", timestamp_now());
//             log_to_file(logfile, "Manager shutdown complete.");
//             break;
//         }
//     }
// }


// int main(int argc, char *argv[]) {
//     char *config_file = NULL;
//     inotify_fd = inotify_init1(IN_NONBLOCK);
// if (inotify_fd < 0) {
//     perror("inotify_init1");
//     exit(1);
// }


//     for (int i = 1; i < argc; i++) {
//         if (!strcmp(argv[i], "-l") && i+1 < argc)
//             logfile = argv[++i];
//         else if (!strcmp(argv[i], "-c") && i+1 < argc)
//             config_file = argv[++i];
//         else if (!strcmp(argv[i], "-n") && i+1 < argc)
//             worker_limit = atoi(argv[++i]);
//     }

//     if (!logfile || !config_file) {
//         fprintf(stderr, "Usage: %s -l <logfile> -c <config_file> [-n <worker_limit>]\n", argv[0]);
//         exit(1);
//     }

//     signal(SIGCHLD, sigchld_handler);
//     cleanup_pipes();

//     mkfifo("fss_in", 0666);
//     mkfifo("fss_out", 0666);

//     fd_in = open(PIPE_IN, O_RDONLY | O_NONBLOCK);
//     fd_out = open(PIPE_OUT, O_WRONLY | O_NONBLOCK);

//     store = init_store();
//     pending_jobs = queue_create(NULL);
//     parse_config(config_file);

//     // Open dummy write to prevent blocking open on fss_in from console
// int dummy_fd = open(PIPE_IN, O_WRONLY | O_NONBLOCK);
// if (dummy_fd < 0) {
//     perror("dummy write open failed (not critical)");
// }

//     // command_loop();

// //     struct pollfd fds[2];
// // fds[0].fd = fd_in;
// // fds[0].events = POLLIN;

// // fds[1].fd = inotify_fd;
// // fds[1].events = POLLIN;

// // while (1) {
// //     int poll_count = poll(fds, 2, -1);
// //     if (poll_count < 0) {
// //         if (errno == EINTR) continue;
// //         perror("poll");
// //         break;
// //     }

// //     if (fds[0].revents & POLLIN)
// //         command_loop_step();  // ❗ θα το εξηγήσω παρακάτω

// //     if (fds[1].revents & POLLIN) {
// //         char buffer[4096]
// //             __attribute__((aligned(__alignof__(struct inotify_event))));
// //         ssize_t len = read(inotify_fd, buffer, sizeof(buffer));
// //         if (len < 0) continue;

// //         for (char *ptr = buffer; ptr < buffer + len; ) {
// //             struct inotify_event *event = (struct inotify_event *)ptr;

// //             for (SyncInfo *info = store->head; info; info = info->next) {
// //                 if (info->watch_descriptor == event->wd) {
// //                     if (event->len > 0) {
// //                         log_to_filef(logfile, "Detected change in %s: %s", info->source, event->name);
// //                         launch_worker(info->source, info->target, event->name, "PARTIAL");
// //                     }
// //                     break;
// //                 }
// //             }

// //             ptr += sizeof(struct inotify_event) + event->len;
// //         }
// //     }
// // }

// struct pollfd fds[2];
// fds[0].fd = fd_in;
// fds[0].events = POLLIN;

// fds[1].fd = inotify_fd;
// fds[1].events = POLLIN;

// while (1) {
//     int ret = poll(fds, 2, -1);
//     if (ret < 0) {
//         if (errno == EINTR) continue;
//         perror("poll");
//         break;
//     }

//     if (fds[0].revents & POLLIN) {
//         command_loop_step(); // Μια εντολή από console
//     }

//     if (fds[1].revents & POLLIN) {
//         char buf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
//         ssize_t len = read(inotify_fd, buf, sizeof(buf));
//         if (len <= 0) continue;

//         for (char *ptr = buf; ptr < buf + len;) {
//             struct inotify_event *ev = (struct inotify_event *)ptr;

//             for (ListNode node = list_first(store->list); node; node = list_next(store->list, node)) {
//                 SyncInfo *info = list_node_value(store->list, node);
//                 if (info->watch_descriptor == ev->wd && ev->len > 0) {
//                     log_to_filef(logfile, "Detected change in %s: %s", info->source, ev->name);
//                     launch_worker(info->source, info->target, ev->name, "PARTIAL");
//                     break;
//                 }
//             }

//             ptr += sizeof(struct inotify_event) + ev->len;
//         }
//     }
// }


//     if (dummy_fd >= 0) close(dummy_fd);


//     close(fd_in);
//     close(fd_out);
//     free_store(store);
//     queue_destroy(pending_jobs);
//     return 0;
// }


// fss_manager.c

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
    char src[PATH_MAX];
    char tgt[PATH_MAX];
    char filename[PATH_MAX];
    char operation[32];
} Job;

// Global variables
int inotify_fd;
Queue pending_jobs;
WorkerInfo workers[MAX_WORKERS];
int worker_count = 0;

SyncStore *store = NULL;
char *logfile = NULL;
int worker_limit = MAX_WORKERS_DEFAULT;
int active_workers = 0;
int fd_in, fd_out;


char* timestamp_now() {
    static char buf[32];
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", t);
    return buf;
}

void cleanup_pipes() {
    unlink(PIPE_IN);
    unlink(PIPE_OUT);
    mkfifo(PIPE_IN, 0666);
    mkfifo(PIPE_OUT, 0666);
}

void launch_worker(const char *src, const char *tgt, const char *filename, const char *operation) {
    if (active_workers >= worker_limit) {
        Job *job = malloc(sizeof(Job));
        strncpy(job->src, src, PATH_MAX);
        strncpy(job->tgt, tgt, PATH_MAX);
        strncpy(job->filename, filename, PATH_MAX);
        strncpy(job->operation, operation, sizeof(job->operation));
        queue_insert_back(pending_jobs, job);

        log_to_filef(logfile, "Worker limit reached. Queued job: %s -> %s [%s %s]",
                     src, tgt, filename, operation);
        return;
    }

    int pipefd[2];
    pipe(pipefd);
    pid_t pid = fork();

    if (pid == 0) {
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[0]);
        execl("bin/worker", "worker", src, tgt, filename, operation, NULL);
        perror("exec failed");
        exit(1);
    } else {
        close(pipefd[1]);
        active_workers++;

        workers[worker_count].pid = pid;
        workers[worker_count].pipe_fd = pipefd[0];
        strncpy(workers[worker_count].source, src, PATH_MAX);
        strncpy(workers[worker_count].target, tgt, PATH_MAX);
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
                    char cmd[64], src[PATH_MAX], tgt[PATH_MAX], op[64], result[64], details[256];
                    int rpid;
                    int fields = sscanf(buffer, "%s %s %s %d %s %s %[^\n]",
                        cmd, src, tgt, &rpid, op, result, details);

                    if (fields >= 6 && strcmp(cmd, "EXEC_REPORT") == 0) {
                        SyncInfo *info = find_by_source(store, src);
                        if (info) {
                            info->last_sync_time = time(NULL);
                            if (strcmp(result, "ERROR") == 0)
                                info->error_count++;
                        }

                        log_to_filef(logfile,
                            "[%s] EXEC_REPORT %s -> %s (pid:%d op:%s result:%s) %s",
                            timestamp_now(), src, tgt, rpid, op, result, details);
                    }
                }

                close(workers[i].pipe_fd);
                break;
            }
        }

        if (queue_size(pending_jobs) > 0) {
            Job *job = queue_front(pending_jobs);
            queue_remove_front(pending_jobs);
            launch_worker(job->src, job->tgt, job->filename, job->operation);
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

    char src[PATH_MAX], tgt[PATH_MAX];
    while (fscanf(fp, "%s %s", src, tgt) == 2) {
        if (add_to_store(store, src, tgt)) {
            log_to_filef(logfile, "Added directory: %s -> %s", src, tgt);
            log_to_filef(logfile, "Monitoring started for %s", src);
            launch_worker(src, tgt, "ALL", "FULL");

            int wd = inotify_add_watch(inotify_fd, src,
                IN_MODIFY | IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO);
            if (wd < 0)
                perror("inotify_add_watch");
            else {
                SyncInfo *info = find_by_source(store, src);
                if (info) info->watch_descriptor = wd;
            }
        }
    }

    fclose(fp);
}

void command_loop_step() {
    char buffer[1024];
    ssize_t bytes = read(fd_in, buffer, sizeof(buffer) - 1);
    if (bytes <= 0) return;

    buffer[bytes] = '\0';
    char *cmd = strtok(buffer, " \n");

    if (!cmd) return;

    if (strcmp(cmd, "add") == 0) {
        char *src = strtok(NULL, " \n");
        char *tgt = strtok(NULL, " \n");
        if (src && tgt) {
            if (add_to_store(store, src, tgt)) {
                log_to_filef(logfile, "Added directory: %s -> %s", src, tgt);
                log_to_filef(logfile, "Monitoring started for %s", src);
                launch_worker(src, tgt, "ALL", "FULL");

                int wd = inotify_add_watch(inotify_fd, src,
                    IN_MODIFY | IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO);
                if (wd >= 0) {
                    SyncInfo *info = find_by_source(store, src);
                    if (info) info->watch_descriptor = wd;
                }

                dprintf(fd_out, "[%s] Added directory: %s -> %s\n", timestamp_now(), src, tgt);
            } else {
                dprintf(fd_out, "[%s] Already in queue: %s\n", timestamp_now(), src);
            }
        }
    } else if (strcmp(cmd, "cancel") == 0) {
        char *src = strtok(NULL, " \n");
        if (src && cancel_source(store, src)) {
            log_to_filef(logfile, "Monitoring stopped for %s", src);
            dprintf(fd_out, "[%s] Monitoring stopped for %s\n", timestamp_now(), src);
        } else {
            dprintf(fd_out, "[%s] Directory not monitored: %s\n", timestamp_now(), src);
        }
    } else if (strcmp(cmd, "sync") == 0) {
        char *src = strtok(NULL, " \n");
        SyncInfo *info = find_by_source(store, src);
        if (info && info->active) {
            launch_worker(info->source, info->target, "ALL", "FULL");
            log_to_filef(logfile, "Syncing directory: %s -> %s", info->source, info->target);
            dprintf(fd_out, "[%s] Syncing directory: %s -> %s\n", timestamp_now(), info->source, info->target);
        } else {
            dprintf(fd_out, "[%s] Directory not monitored: %s\n", timestamp_now(), src);
        }
    } else if (strcmp(cmd, "status") == 0) {
        char *src = strtok(NULL, " \n");
        SyncInfo *info = find_by_source(store, src);
        if (info && info->active) {
            dprintf(fd_out,
                "[%s] Status requested for %s\nDirectory: %s\nTarget: %s\nLast Sync: %ld\nErrors: %d\nStatus: Active\n",
                timestamp_now(), src, info->source, info->target,
                info->last_sync_time, info->error_count);
        } else {
            dprintf(fd_out, "[%s] Directory not monitored: %s\n", timestamp_now(), src);
        }
    } else if (strcmp(cmd, "shutdown") == 0) {
        dprintf(fd_out, "[%s] Shutting down manager...\n", timestamp_now());
        dprintf(fd_out, "[%s] Waiting for all active workers to finish.\n", timestamp_now());
        while (active_workers > 0) pause();
        dprintf(fd_out, "[%s] Manager shutdown complete.\n", timestamp_now());
        log_to_file(logfile, "Manager shutdown complete.");
        exit(0);
    }
}


// int main(int argc, char *argv[]) {
//     char *config_file = NULL;

//     for (int i = 1; i < argc; i++) {
//         if (!strcmp(argv[i], "-l") && i+1 < argc)
//             logfile = argv[++i];
//         else if (!strcmp(argv[i], "-c") && i+1 < argc)
//             config_file = argv[++i];
//         else if (!strcmp(argv[i], "-n") && i+1 < argc)
//             worker_limit = atoi(argv[++i]);
//     }

//     if (!logfile || !config_file) {
//         fprintf(stderr, "Usage: %s -l <logfile> -c <config_file> [-n <worker_limit>]\n", argv[0]);
//         exit(1);
//     }

//     signal(SIGCHLD, sigchld_handler);
//     cleanup_pipes();

//     // Open pipes
//     fd_in = open(PIPE_IN, O_RDONLY | O_NONBLOCK);
//     fd_out = open(PIPE_OUT, O_WRONLY | O_NONBLOCK);

//     // Dummy write για να μην μπλοκάρει η console
//     int dummy_fd = open(PIPE_IN, O_WRONLY | O_NONBLOCK);
//     if (dummy_fd < 0) {
//         perror("dummy write open failed (not critical)");
//     }

//     // Init subsystems
//     store = init_store();
//     pending_jobs = queue_create(free);

//     inotify_fd = inotify_init1(IN_NONBLOCK);
//     if (inotify_fd < 0) {
//         perror("inotify_init1");
//         exit(1);
//     }

//     parse_config(config_file);  // 👇 Θα τη δούμε στο επόμενο μέρος

//     struct pollfd fds[2];
// fds[0].fd = fd_in;
// fds[0].events = POLLIN;

// fds[1].fd = inotify_fd;
// fds[1].events = POLLIN;

// while (1) {
//     int ret = poll(fds, 2, -1);
//     if (ret < 0) {
//         if (errno == EINTR) continue;
//         perror("poll");
//         break;
//     }

//     if (fds[0].revents & POLLIN) {
//         command_loop_step();
//     }

//     if (fds[1].revents & POLLIN) {
//         char buf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
//         ssize_t len = read(inotify_fd, buf, sizeof(buf));
//         if (len <= 0) continue;

//         for (char *ptr = buf; ptr < buf + len;) {
//             struct inotify_event *ev = (struct inotify_event *)ptr;

//             for (ListNode node = list_first(store->list); node; node = list_next(store->list, node)) {
//                 SyncInfo *info = list_node_value(store->list, node);
//                 if (info->watch_descriptor == ev->wd && ev->len > 0) {
//                     log_to_filef(logfile, "Detected change in %s: %s", info->source, ev->name);
//                     launch_worker(info->source, info->target, ev->name, "PARTIAL");
//                     break;
//                 }
//             }

//             ptr += sizeof(struct inotify_event) + ev->len;
//         }
//     }
// }

// // Cleanup
// if (dummy_fd >= 0) close(dummy_fd);
// close(fd_in);
// close(fd_out);
// free_store(store);
// queue_destroy(pending_jobs);
// return 0;
// }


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

    // ----------- Signal handling -----------
    signal(SIGCHLD, sigchld_handler);

    // ----------- Pipes init -----------
    cleanup_pipes();
    fd_in = open(PIPE_IN, O_RDONLY | O_NONBLOCK);
    fd_out = open(PIPE_OUT, O_WRONLY | O_NONBLOCK);

    // Dummy write για να μην μπλοκάρει η console
    int dummy_fd = open(PIPE_IN, O_WRONLY | O_NONBLOCK);
    if (dummy_fd < 0)
        perror("dummy write open failed (not critical)");

    // ----------- Init subsystems -----------
    store = init_store();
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

        // 🔁 Console command
        if (fds[0].revents & POLLIN)
            command_loop_step();

        // 🔁 inotify event
        if (fds[1].revents & POLLIN) {
            char buf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
            ssize_t len = read(inotify_fd, buf, sizeof(buf));
            if (len <= 0) continue;

            for (char *ptr = buf; ptr < buf + len;) {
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

    // ----------- Cleanup -----------
    if (dummy_fd >= 0) close(dummy_fd);
    close(fd_in);
    close(fd_out);
    queue_destroy(pending_jobs);
    free_store(store);
    return 0;
}


