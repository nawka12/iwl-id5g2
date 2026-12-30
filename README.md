# iwl-id5g2

Is your Intel Wi-Fi stuck at 144 Mbit/s on 5 GHz in Indonesia, while your phone is much faster on the same access point? This small Linux kernel module may fix it.

Intel's firmware allows only 20 MHz channels on 5 GHz in Indonesia, unless the laptop's BIOS says the newer rules are enabled. Some BIOSes never answer that question. This module answers it for them. The stock `iwlwifi` driver is not modified, and the card still uses Intel's own Indonesia profile.

Result on a Huawei MateBook D 14 (i5-1240P, model `MDF-XX`, BIOS 1.26) with an AX201, same access point and channel:

| | Before | After |
|---|---|---|
| 5 GHz channels | 149–161 | 36–64 and 149–161 |
| Channel width | 20 MHz | 80 MHz |
| Link rate (receive) | 144.4 Mbit/s | 650 Mbit/s |

## Are you affected?

Run `iw reg get` and look at the `phy#0 (self-managed)` section. You are if it says `country ID` and this is the only 5 GHz line:

```
(5735 - 5815 @ 20)
```

The kernel log may also say `regulatory prevented using AP config, downgraded`.

## Supported cards

The driver asks the BIOS this question only for these cards:

- Wi-Fi 6: AX101, AX200, **AX201**, AX203
- Wi-Fi 5: 9260, 9461, 9462, 9560

Only the AX201 has been tested, on Linux 7.4 (x86_64). AX210, AX211 and newer cards are never asked, so this module does nothing for them.

## Install

You need DKMS and the headers for your kernel.

```sh
git clone https://github.com/nawka12/iwl-id5g2
cd iwl-id5g2
sudo install -Dm644 -t /usr/src/iwl-id5g2-1.0 iwl_id5g2.c Makefile dkms.conf
sudo install -Dm644 -t /etc/modprobe.d iwl-id5g2.conf
sudo dkms install iwl-id5g2/1.0
```

Reboot, then check:

```sh
journalctl -k -b | grep iwl_id5g2   # "BIOS has no Indonesia 5.2 GHz setting (-61), enabling it"
iw dev | grep width                 # "width: 80 MHz", if your access point offers it
```

No message means your BIOS already answers, or your card is not one of those above. With Secure Boot on, the DKMS signing key must be enrolled first.

## Uninstall

```sh
sudo dkms remove iwl-id5g2/1.0 --all
sudo rm -r /usr/src/iwl-id5g2-1.0 /etc/modprobe.d/iwl-id5g2.conf
```

Then reboot.

## How it works

`iwlmvm` calls `iwl_bios_get_dsm()` with function 2, `DSM_FUNC_ENABLE_INDONESIA_5G2`. If the BIOS returns an error, a kretprobe replaces it with "enabled", and the driver passes that to the firmware. If the BIOS does answer, even with "disabled", its answer is kept.

If a future kernel renames that function, the module fails to build or load and you get the stock 20 MHz behaviour back.

## Is this allowed?

The [2025 Indonesia update](https://lists.infradead.org/pipermail/wireless-regdb/2025-March/001699.html) to Linux's wireless-regdb, which cites Komdigi Regulation 2/2025, lists these limits, all indoor at up to 200 mW:

- 5150–5350 MHz: up to 160 MHz wide
- 5725–5825 MHz: up to 80 MHz wide

This is not legal advice. The better fix is a BIOS or firmware update from your laptop maker or Intel.

## License

GPL-2.0-only
