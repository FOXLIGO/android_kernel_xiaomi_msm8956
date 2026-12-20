# Kenzo-OS Kernel (`3.10.108` · Xiaomi Redmi Note 3 `kenzo` / `kate`)

Linux `3.10.108` custom kernel branches for **Xiaomi Redmi Note 3 (`kenzo` / `kate`, Android 8.1 Oreo)** based on **`ArrowOS-Devices/android_kernel_xiaomi_msm8956`** (`arrow-8.x` @ `684a9611`).

## Branches
| Branch | Version | Features |
|---|---|---|
| `kenzo-os` | **`v1.1`** | Clean, **no SukiSU** (Magisk-safe / non-root): `-O2` + `crypto/` `-O3`, `TCP Westwood+`, `MSG_FASTOPEN`, `WireGuard v1.0.20220627`, `LZ4`/`LZ4HC`, `WQ_POWER_EFFICIENT_DEFAULT=y`, power-button-only wake, screen-on Goodix FP, `10` `dmesg` spam cuts |
| `kenzo-os-sukisu-ovl` | **`v2.0`** | Everything in `v1.1` + vendored **`SukiSU-Ultra` `builtin` (`v3.0.0`, `uapi: 6`)** + backported mainline **Linux `v4.0` `fs/overlayfs/`** + `CONFIG_TMPFS_XATTR=y` (`SELinux Enforcing`) |
| `kenzo-os-v2.1` | **`v2.1`** | Everything in `v2.0` + 4-line native Android `8.1` `rules.c` SELinux fix (`init -> adb_data_file lnk_file`, `init -> kernel security check_context`, `toolbox -> init fifo_file`) + **`CONFIG_NET_SCH_FQ_CODEL=y`** |

## Companion ROM Repo & Releases
- ROM, AnyKernel3 ZIPs, companion APK, metamodule, and docs: **https://github.com/FOXLIGO/kenzo-os-arrowos-8.1**

## Build Quick Start (Ubuntu 22.04 / WSL1)
```bash
export ARCH=arm64 SUBARCH=arm64
export CROSS_COMPILE=/path/to/aarch64-linux-android-4.9/bin/aarch64-linux-android-
export KBUILD_BUILD_USER=Foxligo KBUILD_BUILD_HOST=Kenzo-OS
make O=out HOSTCFLAGS="-O2 -fcommon" lineageos_kenzo_defconfig
make -j$(nproc) O=out HOSTCFLAGS="-O2 -fcommon" Image.gz-dtb
```

## Credits
- **ArrowOS Team** (`ArrowOS-Devices/android_kernel_xiaomi_msm8956`, `arrow-8.x` @ `684a9611`)
- **LineageOS** (`msm8956` kernel base & `lineageos_kenzo_defconfig`)
- **SukiSU-Ultra / KernelSU** (`v3.0.0-4bec532d@builtin`)
- **Linux Kernel `v4.0` OverlayFS authors** (`git.kernel.org` tag `v4.0`)
- **Jason A. Donenfeld (`zx2c4` / WireGuard)** (`wireguard-linux-compat v1.0.20220627`)
- **Adarsh-MR, Lord Boeffla (`boeffla_wakelock_blocker`), `arter97` (`adreno_idler`), `savoca` (`KCAL`), `flar2` (`sound_control` / `wake_gestures`)**
