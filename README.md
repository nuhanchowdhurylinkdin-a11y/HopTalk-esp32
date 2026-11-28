# HopTalk ESP32 LoRa Gateway

One member's phone connects to an ESP32 over Bluetooth Low Energy (BLE). The app keeps the group conversation together; the connected phone acts as that group's bridge to 433 MHz LoRa. The ESP32 sends and receives group packets, and can relay packets for other groups too.

## Quick wiring

This firmware is set up for an ESP32-S / ESP-WROOM-32 development board and an AI-Thinker RA-02 SX1278 433 MHz module. Connect the antenna before powering the radio.

| RA-02 pin | ESP32 GPIO / pin | Notes |
| --- | --- | --- |
| VCC | 3V3 | 3.3 V only. Never connect to 5 V. |
| GND | GND | Grounds must be connected. |
| NSS / CS | GPIO 5 | Chip select, set in `ProjectConfig.h`. |
| SCK | GPIO 18 | SPI clock. |
| MISO | GPIO 19 | SPI data from the radio. |
| MOSI | GPIO 23 | SPI data to the radio. |
| RST | GPIO 14 | Radio reset. |
| DIO0 | GPIO 26 | Radio packet interrupt/status pin. |
| DIO1, DIO2 | Not connected | Not used by this firmware. |

Use the GPIO numbers printed on the ESP32 board, not the physical pin position. Generic 38-pin boards can have different layouts. The ESP32's usual VSPI pins are GPIO 18, 19, 23, and 5; this firmware sets GPIO 5 as CS and uses the default SPI pins for the others. See the [ESP32 datasheet](https://documentation.espressif.com/esp32_datasheet_en.html).

The RA-02 is a 3.3 V module and can draw up to about 105 mA while transmitting. If the ESP32 resets or the radio behaves inconsistently, use a stable 3.3 V supply that can handle the radio's current and connect its ground to ESP32 ground. Do not transmit without an antenna connected. See the [AI-Thinker RA-02 specifications](https://docs.ai-thinker.com/en/Ra-02/index.html).

Hardware references: [ESP-32S board listing](https://store.roboticsbd.com/development-boards/1820-esp-32s-esp-wroom-32-development-board-38p-nodemcu-robotics-bangladesh.html) · [RA-02 module listing](https://www.bdtronics.com/sx1278-lora-module-433mhz-10km-ra-02-wireless-module.html)

## What happens to a message

### Sending a group message

```mermaid
flowchart TD
    subgraph Group[HopTalk app group]
        P1[Phone 1]
        P2[Phone 2]
        P3[Phone 3]
        PN[Other members]
    end
    Group --> App[App encrypts the group message]
    App --> Gateway[One member's phone connected to the module]
    Gateway -->|BLE| Module[One ESP32 with LoRa module]
    Module --> Queue[Outgoing message queue]
    Queue --> Radio[LoRa transmission]
    Radio --> Other[Other LoRa modules and groups]
```

The phones are members of one group in the app. They do not each need a BLE connection to the ESP32. One member's phone connects to the module and serves as the group's gateway: the app sends that phone the encrypted group packet, the phone writes it to the ESP32 over BLE, and the module sends it over LoRa. In the other direction, the module sends a packet to the gateway phone, and the app makes it available to the group. Keep the gateway phone connected while the group is using that module.

The ESP32 firmware only sees its connected phone and packet bytes. It does not manage group membership or encryption keys. The BLE connection is between one gateway phone and one module; the app handles sharing the conversation with the rest of the group.

Both phone-originated messages and packets being relayed use the same outgoing queue. `LoRaRelay::handleTransmit()` sends the oldest queued packet. The radio is half-duplex, so it switches between listening and sending.

### Receiving or relaying a LoRa message

```mermaid
flowchart TD
    Other[Other LoRa modules and groups] --> Radio[LoRa packet received]
    Radio --> Module[ESP32 checks the packet]
    Module --> Check{Receiver ID in this group's user list?}
    Check -->|Yes| Gateway[Connected member phone]
    Gateway --> App[App shares the encrypted message with the group]
    App --> Members[Group members see the message]
    Check -->|No| Queue[Outgoing message queue]
    Queue --> Relay[ESP32 relays it over LoRa]
```

When a received packet's destination ID is in this board's active user list, the firmware sends the packet to the connected phone over BLE. If the destination is not in that list, the firmware queues the packet for relay. The firmware does not choose a route or know how many other boards are ahead; it simply relays supported packets.

## Build and upload

This is a PlatformIO project. Open the project folder in VS Code with the PlatformIO extension, connect the ESP32 by USB, then run:

```sh
pio run
pio run -t upload
pio device monitor
```

The project targets `esp32dev` with the Arduino framework. PlatformIO installs the LoRa library listed in `platformio.ini`.

At startup, the serial monitor should show `LoRa init OK`, then BLE initialization and advertising messages. If it prints `LoRa init FAILED`, check the RA-02 power, ground, SPI wiring, reset, and antenna connection.

### Make one merged firmware file

First build the project with `pio run`. For this `esp32dev` configuration, the merged image uses a 4 MB flash, DIO mode, the `huge_app.csv` partition table, and the app image at `0x10000`:

```sh
~/.platformio/packages/tool-esptool/esptool --chip esp32 merge-bin \
  --flash-mode dio --flash-size 4MB --target-offset 0x0 --pad-to-size 4MB \
  -o firmware_merged.bin \
  0x1000 .pio/build/esp32dev/bootloader.bin \
  0x8000 .pio/build/esp32dev/partitions.bin \
  0xe000 ~/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin \
  0x10000 .pio/build/esp32dev/firmware.bin
```

This command uses the esptool v5 bundled with PlatformIO on macOS. It creates `firmware_merged.bin` in the project folder. The 4 MB setting matches the `esp32dev` board definition; check the actual board's flash size if using a different ESP32 board.

## BLE interface

The device advertises as `HopTalk-GW` and provides one BLE service:

| Purpose | UUID | Properties |
| --- | --- | --- |
| Service | `BE28A6AE-FE7A-4394-8858-F48BD1D62026` | — |
| Phone to ESP32 (RX) | `4AF882CE-9582-4515-BEAB-1941400E169B` | Write, Write Without Response |
| ESP32 to phone (TX) | `718CEFEA-4CE7-4A32-BC46-8C24BC97BD7E` | Notify |

The gateway phone app must enable notifications on TX to receive messages. The firmware keeps the user list in RAM, so the app should send its user-ID snapshot after connecting or after the ESP32 restarts. The app encrypts message content before sending; the firmware does not decrypt it.

### User ID commands

IDs are 16 hexadecimal characters, representing 8 bytes. The firmware supports these writes to RX:

| Write | Meaning |
| --- | --- |
| One byte `0xF0` | Start a full user-list snapshot and clear the temporary list. |
| 16 ASCII hex characters | Add one ID to the temporary list while a snapshot is in progress. |
| One byte `0xF1` | Replace the active list with the completed snapshot. |
| `0xA1` followed by 16 ASCII hex characters | Add one ID to the active list. |
| `0xA2` followed by 16 ASCII hex characters | Remove one ID from the active list. |

The snapshot is staged first, then applied as a whole when `0xF1` arrives. This avoids replacing the active list with an incomplete snapshot.

### Packet bytes used by this firmware

The firmware treats the packet as opaque bytes except for a few checks:

| Byte position | Firmware use |
| --- | --- |
| `0` | Must be `0x01` or `0x02` for the firmware to accept the packet. |
| `1–16` | Not interpreted by this firmware. |
| `17–24` | 8-byte receiver ID. |
| `25` onward | Not interpreted by this firmware. |

Accepted packets are 25 to 200 bytes long. The phone app and any other HopTalk nodes must use the same byte layout and LoRa settings.

## Relay loop protection and limits

There is no message ID in the packet format used here. To suppress loops, `PacketManager` compares the complete packet bytes and remembers up to 100 distinct packets for two minutes. A byte-for-byte repeat during that time is ignored. This also means that two legitimate messages with identical bytes sent within two minutes will look like a duplicate.

The configured outgoing queue limit is 800 packets, subject to available RAM. The duplicate cache holds at most 100 packets; when either limit is reached, new packets can be dropped. The queue and cache are in RAM and are cleared when the ESP32 restarts. They are not offline storage.

The LoRa settings currently in `LoRaRelay.cpp` are 433 MHz, spreading factor 7, 125 kHz bandwidth, coding rate 4/5, and CRC enabled. Before each send the firmware checks RSSI and backs off briefly when the channel looks busy. It still sends after the retry limit, so this is a simple collision-reduction step, not a guarantee that packets will not collide.

The packet format has no hop count or time-to-live field. Duplicate suppression reduces repeated forwarding for two minutes, but it is not a full routing protocol. Test with multiple boards before relying on it for important messages. A packet addressed to a local user is sent to the phone only when a phone is connected; the firmware does not save that message for later delivery.

## How many people can use it?

The firmware does not impose a 40-user limit. User IDs are held in a dynamic list, and there is no `MAX_USERS` setting. The original design target was 40 users, but this repository has no measured test that proves a maximum group size. The 100-packet duplicate cache and 800-packet queue are packet limits, not user limits. A group does not need one LoRa module per phone; one member's connected gateway phone can bridge the group's messages through a module.

That user count means registered IDs the module can route for. It does not mean 40 phones connect to the module over BLE. The group app connects its traffic through the one phone currently acting as the BLE gateway.

The number of IDs the board can keep is not the same as the number of people the radio network can serve well. Radio capacity depends on how often people send messages, packet size, number of relays, distance, interference, and how many boards transmit at once. Treat 40 as the current design target, not a verified network capacity. To set a larger supported number, test with the actual app and several boards while measuring delivery rate, delay, queue drops, and free heap.

The product listing's “10 km” is an advertised radio range, not a guaranteed distance for this project. Antennas, board placement, buildings, terrain, interference, and local radio rules all affect the usable range.

## Code map

| File | Responsibility |
| --- | --- |
| `src/main.cpp` | Creates the components and runs the main loop. |
| `src/BleGateway.cpp` | BLE service, connection callbacks, and phone packet handling. |
| `src/UserRegistry.cpp` | Snapshot and add/remove commands for user IDs. |
| `src/PacketManager.cpp` | Outgoing FIFO queue and two-minute duplicate cache. |
| `src/LoRaRelay.cpp` | LoRa setup, receive, local delivery, relay, and transmit. |
| `include/ProjectConfig.h` | UUIDs, GPIO assignments, packet sizes, and queue/cache limits. |
| Other `include/*.h` files | Class declarations shared by the source files. |

For a small change, start with the file that owns that job. For example, change a radio pin in `ProjectConfig.h`; change duplicate retention in `ProjectConfig.h` and `PacketManager.cpp`; change receiver-ID handling in `UserRegistry.cpp` or `LoRaRelay.cpp`.

## Current project limits

- Message content is encrypted by the phone app before it reaches this firmware. The ESP32 does not decrypt or change that content. The packet type at byte 0 and receiver ID at bytes 17–24 remain readable because the firmware needs them to accept and route packets. CRC can detect some transmission errors, but it does not prove who sent a packet.
- BLE pairing or authentication is not configured here.
- The maximum user count, real-world range, and delivery rate have not been measured in this repository.
- Use only radio frequencies and transmit settings allowed where the device will operate.

## Contributions

A useful pull request should explain what changed, why it changed, and how it was checked. Keep packet-format changes compatible with the phone app and other nodes, or document the migration needed by both. Include build output or hardware test notes when available.

## License

This project is licensed under **GNU GPL version 3 only** (`GPL-3.0-only`). The full license is in [`LICENSE`](LICENSE).

If someone distributes this firmware or a modified/combined version that is covered by the GPL, they must keep that covered work under GPLv3 and provide its corresponding source code. People may still modify and use it privately without publishing those changes. The GPL does not automatically cover an independent app just because it communicates with this firmware; how separately written or combined software is treated depends on how it is built.

The LoRa library and other third-party components keep their own licenses. See the [GNU GPL FAQ](https://www.gnu.org/licenses/gpl-faq.html) for the official explanation of private changes and source-sharing requirements.
