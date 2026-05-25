# nodeMCU-airCon

NodeMCU/ESP8266 IR controller for an Electra-compatible air conditioner, wired into the ST_Anything/HubDuino style SmartThings or Hubitat ecosystem.

The sketch exposes a single ST_Anything executor called `ac1`. Commands sent from the hub are translated into Electra AC IR packets using `IRremoteESP8266`, and the executor remembers the last requested mode, setpoint, and fan speed so that turning the AC back on restores the full current configuration.

## What is included

- `ST_Anything_ElectraAC/` - Arduino library containing the custom `EX_ElectraAC` executor.
- `ST_Anything_ElectraAC_ESP8266WiFi_CON/` - NodeMCU ESP8266 sketch that connects the executor to Wi-Fi and the hub.
- `ST_Anything_ElectraAC/extras/Electra_AC_Ethernet.device.groovy` - SmartThings/Hubitat-style Groovy device handler.
- `HubDuinoElectraACEthernet.php` - PHP device integration for a HubDuino/Home API environment.

## Hardware

- NodeMCU ESP8266 board.
- IR LED/transmitter circuit connected to `D2` by default.
- Electra-compatible air conditioner supported by `IRremoteESP8266`'s `sendElectraAC` protocol.
- SmartThings, Hubitat, or a compatible HubDuino bridge capable of sending LAN commands to the ESP8266.

## Dependencies

Install these Arduino libraries before compiling the sketch:

- `IRremoteESP8266`
- `ST_Anything`
- `SmartThingsESP8266WiFi`

The library metadata in `ST_Anything_ElectraAC/library.properties` also declares the Arduino-side dependencies.

## Firmware setup

1. Copy or install `ST_Anything_ElectraAC/` into your Arduino libraries folder.
2. Open `ST_Anything_ElectraAC_ESP8266WiFi_CON/ST_Anything_ElectraAC_ESP8266WiFi_CON.ino`.
3. Set your Wi-Fi SSID and password:

   ```cpp
   String str_ssid = "your-wifi-name";
   String str_password = "your-wifi-password";
   ```

4. Update the static network settings for your LAN:

   ```cpp
   IPAddress ip(192, 168, 1, 44);
   IPAddress gateway(192, 168, 1, 1);
   IPAddress subnet(255, 255, 255, 0);
   IPAddress dnsserver(192, 168, 1, 1);
   IPAddress hubIp(192, 168, 1, 10);
   ```

5. Confirm the IR output pin:

   ```cpp
   #define PIN_IR_SEND D2
   ```

6. Upload the sketch to the NodeMCU.

## Commands

The executor name defaults to `ac1`. Supported commands are:

```text
ac1 on
ac1 off
ac1 refresh
ac1 cool_20_low
ac1 heat_22_high
ac1 set cool 20 low
ac1 mode cool
ac1 mode heat
ac1 temp 21
ac1 fan low
ac1 fan mid
ac1 fan high
```

Temperatures are clamped to the supported range of 16-32°C. Fan speeds are `low`, `mid`, and `high`; `medium` is accepted by the parser as an alias for `mid`.

## Hub integration

### Groovy handler

Use `ST_Anything_ElectraAC/extras/Electra_AC_Ethernet.device.groovy` as the hub device handler/driver where Groovy LAN handlers are supported.

Configure these preferences on the device:

- `Arduino IP Address` - the ESP8266 IP address.
- `Arduino Port` - the sketch HTTP server port, `8090` by default.
- `Arduino MAC Addr / DNI` - the hub device network id.
- `ST_Anything executor name` - `ac1` unless changed in the sketch.

### PHP integration

`HubDuinoElectraACEthernet.php` is intended for a PHP-based HubDuino/Home API runtime that provides functions such as `sendEvent`, `DevicesAPI_CurrentState`, and `Grafana_Loki_Log`.

The public version expects local details to come from device `System` settings or globals:

- `System.IP` - NodeMCU IP address.
- `System.stAnythingName` - executor name, default `ac1`.
- `System.hubitatApiBaseUrl` or `$GLOBALS["HubitatApiBaseUrl"]` - base Maker API URL, for example `http://hubitat.local/apps/api/123`.
- `$GLOBALS["HubitatApiKey"]` - Hubitat Maker API access token.
- `System.firmwareDeployUrl` or `$GLOBALS["FirmwareDeployUrl"]` - optional firmware deployment endpoint.
- `System.firmwareDeployPass` or `$GLOBALS["FirmwareDeployPass"]` - optional firmware deployment password.

## Public repo checklist

Before publishing a fork or deploying from a public repository:

- Do not commit real Wi-Fi SSIDs or passwords.
- Do not commit Hubitat Maker API access tokens.
- Do not commit firmware deployment passwords.
- Prefer private LAN example addresses such as `192.168.x.x`, `10.x.x.x`, or `172.16-31.x.x`.
- Remove tracked `.DS_Store` files from git history/index if they have already been committed.

## Notes

- The current sketch uses Hubitat port `39501`. Switch to SmartThings port `39500` in the sketch if that matches your hub.
- The AC power state and configuration are reported back as ST_Anything smart strings such as `ac1 on`, `ac1Config cool_20_low`, `ac1Mode cool`, `ac1Temp 20`, and `ac1Fan low`.
