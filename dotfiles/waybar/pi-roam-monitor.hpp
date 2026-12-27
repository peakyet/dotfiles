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
        return {"Starting…", "busy", "●", "#0a84ff", "Waiting for the server…"};
    case State::Stopping:
        return {"Stopping…", "busy", "●", "#0a84ff", "Waiting for the server…"};
    default:
        return {"Status unavailable", "error", "!", "#b3261e", "Check pi-roam status in a terminal."};
    }
}

Status query() {
    // Fixed command; keep GTK and Node out of the resident watcher's address space.
    FILE* pipe = popen("timeout -k 2 5 pi-roam status", "re");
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

string runtime_path(const char* suffix) {
    const char* runtime = getenv("XDG_RUNTIME_DIR");
    return runtime && *runtime ? string(runtime) + "/waybar-pi-roam." + suffix : "";
}

int open_lock(int mode) {
    return open(runtime_path("lock").c_str(), O_CREAT | mode | O_CLOEXEC, 0600);
}

// A live writer holds the exclusive lock. Never trust a previous watcher's
// snapshot after a crash. Only the displayed fields go into the runtime file.
struct Snapshot {
    string path = runtime_path("status");
    int fd;
    explicit Snapshot(int mode) : fd(open(path.c_str(), mode | O_CLOEXEC, 0600)) {}
    ~Snapshot() { if (fd >= 0) close(fd); }

    void publish(const Status& s) {
        if (fd < 0 || flock(fd, LOCK_EX | LOCK_NB)) return;
        auto row = std::to_string(int(s.state)) + " " + s.port + " " + s.pid + " " +
                   s.version + " " + s.started + "\n";
        // A single write replaces the first line, even if the new line is shorter.
        if (pwrite(fd, row.data(), row.size(), 0) != ssize_t(row.size())) {
            close(fd);
            fd = -1;
        }
    }

    bool read_live(Status& s) {
        if (fd < 0) return false;
        if (!flock(fd, LOCK_SH | LOCK_NB)) {
            flock(fd, LOCK_UN);
            return false;
        }
        if (errno != EWOULDBLOCK) return false;
        char buf[512];
        auto n = pread(fd, buf, sizeof buf, 0);
        if (n <= 0) return false;
        std::istringstream row(string(buf, n));
        int state;
        if (!(row >> state >> s.port >> s.pid >> s.version >> s.started) ||
            state < 0 || state > int(State::Unknown)) return false;
        s.state = State(state);
        return true;
    }
};

// An action's close wakes the watcher even if the socket never changed.
struct Monitor {
    int events = inotify_init1(IN_CLOEXEC | IN_NONBLOCK);
    int lock = open_lock(O_RDONLY);
    int process = -1;
    int directory = -1;
    string path, target;

    Monitor() {
        const char* data = getenv("XDG_DATA_HOME");
        path = data && *data ? data : string(getenv("HOME")) + "/.local/share";
        path += "/pi/pis/default";
        if (lock >= 0) {
            auto name = runtime_path("lock");
            inotify_add_watch(events, name.c_str(), IN_MODIFY | IN_CLOSE_WRITE);
        }
    }
    ~Monitor() {
        for (int fd : {events, lock, process}) if (fd >= 0) close(fd);
    }

    void watch_directory() {
        // Before the first start, follow the next missing directory component.
        string parent = path;
        target = "server.sock";
        while ((directory = inotify_add_watch(events, parent.c_str(),
                IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO | IN_MOVE_SELF)) < 0) {
            auto slash = parent.rfind('/');
            if (errno != ENOENT || slash == string::npos || !slash) break;
            target = parent.substr(slash + 1);
            parent.resize(slash);
        }
    }

    Status sample() {
        if (directory < 0) watch_directory();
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

    bool wait(State state, int cancel = -1) {
        int timeout = -1;
        if (directory < 0 || state == State::Unknown || (state == State::Running && process < 0))
            timeout = 60000; // degraded mode: retry missing directories or unavailable CLI
        if (state == State::Starting || state == State::Stopping) timeout = 2000;
        // The watcher releases its snapshot when Waybar closes the output pipe.
        pollfd stop = cancel < 0 ? pollfd{STDOUT_FILENO, 0, 0} : pollfd{cancel, POLLIN, 0};
        pollfd fds[] = {{events, POLLIN, 0}, {process, POLLIN, 0}, stop};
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
                if (e->wd == directory && (!e->len || target == e->name)) {
                    if ((e->mask & IN_MOVE_SELF) || (e->len && target != "server.sock"))
                        inotify_rm_watch(events, directory);
                    if (!e->len || target != "server.sock") directory = -1;
                    changed = true;
                } else if (e->mask & (IN_MODIFY | IN_CLOSE_WRITE | IN_Q_OVERFLOW)) changed = true;
                i += sizeof(*e) + e->len;
            }
            if (changed) return true;
        }
    }
};
} // namespace
