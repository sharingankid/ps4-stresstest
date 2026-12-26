// The console never takes a core back from a busy thread of the same priority. This runs the
// whole application under the same rule (real-time FIFO, needs root) and checks that the
// screen keeps being updated while every core is loaded.
#include "../src/app.h"
#include "../src/gpu.h"
#include "../src/platform.h"
#include <atomic>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
extern int g_fake_cores;
static std::atomic<int> s_updates{0};
static void fifo(int prio) { struct sched_param p; memset(&p, 0, sizeof(p)); p.sched_priority = prio; pthread_setschedparam(pthread_self(), SCHED_FIFO, &p); }
static void *judge(void *) {
    fifo(50);
    sleep(4);
    const int n = s_updates;
    printf("%s: %d screen loops in 4 s with every core busy\n", n > 60 ? "ok:   the screen stays alive" : "FAIL: the screen is frozen", n);
    fflush(stdout);
    _exit(n > 60 ? 0 : 1);
}
int main(void) {
    struct sched_param p;
    memset(&p, 0, sizeof(p));
    p.sched_priority = 10;                               // same priority for everyone, as on the console
    if (sched_setscheduler(0, SCHED_FIFO, &p)) { printf("skip: real-time scheduling not allowed here\n"); return 0; }
    pthread_t t;
    pthread_create(&t, 0, judge, 0);
    static const char *const dirs[] = {"build", 0};
    g_fake_cores = (int)sysconf(_SC_NPROCESSORS_ONLN) + 2;   // more load threads than cores
    plat_thread_is_control();
    gpu_init();
    app_init(dirs, dirs);
    app_tick(BTN_CROSS);
    for (;;) { s_updates++; app_tick(0); usleep(33000); }
}
