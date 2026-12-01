# focaltech-c652

Open-source Linux work for the **FocalTech fingerprint sensor, USB `2808:c652`**
(Holtek bridge, FT9362 family), found in some recent laptops. No Linux driver
supports this sensor out of the box.

**Status:** experimental libfprint driver. This branch adds capture, parser and
biometric-export hardening. See [security notes](docs/SECURITY.md) and
[validation results](docs/VALIDATION.md) before installing it.

| Part | State |
|---|---|
| USB protocol (status, image capture) | ✅ Documented in [docs/PROTOCOL.md](docs/PROTOCOL.md) |
| Capture tools (`tools/`) | ✅ Working |
| Open-source matcher (`bench/`) | ⚠️ About 55% genuine accept at 0/40 false accept. Not good enough yet |
| Vendor matcher under Wine (`engine-harness/`) | ✅ Reference oracle: 60% genuine at 0/40 false. See [docs/ENGINE.md](docs/ENGINE.md) |
| libfprint driver (`src/focaltech_c652.c`) | Experimental; fixed enrollment gallery, no persistent self-learning |

## Install (Ubuntu 24.04)

### From the .deb

Download `libfprint-2-tod1-focaltech-c652_*_amd64.deb` from
[Releases](https://github.com/ryryry-3302/libfprint-focaltech-c652/releases), then:

```sh
sudo apt install ./libfprint-2-tod1-focaltech-c652_*_amd64.deb
fprintd-enroll -f right-index-finger     # 40 touches: move around your fingertip
sudo pam-auth-update --enable fprintd    # fingerprint for login and sudo
```

Build the .deb yourself with `dpkg-buildpackage -us -uc -b` (the result goes in `..`).

### From source

```sh
git clone https://github.com/ryryry-3302/libfprint-focaltech-c652.git && cd libfprint-focaltech-c652
./scripts/install.sh                     # builds and installs the libfprint-TOD plugin
fprintd-enroll -f right-index-finger     # 40 touches: move around your fingertip
fprintd-verify
sudo pam-auth-update --enable fprintd    # fingerprint for login and sudo
```

The driver is a [libfprint-TOD](https://launchpad.net/ubuntu/+source/libfprint) plugin. It does not
replace any system package. To remove it: `fprintd-delete "$USER"`, then `./scripts/uninstall.sh`.

## Install (Arch Linux / CachyOS)

Install `libfprint-tod` from the AUR (replaces `libfprint` with TOD support) along with build dependencies:

```sh
paru -S libfprint-tod fprintd meson ninja opencv libgusb   # or yay
git clone https://github.com/ryryry-3302/libfprint-focaltech-c652.git && cd libfprint-focaltech-c652
meson setup build --prefix=/usr
ninja -C build
sudo ninja -C build install
[ -f /etc/libfprint-focaltech-c652.conf ] || \
  sudo install -m 644 packaging/libfprint-focaltech-c652.conf /etc/libfprint-focaltech-c652.conf
sudo systemctl restart fprintd.service                     # pick up the new driver
fprintd-enroll -f right-index-finger                       # 40 touches: move around your fingertip
fprintd-verify
```

To enable fingerprint auth for `sudo` / `polkit`, add `auth sufficient pam_fprintd.so` at the top of `/etc/pam.d/sudo` (and `/etc/pam.d/polkit-1`).

### How it works

- **Enrolment:** 40 touches, each stored as SIFT features (never images). Touches
  that are too similar to the previous one are rejected, so you cover more of
  your fingertip.
- **Matching:** RANSAC alignment against every enrolled touch. A match needs at
  least 6 inliers (wrong fingers scored at most 5 in testing). Configure this in
  `/etc/libfprint-focaltech-c652.conf`.
- **Storage:** the driver uses only the enrolled template managed by fprintd.
  It no longer saves or loads extra learned touches. Old `.upd` files require
  a one-time cleanup described in [security notes](docs/SECURITY.md).
- **Security:** a 64×80 sensor is convenience-grade. Our tests had 0 false
  accepts out of 50 wrong-finger touches, but that is a small sample.

### Historical measurements (original release, one user)

These results used the original persistent-learning implementation. They are
not measurements of this branch; see [current validation](docs/VALIDATION.md).

| Test | Result |
|---|---|
| Same finger, single touch, fresh enrolment | 13/20 (last 6 in a row matched as it learned) |
| Other fingers | 0/10 live, 0/40 offline |
| Within 3 tries (Ubuntu's default) | about 96% expected |

## Development build

```sh
sudo apt install libusb-1.0-0-dev libfprint-2-tod-dev libfprint-2-dev libopencv-dev meson ninja-build
make                      # USB research tools
meson setup build && ninja -C build
meson test -C build --print-errorlogs
mkdir -p data
FP_TOD_DRIVERS_DIR=$PWD/build ./build/fptest enroll data/print.bin
```

## Access without root

```sh
echo 'SUBSYSTEM=="usb", ATTRS{idVendor}=="2808", ATTRS{idProduct}=="c652", TAG+="uaccess"' \
  | sudo tee /etc/udev/rules.d/70-focaltech-c652.rules
sudo udevadm control --reload && sudo udevadm trigger
```

## Tools

- `tools/probe`: sends the status command and prints the replies.
  `tools/probe capture` saves one image to `capture.raw`.
- `tools/capture <label> <count>`: collects a dataset into
  `dataset/<label>/NN.pgm` relative to the current directory (64×80, 16-bit PGM).
  Run it from a private data directory. Labels contain letters, digits, `-`, `_`.

Diagnostic exports are written atomically with mode `0600`. Capture/gallery
directories use `0700`; directory symlinks are rejected. CSV output redirected
by the shell still follows the shell's umask, so use `umask 077` for score files.

## Matching research

`bench/*.py` evaluate matchers on a local dataset (system Python with numpy and
OpenCV). Captured fingerprints are biometric data, so `data/` is git-ignored and
never published. Collect your own with `tools/capture`.

## Vendor matcher harness

`engine-harness/` contains a small Windows program, built with mingw-w64 and run
under Wine. It loads FocalTech's WinBio engine adapter, so its results can serve
as a reference while developing an open replacement. **No vendor files are
distributed here.** Supply your own copy of the Windows driver package in
`vendor/` (git-ignored).

```sh
make harness
python3 engine-harness/make_reg.py vendor/FtWbioDriverUmdfV3.inf engine-harness/focal.reg
```

## License

LGPL-2.1-or-later (see [LICENSE](LICENSE)), the same as libfprint.

## Disclaimer

Not affiliated with FocalTech or Holtek. A sensor this small gives
convenience-level security, not protection against a determined attacker.
