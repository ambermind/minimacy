# Optional software MPEG-1 video primitives

The command-line macOS build can enable a small, software-only MPEG-1 video decoder using the vendored [PL_MPEG](https://github.com/phoboslab/pl_mpeg) header (MIT; license is included at the top of `pl_mpeg.h`). This is a prototype for pre-processed video assets, not a general-purpose container/codec stack. It currently decodes video only; audio playback is not implemented.

Build from `macos/cmdline` with `make nox`. The build enables `WITH_VIDEO`; other targets retain a no-op `systemVideoInit` stub and do not compile PL_MPEG. Therefore these primitives are currently available only in the macOS command-line build.

VM API:

```minimacy
videoOpen(path)       // MPEG-1 program stream path -> Video, or nil on failure
videoNextFrame(video) // -> Bitmap, or nil at end of stream
videoClose(video)     // closes decoder resources; safe to call more than once
```

A simple loop can call `videoNextFrame` and draw each returned bitmap. The caller is responsible for pacing frames; this prototype does not expose timestamps, frame rate, seeking, or audio. `videoClose` releases the decoder immediately, and the VM's native-object finalizer also releases it if the object becomes unreachable.

PL_MPEG's high-level decoder produces MPEG-1 video from program streams. The primitive converts planar YCbCr to Minimacy's 32-bit RGB bitmap on the CPU. Keep assets small and pre-process them to the intended display resolution/frame rate; scaling and optimized SIMD conversion are not implemented yet. The native-sized frame bitmap is allocated for each decoded frame, so callers should avoid retaining old frames.

The prototype is enabled in the macOS command-line/X11 makefile and the Linux makefile (`nox`, `x11`, and `pi` targets). The Linux builds are covered by a GitHub Actions workflow; they have not been run locally in this macOS environment. The Linux `pi` target is the Raspberry Pi OS/Linux build, not the separate bare-metal Raspberry Pi target. Bare-metal targets are intentionally not enabled because PL_MPEG currently depends on the standard C file and memory APIs. Runtime performance on actual Raspberry Pi hardware still needs testing.
