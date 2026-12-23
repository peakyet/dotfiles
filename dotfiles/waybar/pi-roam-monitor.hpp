#pragma once

#include <fcntl.h>
#include <poll.h>
#include <sys/file.h>
#include <sys/inotify.h>
#include <sys/pidfd.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>

namespace {
using std::string;

enum class State { Running, Stopped, Starting, Stopping, Unknown };
struct Status {
    State state = State::Unknown;
    string port = "—", pid = "—", version = "—", started = "—";
};

struct Appearance {
    const char *title, *style, *dot, *colour, *note;
};

Appearance look(State state) {
    switch (state) {
    case State::Running:
        return {"Running", "running", "●", "#248a3d", "Stopping disconnects active sessions."};
    case State::Stopped:
        return {"Stopped", "stopped", "○", "#6e6e73", "Turn on to start the default server."};
    case State::Starting:
        return {"Starting…", "busy", "…", "#0a84ff", "Waiting for the server…"};
    case State::Stopping:
        return {"Stopping…", "busy", "…", "#0a84ff", "Waiting for the server…"};
    default:
        return {"Status unavailable", "error", "!", "#b3261e", "Check pi-roam status in a terminal."};
    }
}

Status query() {
    // Fixed command; keep GTK and Node out of the resident watcher's address space.
    FILE* pipe = popen("timeout 5 pi-roam status", "re");
    if (!pipe) return {};
    string output;
    char buffer[512];
    while (fgets(buffer, sizeof buffer, pipe)) output += buffer;
    int result_code = pclose(pipe);
    if (result_code == -1 || !WIFEXITED(result_code)) return {};
    int code = WEXITSTATUS(result_code);
    std::istringstream lines(output);
    string line;
    std::getline(lines, line);
    if (line == "not running" && code == 1) return {State::Stopped};
    if (line != "running" || code != 0) return {};
    Status result{State::Running};
    while (std::getline(lines, line)) {
        std::istringstream row(line);
        string key, value;
        if (!(row >> key >> value)) continue;
        if (key == "port" && value.find_first_not_of("0123456789") == string::npos) result.port = value;
        if (key == "pid") result.pid = value;
        if (key == "version") result.version = value;
        if (key == "started") result.started = value;
    }
    return result;
}

int open_lock(int mode) {
    const char* runtime = getenv("XDG_RUNTIME_DIR");
    if (!runtime) return -1;
    auto path = string(runtime) + "/waybar-pi-roam.lock";
    return open(path.c_str(), O_CREAT | mode | O_CLOEXEC, 0600);
}

// Only the action process opens the lock for writing. Its close wakes both
// observers even when a failed action leaves the server socket unchanged.
struct Monitor {
    int events = inotify_init1(IN_CLOEXEC | IN_NONBLOCK);
    int lock = open_lock(O_RDONLY);
    int process = -1;
    int directory = -1;
    string path;

    Monitor() {
        const char* data = getenv("XDG_DATA_HOME");
        path = data && *data ? data : string(getenv("HOME")) + "/.local/share";
        path += "/pi/pis/default";
        if (lock >= 0) {
            auto name = string(getenv("XDG_RUNTIME_DIR")) + "/waybar-pi-roam.lock";
            inotify_add_watch(events, name.c_str(), IN_MODIFY | IN_CLOSE_WRITE);
        }
    }
    ~Monitor() {
        for (int fd : {events, lock, process}) if (fd >= 0) close(fd);
    }

    Status sample() {
        if (directory < 0) directory = inotify_add_watch(events, path.c_str(),
            IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO | IN_MOVE_SELF);
        if (process >= 0) close(process);
        process = -1;
        if (lock < 0) return {};
        if (flock(lock, LOCK_SH | LOCK_NB)) {
            char action[6]{};
            if (pread(lock, action, 5, 0) != 5) return {};
            return {strncmp(action, "stop", 4) == 0 ? State::Stopping : State::Starting};
        }
        flock(lock, LOCK_UN);
        auto s = query();
        // A crash may leave a stale socket behind. A pidfd signals actual exit.
        if (s.state == State::Running) {
            int pid = atoi(s.pid.c_str());
            if (pid > 0) process = pidfd_open(pid, 0);
        }
        return s;
    }

    bool wait(State state, int cancel) {
        int timeout = -1;
        if (directory < 0 || state == State::Unknown || (state == State::Running && process < 0))
            timeout = 60000; // degraded mode: retry missing directories or unavailable CLI
        if (state == State::Starting || state == State::Stopping) timeout = 2000;
        pollfd fds[] = {{events, POLLIN, 0}, {process, POLLIN, 0}, {cancel, POLLIN, 0}};
        for (;;) {
            int n = poll(fds, 3, timeout);
            if (n < 0 && errno == EINTR) continue;
            if (n < 0 || fds[2].revents) return false;
            if (!n || fds[1].revents) return true;
            alignas(inotify_event) char buffer[4096];
            auto count = read(events, buffer, sizeof buffer);
            bool changed = false;
            for (ssize_t i = 0; i < count;) {
                auto e = reinterpret_cast<const inotify_event*>(buffer + i);
                if (e->wd == directory && (e->mask & (IN_IGNORED | IN_MOVE_SELF))) directory = -1;
                if (!e->len || !strcmp(e->name, "server.sock")) changed = true;
                i += sizeof(*e) + e->len;
            }
            if (changed) return true;
        }
    }
};
} // namespace
