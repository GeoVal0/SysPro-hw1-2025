#ifndef LOGGER_H
#define LOGGER_H

void log_to_file(const char *filepath, const char *message);

void log_to_filef(const char *filepath, const char *format, ...);

#endif
