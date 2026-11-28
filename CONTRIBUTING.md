# Contributing to HopTalk

Thanks for helping improve HopTalk. This firmware connects a phone app to LoRa, so changes to the packet format or BLE commands can affect the app and every other HopTalk node.

## Before you start

- For a small fix or documentation change, you can open a pull request directly.
- For a new feature or a change to the BLE or LoRa packet format, open an issue first. Describe the problem and proposed change so we can agree on the approach before code is written.
- Check open issues and pull requests to avoid duplicating work.

## Make a change

1. Fork the repository and create a branch for your change. Names like `fix/queue-limit`, `feature/packet-ack`, or `docs/wiring-guide` make the purpose clear.
2. Keep the change focused. Update the README if a setting, packet field, wiring detail, or user-visible behavior changes.
3. Build the firmware with PlatformIO:

   ```sh
   pio run
   ```

4. If you tested with hardware, include the ESP32 board, LoRa module, wiring, and result in the pull request. If you could not test hardware, say so.

## Open a pull request

In the pull request description, explain:

- What changed and why.
- How you checked it, including build output or hardware results when available.
- Whether the change affects the phone app, packet format, or compatibility with existing nodes.

Do not commit passwords, private keys, or other secrets. Send changes through a branch and pull request; do not push directly to `main`.

## License

Contributions are intended to be distributed under this repository's GNU GPL version 3 license. By submitting a contribution, you confirm that you have the right to share it under that license.
