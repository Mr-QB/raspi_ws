# Bundled kernel module

`6.18.34+rpt-rpi-v7/ov5640.ko` is copied from the verified working Raspberry Pi.

Run `./scripts/install_kernel_module.sh` on a Pi with that exact `uname -r`. The installer checks module `vermagic`, copies it under `/lib/modules/$(uname -r)/`, runs `depmod`, enables autoload, then runs `modprobe ov5640`.

Do not force this module onto a different kernel release. Install the matching Raspberry Pi kernel package or build the source module against that new kernel instead.
