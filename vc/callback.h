#ifndef CALLBACK_H
#define CALLBACK_H

typedef enum {
    LogInfo,
    LogWarn,
    LogError,
    LogFatal,
} LogLevel;

typedef void(*VcErrorCallback)(int error_code, const char* error);

void vcSetErrorCallback(VcErrorCallback callback);
void log_error(int error_code, const char* error);

#endif