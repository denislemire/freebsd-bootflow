# SPDX-License-Identifier: BSD-2-Clause
# sysctl -n kern.boottrace.log | awk -f timing.awk | sort -nr
$1 ~ /^[0-9]+$/ && $5 ~ /^\/(usr\/local\/)?etc\/rc.d\// {
    id = $5 SUBSEP $7
    if ($6 == "start") {
        if (!seen++) first = $2
        start[id] = $2
        if ($5 == "/usr/local/etc/rc.d/gdm")
            printf "%8d ms  rc to GDM launch\n", $2-first > "/dev/stderr"
    } else if ($6 == "done" && id in start) {
        if ($2 >= start[id]) printf "%8d ms  %s\n", $2-start[id], $5
        delete start[id]
    }
}
END { if (!seen) { print "No rc events in trace" > "/dev/stderr"; exit 1 } }
