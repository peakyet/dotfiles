#!/bin/sh
set -eu
directory=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
mkdir -p "$directory/build"
flags=$(pkg-config --cflags --libs gtk+-3.0 gtk-layer-shell-0 gio-unix-2.0 jsoncpp)
for module in grouped-taskbar workspace-pips pomodoro pi-roam; do
    temporary=$(mktemp "$directory/build/$module.so.XXXXXX")
    trap 'rm -f "$temporary"' EXIT
    c++ -std=c++17 -O2 -Wall -Wextra -shared -fPIC \
        "$directory/modules/$module.cpp" -o "$temporary" $flags
    mv "$temporary" "$directory/build/$module.so"
done

flags=$(pkg-config --cflags --libs gtk+-3.0 gtk-layer-shell-0 libnm)
temporary=$(mktemp "$directory/build/wifi.XXXXXX")
c++ -std=c++17 -O2 -Wall -Wextra "$directory/wifi.cpp" -o "$temporary" $flags
chmod +x "$temporary"
mv "$temporary" "$directory/build/wifi"

flags=$(pkg-config --cflags --libs gtk+-3.0 gtk-layer-shell-0 gio-2.0)
for popup in bluetooth control-center pi-roam; do
    temporary=$(mktemp "$directory/build/$popup.XXXXXX")
    c++ -std=c++17 -O2 -Wall -Wextra "$directory/$popup.cpp" -o "$temporary" $flags
    chmod +x "$temporary"
    mv "$temporary" "$directory/build/$popup"
done

# The resident watcher needs neither GTK nor a graphical session.
temporary=$(mktemp "$directory/build/pi-roam-watch.XXXXXX")
c++ -std=c++17 -O2 -Wall -Wextra "$directory/pi-roam-watch.cpp" -o "$temporary"
chmod +x "$temporary"
mv "$temporary" "$directory/build/pi-roam-watch"
