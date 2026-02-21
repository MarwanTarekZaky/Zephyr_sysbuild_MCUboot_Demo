
# Zephyr sysbuild + MCUboot Demo (STM32F407G-DISCO)

A self-contained template showing how to build a **Zephyr application** together with **MCUboot** using **sysbuild**, plus a minimal **UDS-style handler** (SocketCAN ISO-TP) that receives 0x34/0x36/0x37 and writes incoming bytes to a demo storage partition.

> This repo is a starter you can use locally with `west` and the Zephyr SDK. CI here does **not** build Zephyr (toolchains are heavy), but it validates the tree and provides scripted steps you can run on your workstation.

## What you get
- `west.yml` manifest pinned to upstream Zephyr + MCUboot.
- `app/` Zephyr application with `--sysbuild` support.
- `prj.conf` enables: logging, shell, Flash, partitions, CAN, ISO-TP, and conditional `BOOTLOADER_MCUBOOT`.
- A **simple UDS demo**: listens on ISO-TP (rx=0x708, tx=0x700 by default), accepts 0x34/0x36/0x37, and stores incoming bytes to the `storage` partition (not the real image slot). The app prints progress and can be extended to integrate image slot writes.
- A **host helper** (`host/uds_push.py`) that sends a file over SocketCAN ISO-TP using the 0x34/0x36/0x37 sequence.

## Prerequisites (local)
- Zephyr SDK + `west` initialized on your machine.
- A supported STM32 board. Default here is **`stm32f407g_disco`**.
- Linux host with SocketCAN if you want to try the UDS demo (`can0` up).

## Quick start (local)
```bash
# 1) Initialize workspace
west init -m .
west update

# 2) Build app + MCUboot via sysbuild
west build -b stm32f407g_disco --sysbuild app

# 3) Flash (depends on your probe/openocd cfg)
west flash

# 4) Run UDS demo from Linux host
sudo ip link set can0 up type can bitrate 500000
python3 host/uds_push.py --iface can0 --tx 0x700 --rx 0x708 --file demo.bin
```

## Notes
- This demo writes to a generic `storage` partition (safe sandbox). To wire into **MCUboot slots** for real OTA, integrate with the **img manager** APIs (e.g., `img_mgmt_*`/`flash_area_*`) and adapt the write path to the **secondary slot**. The structure here is set up so that change is localized in `app/src/uds_demo.c`.
- For a fast “first boot confirm”, call `boot_write_img_confirmed()` early after successful app start.

## Tree
```
Zephyr_sysbuild_MCUboot_Demo/
  west.yml
  app/
    CMakeLists.txt
    prj.conf
    boards/stm32f407g_disco.overlay
    dts/storage.overlay
    src/main.c
    src/uds_demo.c
  host/uds_push.py
  .github/workflows/validate.yml
  README.md
```

## Troubleshooting
- If ISO-TP sockets fail on the host, ensure your kernel supports `CAN_ISOTP` and the module is loaded (`modprobe can-isotp`).
- If `west build` errors out about toolchains, verify Zephyr SDK/paths (`west zephyr-export`).

