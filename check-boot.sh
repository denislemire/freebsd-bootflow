#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
set -eu
cd "$(dirname "$0")"
sysctl kern.bootfile kern.vty kern.vt.rgb kern.vt.bootflow kern.boottrace.enabled
bectl list | awk 'NR==1 || $2 ~ /[NRT]/'
kldstat | grep -E '(drm|i915kms|dmabuf|ttm)\.ko'
sysctl -n kern.boottrace.log | awk -f timing.awk | sort -nr | head -20
dmesg -a | grep -E 'VT\(|VT: Replacing|Waiting .*default route|wlan0: link state|Starting gdm' | tail -10
