#!/bin/sh
set -eu
test "$(./bootflow test <fixture)" = 'Configuring network | defaultroute | 2'
test "$(awk -f timing.awk fixture | sort -nr | head -1 | awk '{print $1}')" = 300
test "$(echo '1 123 1 boottrace /usr/local/etc/rc.d/gdm start 7' | ./bootflow test)" = 'Starting login screen | gdm | 0'
test "$(echo '1 1 /bad' | ./bootflow test)" = 'Mounting storage |  | 0'
test "$(echo '1 0 /etc/rc.d/kld start' | ./bootflow replay | wc -c | tr -d ' ')" = 166400
sh -n bootflow.rc
echo "Trace parsing, timing, phase, RGBA frame and rc syntax passed"
