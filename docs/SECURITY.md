# Security hardening

This branch builds on the capture/SIFT experimental changes in PR #1.
Neither the plugin nor the experimental SIFT parameter change has been
validated as a high-assurance biometric authentication mechanism.

## Changes

- Opening the device drains at most 32 KiB within a 250 ms budget, with each
  read limited to 100 ms or the remaining budget. A byte/time limit returns a
  protocol error. Quiet-endpoint timeouts succeed; unplug and cancellation
  errors propagate. The interface is released when draining fails. The
  diagnostic libusb tools have equivalent drain limits.
- Synchronous GUsb transfers do not implement cancellation themselves. The
  driver checks cancellation explicitly before and after each bounded transfer,
  including finger-status polling. This lets an abandoned verification finish
  without requiring another touch. Cancellation during an in-flight transfer
  is observed when that transfer returns (read timeout: at most 2 seconds).
- Gallery decoding is transactional: malformed data cannot leave a partially
  imported gallery. Empty/oversized galleries, truncation, nested trailing
  bytes and outer trailing bytes are rejected. Existing 40-touch prints use
  the same representation; the recognition threshold stays unchanged.
- Diagnostic exports use a shared atomic writer: a new `0600` temporary inode
  is renamed into place, without following an existing destination symlink.
  Capture/gallery directories are secured to `0700`; directory symlinks and
  directories owned by another user are refused. This also replaces existing
  public output files with private inodes. Capture labels cannot traverse paths.
  CSV redirected by the shell still requires a restrictive shell umask.
- Persistent self-learning is removed. Only fprintd-managed enrollment data is
  used, so no additional learned biometric files are created or reloaded.
  This trades adaptive recognition improvements for a clear data lifecycle.
  It does not remove old files automatically or claim higher recognition rates.

## Existing installations

This source checkout does not modify the installed plugin, PAM or enrollment.
Builds and tests run without root or a real USB device. Installing this branch
still requires a separate privileged installation step.

Previously enrolled base prints remain compatible. Legacy `.upd` files are
ignored; they are not automatically erased. Once this version is installed,
an administrator can inspect the old root-only directory:

```sh
sudo ls -ld /var/lib/fprint/focaltech-c652
```

If the files there are no longer needed, the administrator may explicitly remove
that legacy directory with `sudo rm -rf -- /var/lib/fprint/focaltech-c652`.
This permanently removes the driver's old learned side files, not the per-user
fprintd enrollment directories. No cleanup command is executed by these tests.
Custom `FT_C652_STATE_DIR` locations from earlier development builds require
separate cleanup. That environment override is no longer used by this driver.

## Tests

```sh
meson setup build
meson compile -C build
meson test -C build --print-errorlogs
make
```

The seven driver suites cover capture framing, USB drain limits/error handling,
transactional parsing, ignoring legacy state, private-file replacement/symlinks,
an end-to-end gallery export using synthetic blank images, evaluator parity,
and exact preprocessing parity. No actual
fingerprint data is included in the tests.

The capture mock deliberately ignores `GCancellable`, matching the synchronous
GUsb API. Tests cover cancellation before capture, while waiting for a touch,
and during OUT and IN transfers. The former mock honoured cancellation and
masked a stuck-worker bug; the revised test fails against that earlier driver.

An additional memory-safety run can use:

```sh
meson setup build-sanitize -Dbuildtype=debug -Db_sanitize=address,undefined -Db_lundef=false
meson test -C build-sanitize --print-errorlogs
```

In traced/restricted execution environments LeakSanitizer may fail before it
can inspect processes. If that happens, `ASAN_OPTIONS=detect_leaks=0` allows
AddressSanitizer and UndefinedBehaviorSanitizer checks to run; it does not
perform a leak check. Live hardware and suspend/resume validation is separate.
