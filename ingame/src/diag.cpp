#include "diag.h"
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

namespace {
constexpr const char* kLogPath =
    "/storage/emulated/0/Android/media/com.gamedevltd.wwh/wwh_diag.txt";
// Fallback paths are tried only while the preferred one is unwritable.
constexpr const char* kLogPathAlt = "/data/local/tmp/wwh_diag.txt";
pthread_mutex_t g_logMutex = PTHREAD_MUTEX_INITIALIZER;
char g_lastMsg[768];
bool g_hasLast = false;
double g_lastMs = 0.0;
} // namespace

extern "C" void wwh_log(const char* fmt, ...) {
    char msg[768];
    va_list ap;
    va_start(ap, fmt);
    const int n = vsnprintf(msg, sizeof(msg) - 2, fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    int len = n < static_cast<int>(sizeof(msg) - 2) ? n : static_cast<int>(sizeof(msg) - 2);
    msg[len++] = '\n';
    msg[len] = '\0';

    timespec ts{};
    clock_gettime(CLOCK_REALTIME, &ts);
    char line[1024];
    const int m = snprintf(line, sizeof(line), "%ld.%03ld %s",
                           static_cast<long>(ts.tv_sec),
                           static_cast<long>(ts.tv_nsec / 1000000L), msg);
    if (m <= 0) return;

    pthread_mutex_lock(&g_logMutex);
    // Suppress identical repeats: a faulting subsystem logged at 60 Hz turned
    // the file into a 150 KB/s I/O stream and stalled the game.
    if (g_hasLast && strcmp(g_lastMsg, msg) == 0 && (ts.tv_sec * 1000.0 - g_lastMs) < 2000.0) {
        pthread_mutex_unlock(&g_logMutex);
        return;
    }
    strncpy(g_lastMsg, msg, sizeof(g_lastMsg) - 1);
    g_lastMsg[sizeof(g_lastMsg) - 1] = '\0';
    g_hasLast = true;
    g_lastMs = ts.tv_sec * 1000.0;
    int fd = open(kLogPath, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0666);
    if (fd < 0) fd = open(kLogPathAlt, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0666);
    if (fd >= 0) {
        ssize_t ignored = write(fd, line, static_cast<size_t>(m < static_cast<int>(sizeof(line)) ? m : static_cast<int>(sizeof(line))));
        (void)ignored;
        close(fd);
    }
    pthread_mutex_unlock(&g_logMutex);
}

extern "C" void wwh_log_raw(const char* text) {
    if (!text) return;
    pthread_mutex_lock(&g_logMutex);
    int fd = open(kLogPath, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0666);
    if (fd >= 0) {
        ssize_t ignored = write(fd, text, strlen(text));
        (void)ignored;
        close(fd);
    }
    pthread_mutex_unlock(&g_logMutex);
}
