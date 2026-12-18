// guard.h — SIGSEGV/SIGBUS recovery around il2cpp calls.
//
// IMPORTANT: sigsetjmp must live in the *calling* function's frame, so the
// entry point is a macro (a helper function's frame is gone by the time the
// fault happens and siglongjmp into it corrupts the stack).
#pragma once

#include <setjmp.h>
#include <signal.h>

#ifdef __cplusplus
extern "C" {
void GuardInstall();
}
#endif

#ifdef __cplusplus
inline thread_local sigjmp_buf g_guardJmp;
inline thread_local volatile sig_atomic_t g_guardActive = 0;

// Called from the guarded frame after siglongjmp: logs once and marks the call
// permanently disabled so a broken API does not fault every frame.
void GuardFault(const char* tag);
bool GuardDisabled(const char* tag);
void GuardForget();

#define GUARD_TRY(tag)              (g_guardActive = 1, sigsetjmp(g_guardJmp, 1))
#define GUARD_OK()                  (g_guardActive = 0)
#define GUARD_FAIL(tag)             (g_guardActive = 0, GuardFault(tag))
#endif
