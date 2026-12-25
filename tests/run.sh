#!/bin/sh
# Checks that need no hardware. Needs g++.
# The radio messages and the payload formatter are tested in the receiver's repository.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
# The sketch itself, with stand-ins for the board and for sensor_node.h
cd firmware/co_monitor
cp co_monitor.ino co_watch.h converter.h config.h sensor_link.h "$out"
cd ../..
cp tests/fake_node/*.h tests/test_sketch.cpp "$out"
g++ -std=c++11 -Wall -Wextra -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"
