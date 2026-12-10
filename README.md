# DttR PSX Rolling Mod

A mod for *102 Dalmatians: Puppies to the Rescue* that restores the PSX roll camera behavior and trail effect height.

## Build

Fetch the SDK pinned in `dttr-version.txt` with `./scripts/fetch-dttr.sh` on Linux or macOS, or `.\scripts\fetch-dttr.ps1` in Windows PowerShell. Then build from the project root.

```sh
cmake -S . -B build -G "Ninja Multi-Config" -DCMAKE_TOOLCHAIN_FILE=toolchain.cmake -DDTTRSDK_DIR=.dttr/sdk
cmake --build build --config release

# Output: ./build/release
```

For a containerized debug build or platform-specific setup, see the [Modding SDK Project Setup Guide](https://dttr.102.dog/modding-sdk/00-project-setup/).
