# FreeBSD Bootflow

Bootflow keeps the FreeBSD splash on screen as the system starts. The panel shows the startup phase, current rc script, number of completed scripts and local IP status.

[![FreeBSD booting under bhyve, from UEFI through the live Bootflow status panel to a console login](bootflow-vm.gif)](bootflow-vm.mp4)

[Watch the full 36-second boot](bootflow-vm.mp4). The GIF runs at 4× speed. This FreeBSD 16-CURRENT bhyve guest had no network adapter or display manager. A keypress dismissed the splash to reveal the login prompt. The [desktop replay](preview.mp4) uses the OmniBook’s rc order with simulated address acquisition.

## Design

The loader supplies the RGBA PNG. FreeBSD vt displays it and redraws it during the switch from EFI to i915. The optional kernel patch keeps the splash through getty opens. A small libc daemon starts after mountcritlocal and before kld. It samples kern.boottrace.log and getifaddrs every 300 ms and submits a 400 by 104 RGBA panel at 10 Hz through a privileged write-only sysctl. Only the vt timer draws it. The renderer uses a build-time Cantarell glyph atlas.

The six segments track milestones for storage, drivers, networking, system services, desktop and login. A pulsing segment means that phase has started. A completed script may be disabled or have failed. An address alone does not establish Internet access. GDM launch and a visible greeter are separate events.

Keyboard input, VT switch, graphics takeover, kernel console input, panic or 60 seconds of uptime end the boot overlay. A key can also reach the console. Boot muting may suppress some diagnostics. For a diagnostic boot use the original environment without boot_mute. The shutdown image uses stock vt.

## Build and replay

Run `make test preview` on FreeBSD with Python 3.12, Pillow, Cantarell and ffmpeg. Replay uses rcorder and reads no network credentials. To test the parser with an actual boot use `sysctl -n kern.boottrace.log | ./bootflow test`.

The native target is HPBSD source 0afbf2c4a1c85956fd59979b331ce33414b933a5. Apply bootflow.patch from that root with patch -p1 in a disposable build tree, then build the kernel. This patch can also follow the vt-chroma RGB patch. In a disposable boot environment install bootflow in /sbin and bootflow.rc as executable /etc/rc.d/bootflow, then append loader.conf to /boot/loader.conf.local. The default installation remains unchanged. Use a one-shot environment and keep the known-good kernel available.

## Timing

Run `sysctl -n kern.boottrace.log | awk -f timing.awk | sort -nr | head -20`. This measures script durations and elapsed time from the first recorded rc start to GDM launch. It excludes firmware, loader and greeter rendering. boottrace runs scripts via a wrapper and can add overhead. Compare repeated boots with the same instrumentation on the same network.

On the December 17 reference boot the default route script slept five times then reported no carrier. GDM started before wlan0 linked. The December 20 clone uses defaultroute_carrier_delay=1 with the full 30 second wait retained when carrier exists. Compare with 5 on repeated cold starts. Check offline, slow association, IPv6, DNS and reconnect before promoting the change. No services were removed. No measured speedup is claimed yet.

## Hardware trial

On December 20, 2026 the HP OmniBook reached GDM with the overlay enabled and the paired [vt-chroma](https://github.com/denislemire/vt-chroma/tree/freebsd16/truecolor/freebsd16) kernel and DRM changes. The operator observed one brief logo flash at startup. Its cause remains unconfirmed. The recorded rc interval to GDM launch was 17.932 seconds. This excludes the time needed to draw the greeter.
