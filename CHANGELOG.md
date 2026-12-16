# Changelog

## 2026-12-16

- **Firmware: Electricity export meter** (attribute 0x0001) for solar users, by [DougMac (#9)](https://github.com/gaza1994/Geo-Trio-ii-tap/pull/9). **Off by default**: set `export_meter: "true"`.
- **Firmware: endpoint settings.** `elec_ep`, `gas_ep`, `elec_tariff_ep` and `gas_tariff_ep` under `substitutions:` replace the hard-coded endpoint numbers. The defaults are the old values, so nothing changes unless you set them. Meters that report gas on endpoint 2 ([kaymyst, #8](https://github.com/gaza1994/Geo-Trio-ii-tap/pull/8)) just set `gas_ep: "2"`.
- **Firmware: known message.** `E2-C0700-G0B` (a Default Response on the gas tariff endpoint, just an acknowledgement) no longer shows up as a new message kind after every restart.
- **Docs:** endpoint layouts on other meters ([#7](https://github.com/gaza1994/Geo-Trio-ii-tap/issues/7), [#8](https://github.com/gaza1994/Geo-Trio-ii-tap/pull/8)), extra ground points on the 2022 board ([#4](https://github.com/gaza1994/Geo-Trio-ii-tap/issues/4)), and a "From the community" section ([#6](https://github.com/gaza1994/Geo-Trio-ii-tap/issues/6), [DougMac's fork](https://github.com/DougMac/Geo-Trio-ii-tap)).

## 2026-11-09

- **Firmware: decoder fix.** The Smart Energy marker (`01 09`) is now searched for from byte 9, where it always is. Previously the checksum and status bytes could match by coincidence and mis-file a normal reading as a new message kind. Same fix in `tools/decode_log.py`.
- **Firmware: Gas power** (kW) sensor, estimated from how far the gas reading moves between the meter's half-hourly reports. Drops to 0 after 40 minutes with no gas. Use it with `Gas unit rate` for gas cost per hour.
- **Firmware: live electricity power every reading** (~10 s) again, rather than a 30-second average, so it keeps pace with the IHD.
- **Docs: quick-start section** at the top of the README.
- **Docs: solar export confirmed** by [issue #1](https://github.com/gaza1994/Geo-Trio-ii-tap/issues/1): attribute 0x0001, and live power goes negative while exporting.

## 2026-11-07

- First publication.
