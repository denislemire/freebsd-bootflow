#!/bin/sh
# Replay installed rc order with synthetic timing and address acquisition.
set -eu
rcorder -s nostart -s firstboot /etc/rc.d/* /usr/local/etc/rc.d/* 2>/dev/null |
awk '
/\/mountcritlocal$/ {begin=1}
begin {
    n=0
    if ($0 ~ /\/(mountcritlocal|kld|netif|defaultroute|dbus|bsddd|gdm)$/) n=16
    if ($0 ~ /\/NETWORKING$/) ip=1
    print n, ip+0, $0, "start"
    print 0, ip+0, $0, "done"
    if ($0 ~ /\/gdm$/) exit
}' | ./bootflow replay |
ffmpeg -loglevel error -y -f rawvideo -pixel_format rgba -video_size 400x104 -framerate 10 -i - \
    -i /boot/images/freebsd-logo-rev.png \
    -filter_complex 'color=black:size=1280x800:rate=10[bg];[bg][1:v]overlay=(W-w)/2:(H-h)/2[base];[base][0:v]overlay=(W-w)/2:H/2+126:shortest=1[out]' \
    -map '[out]' -an -pix_fmt yuv420p -c:v libx264 -crf 15 -movflags +faststart preview.mp4
