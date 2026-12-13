# PC Monitor
Flipper Application for monitoring PC resources

**[A backend running on your PC is required](https://github.com/TheSainEyereg/flipper-pc-monitor-backend/releases)**

## Screens
Press **OK**, **Left** or **Right** to switch screens.

| Dashboard | Bars |
|---|---|
| ![dashboard](screenshots/dashboard.png) | ![bars](screenshots/bars.png) |

## Protocol
The backend writes one packed little-endian struct per second (see `DataStruct` in `pc_monitor.h`).
Network speeds were appended at the end (20 bytes total, fits one default BLE packet);
the older 16-byte packet is still accepted.

Many thanks to [Willy-JL](https://github.com/Willy-JL) for implementing BLE Serial for the new firmware and bringing the app back to life