# Changelog

## Fork update (November 2026)

Changes in this fork compared with the upstream firmware (release of 9 Nov 2026). Every change was checked against live data from a SMETS2 install (electricity meter plus a gas meter via the comms hub) before it was kept.

### Fixes
- **Meter sanity filter recovers.** A jump after a data gap is accepted once 3 consistent readings agree, instead of being rejected until the next reboot.
- **Gas kWh total never re-initialises** after a reboot or a slightly old first frame (that could make a `total_increasing` sensor drop and spike the Energy dashboard).
- **"New message kind" cap** is 200 and stops reporting when reached, instead of re-reporting on every frame.
- **ZCL "invalid" values skipped** (all bits set, or signed minimum), so a meter sending "no value" can't publish ~2.8e11 kWh.
- **`len + 5` status frames (0x8000)** at IHD start-up are accepted, so they no longer count as damaged frames. The 0x8028 text sensor is renamed "Zigbee chip message" (it comes from the Zigbee chip, not the IHD).
- **Fixed frame positions:** the profile is read at byte 9 and the ZCL header at profile + 19, with an exact ZCL length check, instead of searching for them; the searches remain as a fallback and are counted in a "Frame mismatch count" sensor.
- `uart` debug buffer raised to 512 bytes so long frames aren't split.

### New sensors
- **Electricity export meter** (0x0702/0x0001).
- **This week** usage and cost (elec and gas), **bill to date** (0x0A00/0x0A04), **billing period** (Price cmd 0x09).
- **Running cost totals**: `Electricity cost (running total)` and `Gas cost (running total)` (`state_class: total`, never decrease). They add up the meter's own daily costs, **standing charges included**, so the Energy dashboard's costs match the bill instead of pricing usage only. To use them, in Settings → Dashboards → Energy, edit the electricity grid consumption and the gas source, choose **"Use an entity tracking the total costs"** and pick the matching running total.
- **Electricity average unit rate today** and **electricity price tier** (for time-of-use tariffs).
- **Supply status** (elec/gas binary sensors), **meter status** flags, **electricity and gas supplier names** (Device Management ProviderName, one per meter), **supplier message** (Messaging Display Message).
- **Zigbee link quality** (LQI from each data frame).
- **Electricity data stale / Gas data stale** binary sensors, replacing the single "Meter data stale" (gas uses the half hour's own end time, so a hub re-sending old data still counts as stale).
- **Meter scaling** sensor: the scaling in use and whether it came from the meter or the defaults (see below).
- **Capture message examples** switch: logs the full hex of the first frame of each kind (for reporting new kinds).

### Changed
- **Gas power** is now the meter's own half-hour gas sample in W (Get Sampled Data Response, Metering cmd 0x07), the same "30 minute average" the Trio shows, instead of an estimate from how far the reading moves.

### Meters
- **Meter scaling from the meters themselves.** Readings use each meter's own multiplier/divisor (Metering 0x0301/0x0302) and costs its currency scaling (Prepayment 0x0502) instead of a fixed /1000 and /100000. They're sent at IHD start-up and about hourly, and saved to flash. Sanity limits: unit kWh (elec) / m³ (gas), multiplier 1–1000, divisor 1–1,000,000, currency scaling 0x01 (the only code confirmed so far). Anything else is rejected, the defaults are used and the Meter scaling sensor starts "CHECK SCALING". The defaults are `substitutions` at the top of `geo-trio-tap.yaml` (`elec_divisor`, `gas_divisor`, `cost_divisor`). Until a meter's scaling has been seen once, its readings wait up to 3 minutes after boot so wrongly scaled first values don't reach the Energy dashboard. Assumption: the gas kWh figures (0x0Cxx) use the same divisor as m³.
- **Gas on endpoint 2 or 3.** Most installs get the gas meter's readings on endpoint 3 (endpoint 2 = gas tariff only), but some get them on endpoint 2. The firmware uses whichever sends gas readings first after boot (logged as `Gas meter data on endpoint N`) and ignores the other. Gas tariff is accepted from either. Electricity stays on endpoint 1; SMETS1 layouts aren't supported.

### Tariff handling
- **Custom tariffs**, for suppliers that bill a tariff the meter doesn't have (e.g. an EV time-of-use tariff left off the meter): "Electricity tariff" = Meter / Custom single rate / Custom time-of-use (off-peak window may cross midnight), "Gas tariff" = Meter / Custom single rate. Prices, off-peak times and a "Bill period start day" are set in Home Assistant (first values from `substitutions`). On a custom tariff the tap prices the meter's kWh itself: cost today/yesterday/week/month/bill to date, the running total, unit rate and price tier. Default Meter, so nothing changes unless you choose one. The custom prices are also the fallback before the meter's tariff arrives, instead of fixed defaults.
- **Tariff source** shows each fuel's source when a custom tariff is in use, e.g. `Elec: custom time-of-use | Gas: meter`.
- **Future-tariff guard:** Price commands are applied only once their start time has passed; empty slots (start 0xFFFFFFFF) are ignored; a future tariff is logged once in advance.

### Security
- **Encrypted OTA** using the API key, instead of a separate OTA password.
- **Local web page** with digest login (web OTA disabled).

### Documentation
- `trio_known.h` commented: every message kind explained, the endpoint/cluster map from the meters' own descriptors, and what's known about the non-data serial message types (0x8023 = network discovery replies, 0x802A = send failed/no ACK, 0x0072/0x800A = start-up handshake, 0x0514/0x8073/0x8024 = rescan, rejoin attempts and join result, ...).
- `dashboard/`: an example Home Assistant dashboard for these sensors (stale sensors shown as "Electricity readings" / "Gas readings").

## Upstream releases

The original project's own changelog, kept for reference.

### 2026-11-09

- **Firmware: decoder fix.** The Smart Energy marker (`01 09`) is now searched for from byte 9, where it always is. Previously the checksum and status bytes could match by coincidence and mis-file a normal reading as a new message kind. Same fix in `tools/decode_log.py`.
- **Firmware: Gas power** (kW) sensor, estimated from how far the gas reading moves between the meter's half-hourly reports. Drops to 0 after 40 minutes with no gas. Use it with `Gas unit rate` for gas cost per hour.
- **Firmware: live electricity power every reading** (~10 s) again, rather than a 30-second average, so it keeps pace with the IHD.
- **Docs: quick-start section** at the top of the README.
- **Docs: solar export confirmed** by [issue #1](https://github.com/gaza1994/Geo-Trio-ii-tap/issues/1): attribute 0x0001, and live power goes negative while exporting.

### 2026-11-07

- First publication.
