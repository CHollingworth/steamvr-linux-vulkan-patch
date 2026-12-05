# SteamVR Room Setup Linux Fix

A small Vulkan layer for getting SteamVR Room Setup working on Linux again!

Room Setup is built with an old version of Unity which doesn't request some of the Vulkan extensions that SteamVR now needs. This results in a segfault when trying to launch it. The layer adds the missing extensions without having to change drivers or run Room Setup through Proton.

## Requirements

On Ubuntu/Debian:

```bash
sudo apt install build-essential libvulkan-dev python3
```

You will need a native installation of SteamVR and a working Vulkan driver.

## Quick start

Extract the project somewhere you'd like to keep it, open a terminal in that directory and run:

```bash
./scripts/install.sh --integrate
```

With SteamVR running, open Room Setup from the SteamVR menu as normal. Make sure Room Setup is closed before installing.

The script builds the layer and runs a small test before modifying the Room Setup launcher. It keeps a copy of the original launcher so you can restore it later.

> **Note:** Don't move or delete the project directory while the fix is installed. If you've already installed an older version, uninstall that first. If you've manually edited Valve's launcher, restore your original copy first.

## Manual usage

If you'd rather not change the SteamVR launcher:

```bash
./scripts/install.sh
./scripts/launch.sh -logFile /tmp/roomsetup-localfix.log
```

I had an issue with all the controllers and the headset showing as off when launching Room Setup manually, despite SteamVR tracking them. Launching it through the SteamVR menu got around this.

## Uninstalling

```bash
./scripts/uninstall.sh
```

This restores the original launcher. If SteamVR has updated the launcher since installing the fix, the script won't overwrite it. Inspect the backup before restoring it manually.

## Tested on

- Ubuntu 22.04
- SteamVR 2.19.6
- Valve Index
- GTX 1080 (NVIDIA 580.196.07)

The original fix and alpha were tested on the above setup. Vulkan 1.0 and 1.1 smoke tests passed during development. The updated packaging hasn't been tested on a GPU, and calibration persistence hasn't been separately confirmed. I've not tested AMD, Intel, Flatpak, Snap or other distributions at this time.

## Custom Steam libraries

If SteamVR is installed in a non-standard location, set the path manually:

```bash
STEAMVR_DIR="/path/to/SteamVR" ./scripts/install.sh --integrate
```

You can also set `ROOMFIX_ICD` to a different Vulkan ICD manifest. The default is the NVIDIA ICD. Use the same settings when diagnosing or uninstalling the fix.

## Building and testing

```bash
make
make check
make test-scripts
```

`make check` checks that Vulkan functions are available and that the device and instance can be destroyed without a crash. It doesn't test actual shared memory or semaphore operations. If it fails, don't launch Room Setup with the layer. `make test-scripts` tests installation and rollback using a temporary mock SteamVR directory, no GPU required.

The layer is only enabled for Room Setup and its child processes. Don't enable it globally. It runs as native code with your user's permissions and hasn't had a full security or Vulkan conformance audit.

## Reporting issues

If you have any issues with the fix or have it working on a different setup, please let me know via the Issues tab. You can get some useful information by running:

```bash
./scripts/diagnose.sh
```

Please check the output for usernames, serial numbers and personal paths before posting it. Don't use unverified room boundaries for physical safety.

Related SteamVR issue: [#924](https://github.com/ValveSoftware/SteamVR-for-Linux/issues/924). This is a separate implementation from the community patch discussed there.

## Licence

MIT proposed (see `LICENSE.proposed`); pending confirmation before distribution. No Valve binaries are included. This isn't an official Valve fix.
