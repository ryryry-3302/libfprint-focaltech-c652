# Driver hardening validation

## Scope

This change preserves the existing template representation and match threshold
of six inliers. It changes USB lifecycle/error handling, gallery validation,
diagnostic file permissions and processing reuse. It removes persistent learned side files: only the enrollment managed
by fprintd remains active. See [security notes](SECURITY.md) for legacy cleanup.

## Automated checks

```sh
meson setup build
meson compile -C build
meson test -C build --print-errorlogs
make
```

The seven suites cover capture framing and cancellation, bounded USB draining
and failed-open cleanup, transactional gallery parsing, private atomic output,
end-to-end synthetic gallery exports, offline evaluator/driver parity,
and exact shared-preparation parity.
They use synthetic inputs and mocked USB, without a reader or root access.
No fingerprint images or templates are distributed with these tests.

The combined quality/extraction path produced identical quality decisions,
keypoint coordinates and floating-point descriptors on 200 local real captures.
With one OpenCV thread, measured processing saved approximately 2–3 ms per
input. This is not a measurement of full login latency.

## Local hardware observations and limits

On one 2808:c652 reader, removal of the per-open USB reset together with a
separate, device-specific runtime-autosuspend override allowed three touchless
Claim/Release checks and a live session of 20 completed verifications: 17
matches, three non-matches, no transport errors or timeouts. The power override
is not part of this driver PR. These observations do not isolate the effects
of individual changes, establish cross-session performance or demonstrate 95%
first-touch acceptance.

Existing enrollment remains readable and does not need to be replaced.

The small wrong-finger samples used during development are not a false-accept
rate certification. No recognition improvement or security certification is
claimed. Hardware suspend/resume validation remains separate from these tests.
