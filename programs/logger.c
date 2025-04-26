#include "../include/logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdarg.h>

static void get_timestamp(char *buffer, size_t size) {

    time_t now = time(NULL);
    struct tm *tinfo = localtime(&now);
    strftime(buffer, size, "[%Y-%m-%d %H:%M:%S]", tinfo);
}

void log_to_file(const char *filepath, const char *message) {

    FILE *fp = fopen(filepath, "a");            // Ανοίγει το αρχείο
    if (!fp) 
        return;

    char timestamp[32];
    get_timestamp(timestamp, sizeof(timestamp));

    fprintf(fp, "%s %s\n", timestamp, message); // και γράφει το timestamp και το μήνυμα
    fclose(fp);
}

void log_to_filef(const char *filepath, const char *format, ...) {

    FILE *fp = fopen(filepath, "a");    // ίδια λειτουργία με την προηγούμενη συνάρτηση απλά έχει μεταβλητό αριθμό ορισμάτων
    if (!fp) 
        return;

    char timestamp[32];
    get_timestamp(timestamp, sizeof(timestamp));
    fprintf(fp, "%s ", timestamp);

    va_list args;
    va_start(args, format);
    vfprintf(fp, format, args);
    va_end(args);

    fprintf(fp, "\n");
    fclose(fp);
}
