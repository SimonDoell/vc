#include "callback.h"
#include <stddef.h>

static VcErrorCallback error_callback = NULL;

void vcSetErrorCallback(VcErrorCallback callback) {
    error_callback = callback;
}

void log_error(int error_code, const char* error) {
    if (error_callback) error_callback(error_code, error);
}

// static void log_message(log_level_t level, const char *format, ...) {
//     if (!logger)
//         return;

//     char buffer[512];

//     va_list args;
//     va_start(args, format);
//     vsnprintf(buffer, sizeof(buffer), format, args);
//     va_end(args);

//     logger(level, buffer, logger_data);
// }