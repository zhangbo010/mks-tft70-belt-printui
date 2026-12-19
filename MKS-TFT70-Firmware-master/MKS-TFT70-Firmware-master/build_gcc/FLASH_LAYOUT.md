# MKS TFT70 flash layout

## Official partition (from MKS IAR + docs)

| Region | Address | Size | Content |
|--------|---------|------|---------|
| Bootloader | `0x08000000` .. `0x0800BFFF` | 48 KB | Factory SD updater (closed source) |
| Application | `0x0800C000` .. | <= 464 KB | `mkstft70.bin` |

- IAR: `EWARM/stm32f407xx_flash.icf` → `0x0800C000`
- App VTOR offset: `0xC000`
- MKS issue #407: wrong app start address → Updating 100% / Booting hang

## What went wrong before

`bootloader_try/mks_f407_bootloader.bin` strings say **`MKSTFT3.5-V1`** — it is a **TFT35** bootloader, not TFT70.
TFT70 LCD/init differs, so ST-Link “boot + app@C000” failed to start even though **app offset 0x0800C000 is correct**.

Makerbase does not publish the factory TFT70 bootloader BIN.

## Practical workflows

### 1) Daily ST-Link (no offset) — recommended now

```powershell
.\flash.ps1          # build\mkstft70.bin -> 0x08000000
```

No bootloader. SD-card upgrade will not work.

### 2) App linked at 0x0800C000 + jump stub

```powershell
.\flash_boot_app.ps1              # default -BootVariant jump
```

- `jump_boot.bin` @ `0x08000000` only sets VTOR and jumps to app
- `sd_out\mkstft70.bin` @ `0x0800C000`
- Boots, but **no SD updater**

### 3) Real SD-card upgrade

Needs an **original TFT70 bootloader** still in flash (or dumped from another working TFT70: first 48KB @ `0x08000000`).

Then:

```powershell
.\build_sd.ps1
# copy sd_out\mkstft70.bin to SD root, power-cycle
```

Do **not** put `build\mkstft70.bin` (0x08000000-linked) on the SD card.
