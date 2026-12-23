<div align="center">
  <img src="./doc/logo.svg" alt="PS2 ISO Bench" width="720">

  <p><strong>Measure real-world PS2 ISO and disc read performance.</strong></p>
</div>

An open-source speed test benchmark for comparing storage, loader, compression, and disc
configurations. It records read speeds and seek times while loading test data
from an ISO container or an actual disc.

## Features

- Benchmarks ISO containers and physical discs
- Supports file I/O, direct CD/DVD sector reads, and CD/DVD streaming
- Includes random, zero, FMV, sound, and texture test data
- Measures IOP RAM usage and processor load
- Lists currently loaded IOP modules
- Saves results to FAT32 or exFAT USB storage

## Screenshot

<p align="center">
  <img src="./doc/screenshot_0.2.5.png" alt="PS2 ISO Bench screenshot" width="720">
</p>

## Usage

1. Use a pre-built ISO from the Releases page or build one from source.
2. Optionally compress the ISO with a third-party tool such as `ziso.py`.
3. Boot the ISO through a loader or storage device, or burn it to a disc if
   your console supports homebrew discs.
4. Follow the on-screen instructions to choose a benchmark mode and test data.
5. Attach a FAT32 or exFAT USB drive to save the benchmark log.

> [!WARNING]
> Benchmarking a physical disc drive may cause wear or damage. Proceed at your
> own risk.

## Building from Source

PS2 ISO Benchmark requires **PS2SDK v2.0** and a configured `PS2DEV`
environment.

```sh
# Build the EE and IOP programs, prepare the disc root, and create the ISO
make
```

The resulting ISO is written to `artifacts/`.

To clean the generated executable and object files:

```sh
make clean
```

## License

Copyright (c) 2026 HakuPS2

PS2 ISO Benchmark is licensed under the **Academic Free License 3.0**
(SPDX: `AFL-3.0`). See [LICENSE](./LICENSE) for details.

## Credits

**Development and testing**

- HakuPS2
- Anakin94
- AI-assisted animation development and troubleshooting

**Built with**

- [PS2SDK](https://github.com/ps2dev/ps2dev) v2.0.0 - Academic Free License 2.0
- [gsKit](https://github.com/ps2dev/gsKit) - Academic Free License 2.0

**Adapted code**

- [OSD Initialization Libraries](https://github.com/ps2homebrew/OSD-Initialization-Libraries)
  - GPL-3.0
  - Functions: `ReadModelName`, `sceCdRM`
- [Open PS2 Loader](https://github.com/ps2homebrew/Open-PS2-Loader)
  - Academic Free License 3.0
  - Source: `opl-tester-iso` v0.5
  - IOP module listing
  - CD/DVD streaming and file-access code
- [wLaunchELF ISR](https://github.com/israpps/wLaunchELF_ISR), forked from wLaunchELF
  - Academic Free License 2.0
  - Safe resource shutdown code
