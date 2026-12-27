// Checks the host call stack in the crash report (runtime/cpu/crash_report.cpp) with a real
// fault, without the game.
//
// WHY THIS EXISTS. The report is only ever used after something else has gone wrong, so a
// stack that names the handler and nothing below it would be found on the day it is needed.
// A child process installs the real reporter and faults three calls deep on a named thread;
// the parent reads what it wrote.
//
// Build: the CMake target crash_stack_test (Apple only, like the stack itself).
// Exit 1 if any prediction failed; the report is then printed too.

#include "../runtime/cpu/crash_report.h"
#include "../runtime/cpu/guest_thread.h"
#include "../runtime/host/log_file.h"
#include "../runtime/kernel/memory.h"

#include <cstdio>
#include <string>
#include <thread>

#include <pthread.h>
#include <sys/wait.h>
#include <unistd.h>

// What the reporter reads from the rest of the runtime: no guest memory and no guest thread.
Memory g_memory;
uint32_t GuestThread::GetCurrentThreadId() { return 0x1234; }
void LogFile::Flush(unsigned) {}

// Not static and not inlined, so that each one is a frame with a name.
volatile int g_keep = 0;
extern "C" __attribute__((noinline)) void CrashInner(int* p)
{
    *p = 1;
    g_keep = g_keep + 1;
}
extern "C" __attribute__((noinline)) void CrashMiddle(int* p)
{
    CrashInner(p);
    g_keep = g_keep + 1;
}
extern "C" __attribute__((noinline)) void CrashOuter(int* p)
{
    CrashMiddle(p);
    g_keep = g_keep + 1;
}

static int g_fail = 0;
static void Check(bool ok, const char* what)
{
    std::printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    g_fail += !ok;
}

int main()
{
    int fd[2];
    if (pipe(fd) != 0)
        return 1;
    const pid_t child = fork();
    if (child == 0)
    {
        dup2(fd[1], STDERR_FILENO);
        close(fd[0]);
        close(fd[1]);
        CzInstallCrashReporter();
        std::thread([] {
            pthread_setname_np("cw-crashtest");
            CrashOuter(nullptr);
        }).join();
        _exit(0);
    }
    close(fd[1]);
    std::string out;
    char buf[4096];
    for (ssize_t n; (n = read(fd[0], buf, sizeof buf)) > 0;)
        out.append(buf, size_t(n));
    int status = 0;
    waitpid(child, &status, 0);

    const size_t head = out.find("host thread \"cw-crashtest\", host backtrace:");
    Check(WIFEXITED(status) && WEXITSTATUS(status) == 139, "the process ends with the crash code");
    Check(head != std::string::npos, "the report names the host thread");
    // The walk follows saved frame pointers, so it starts at the caller of the function that
    // faulted; that one is named by the "host pc" line above it.
    Check(out.find(" in CrashInner") < head, "the host pc line names the function that faulted");
    const size_t middle = out.find("CrashMiddle", head == std::string::npos ? 0 : head);
    const size_t outer = out.find("CrashOuter", middle == std::string::npos ? 0 : middle);
    Check(middle != std::string::npos && outer != std::string::npos,
          "and its callers are on the stack, in order");
    Check(out.find("=== end guest fault ===") != std::string::npos, "the report is complete");
    if (g_fail)
        std::printf("%s\n", out.c_str());
    std::printf("%s (%d failed)\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}
