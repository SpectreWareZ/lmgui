#include "guard.h"

#include "diag.h"

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace {

constexpr int kMaxTags = 24;
char g_disabled[kMaxTags][64];
int g_disabledCount = 0;

void WriteNote(const char* text) {
    int fd = open("/storage/emulated/0/Android/media/com.gamedevltd.wwh/wwh_diag.txt",
                  O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0666);
    if (fd < 0) return;
    ssize_t ignored = write(fd, text, strlen(text));
    (void)ignored;
    close(fd);
}

void Handler(int sig, siginfo_t* info, void*) {
    if (g_guardActive) {
        g_guardActive = 0;
        char buf[160];
        int n = snprintf(buf, sizeof(buf), "guard: signal=%d addr=%p -> recovering\n",
                         sig, info ? info->si_addr : nullptr);
        if (n > 0) WriteNote(buf);
        siglongjmp(g_guardJmp, 1);
    }
    struct sigaction sa{};
    sa.sa_handler = SIG_DFL;
    sigemptyset(&sa.sa_mask);
    sigaction(sig, &sa, nullptr);
    raise(sig);
}

} // namespace

extern "C" void GuardInstall() {
    struct sigaction sa{};
    sa.sa_sigaction = Handler;
    sa.sa_flags = SA_SIGINFO | SA_NODEFER;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, nullptr);
    sigaction(SIGBUS, &sa, nullptr);
}

bool GuardDisabled(const char* tag) {
    for (int i = 0; i < g_disabledCount; ++i) {
        if (strcmp(g_disabled[i], tag) == 0) return true;
    }
    return false;
}

void GuardFault(const char* tag) {
    if (!tag) return;
    if (GuardDisabled(tag)) return;
    if (g_disabledCount < kMaxTags) {
        strncpy(g_disabled[g_disabledCount], tag, sizeof(g_disabled[0]) - 1);
        g_disabled[g_disabledCount][sizeof(g_disabled[0]) - 1] = '\0';
        ++g_disabledCount;
    }
    char buf[160];
    int n = snprintf(buf, sizeof(buf), "guard: %s faulted, disabled\n", tag);
    if (n > 0) WriteNote(buf);
}

void GuardForget() { g_disabledCount = 0; }
