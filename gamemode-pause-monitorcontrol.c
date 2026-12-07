/*
 * gamemode-pause-monitorcontrol.c
 *
 * Zero-polling macOS daemon that listens to Darwin's native
 * "com.apple.system.game_mode_status_changed" notification:
 *   - Game Mode ON  (state != 0): quits MonitorControl if running (eliminating its
 *     synchronous CGEventTap on KeyDown while gaming).
 *   - Game Mode OFF (state == 0): after a short 2s debounce, relaunches
 *     MonitorControl in the background (-g) if we were the ones who stopped it.
 */

#include <dispatch/dispatch.h>
#include <notify.h>
#include <signal.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char **environ;

static bool g_stopped_by_us = false;
static uint64_t g_last_state = 0;
static uint64_t g_generation = 0;

static void log_msg(const char *msg, uint64_t state) {
    time_t now = time(NULL);
    struct tm tm_now;
    localtime_r(&now, &tm_now);
    char tbuf[32];
    strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", &tm_now);
    fprintf(stdout, "[%s] %s (game_mode_state=%llu)\n", tbuf, msg, (unsigned long long)state);
    fflush(stdout);
}

static int run_cmd(char *const argv[]) {
    pid_t pid = 0;
    int status = 0;
    if (posix_spawn(&pid, argv[0], NULL, NULL, argv, environ) != 0) {
        return -1;
    }
    if (waitpid(pid, &status, 0) < 0) {
        return -1;
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static bool is_monitorcontrol_running(void) {
    char *const argv[] = {"/usr/bin/pgrep", "-qx", "MonitorControl", NULL};
    return run_cmd(argv) == 0;
}

static void stop_monitorcontrol(void) {
    char *const argv[] = {"/usr/bin/pkill", "-TERM", "-x", "MonitorControl", NULL};
    run_cmd(argv);
}

static void start_monitorcontrol(void) {
    char *const argv[] = {"/usr/bin/open", "-g", "-a", "/Applications/MonitorControl.app", NULL};
    run_cmd(argv);
}

static void handle_state(uint64_t state) {
    g_last_state = state;
    g_generation++;
    uint64_t my_gen = g_generation;

    if (state != 0) {
        if (is_monitorcontrol_running()) {
            stop_monitorcontrol();
            g_stopped_by_us = true;
            log_msg("Game Mode ON -> stopped MonitorControl", state);
        } else {
            log_msg("Game Mode ON (MonitorControl already not running)", state);
        }
    } else {
        if (g_stopped_by_us) {
            log_msg("Game Mode OFF -> scheduling MonitorControl restart in 2s", state);
            dispatch_after(
                dispatch_time(DISPATCH_TIME_NOW, (int64_t)(2 * NSEC_PER_SEC)),
                dispatch_get_main_queue(),
                ^{
                    if (g_generation != my_gen || g_last_state != 0 || !g_stopped_by_us) {
                        return;
                    }
                    if (!is_monitorcontrol_running()) {
                        start_monitorcontrol();
                        log_msg("Restarted MonitorControl in background", g_last_state);
                    }
                    g_stopped_by_us = false;
                }
            );
        } else {
            log_msg("Game Mode OFF (MonitorControl was not stopped by us)", state);
        }
    }
}

int main(void) {
    int token = 0;
    uint32_t rc = notify_register_dispatch(
        "com.apple.system.game_mode_status_changed",
        &token,
        dispatch_get_main_queue(),
        ^(int t) {
            uint64_t state = 0;
            if (notify_get_state(t, &state) == NOTIFY_STATUS_OK) {
                handle_state(state);
            }
        }
    );

    if (rc != NOTIFY_STATUS_OK) {
        fprintf(stderr, "Failed to register notify_register_dispatch (rc=%u)\n", rc);
        return 1;
    }

    uint64_t init_state = 0;
    notify_get_state(token, &init_state);
    log_msg("gamemode-pause-monitorcontrol started", init_state);
    if (init_state != 0) {
        handle_state(init_state);
    }

    dispatch_main();
    return 0;
}
