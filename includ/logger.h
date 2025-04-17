// logger.h

#ifndef LOGGER_H
#define LOGGER_H

// Απλό log string
void log_to_file(const char *filepath, const char *message);

// printf-style log (π.χ. log_to_filef("log.txt", "Sync %s -> %s", src, tgt))
void log_to_filef(const char *filepath, const char *format, ...);

#endif
