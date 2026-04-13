#include "MacTerminateGuard.h"
#import <Foundation/Foundation.h>
#include <signal.h>
#include <setjmp.h>
#include <cstring>

// ── Why SIGABRT instead of std::set_terminate + longjmp ───────────────────────
//
// The terminate handler approach fails because:
//   1. pluginScanTerminateHandler() is marked noexcept
//   2. longjmp() from a noexcept function causes std::terminate() again
//   3. This creates recursive terminate → infinite recursion → stack overflow
//
// SIGABRT approach:
//   std::terminate() → demangling_terminate_handler() → abort() → SIGABRT
//   Our signal handler runs with NO active C++ exception state.
//   siglongjmp() safely restores the stack to the sigsetjmp() point.
//   abort() does not re-raise because siglongjmp doesn't return.
//
// ─────────────────────────────────────────────────────────────────────────────

static volatile sig_atomic_t s_active  = 0;
static sigjmp_buf             s_jmpBuf;
static struct sigaction       s_prevAction;

static void sigabrtHandler(int)
{
    if (s_active)
    {
        s_active = 0;
        // Restore the previous SIGABRT handler before jumping so that
        // any subsequent abort() calls (outside a protected section) are
        // handled normally.
        sigaction(SIGABRT, &s_prevAction, nullptr);
        siglongjmp(s_jmpBuf, 1);   // ← returns to sigsetjmp(), never returns here
    }
    // Not in a protected scan — restore and re-raise with default behavior.
    sigaction(SIGABRT, &s_prevAction, nullptr);
    raise(SIGABRT);
}

// ─────────────────────────────────────────────────────────────────────────────

bool mac_terminate_guard_call(const std::function<void()>& fn, std::string& outError)
{
    struct sigaction newAction;
    memset(&newAction, 0, sizeof(newAction));
    newAction.sa_handler = sigabrtHandler;
    sigemptyset(&newAction.sa_mask);
    newAction.sa_flags = 0;

    sigaction(SIGABRT, &newAction, &s_prevAction);
    s_active = 1;

    bool caught = false;

    // sigsetjmp saves signal mask (second arg = 1) so siglongjmp restores it.
    // The @try/@catch below is INSIDE the normal (non-jumped) branch only.
    if (sigsetjmp(s_jmpBuf, 1) == 0)
    {
        @try
        {
            fn();
        }
        @catch (NSException* e)
        {
            caught   = true;
            outError = [[NSString stringWithFormat:@"NSException - %@: %@",
                          e.name ?: @"?", e.reason ?: @"?"] UTF8String];
        }
        @catch (...)
        {
            caught   = true;
            outError = "Excepcion C++ desconocida durante scan de plugin";
        }
    }
    else
    {
        // siglongjmp landed here — plugin caused abort()/terminate().
        // Stack is already restored; no C++ exception state is active.
        caught   = true;
        outError = "Plugin llamo abort()/terminate() en GetPluginFactory()";
    }

    s_active = 0;
    sigaction(SIGABRT, &s_prevAction, nullptr);

    return !caught;
}
