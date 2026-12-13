#pragma once

#include <furi.h>
#include <furi_hal.h>
#include <furi_hal_bt.h>
#include "helpers/ble_serial.h"
#include <bt/bt_service/bt.h>
#include <gui/gui.h>
#include <gui/elements.h>
#include <notification/notification_messages.h>
#include <input/input.h>
#include <storage/storage.h>

#include "views/bars_view.h"
#include "views/connect_view.h"
#include "views/dashboard_view.h"
#include "views/status_view.h"

#define TAG                   "PCMonitor"
#define BT_SERIAL_BUFFER_SIZE 128

#define SCREEN_HEIGHT 64
#define LINE_HEIGHT   11

#define BAR_X     30
#define BAR_WIDTH 97

// How many past samples (1 per second) are kept for the CPU/GPU graphs.
// Matches the inner width of a dashboard tile: one pixel column per second.
#define HISTORY_SIZE 55

// Value the backend sends when a network speed is not available
#define NET_SPEED_UNAVAILABLE 0xFFFF

typedef enum {
    BtStateChecking,
    BtStateInactive,
    BtStateWaiting,
    BtStateRecieving,
    BtStateNoData,
    BtStateLost
} BtState;

typedef enum {
    ViewModeDashboard, // 2x2 tiles: CPU, GPU, RAM, NET
    ViewModeBars, // classic list of progress bars
    ViewModeCount
} ViewMode;

#pragma pack(push, 1)
typedef struct {
    uint8_t cpu_usage;
    uint16_t ram_max;
    uint8_t ram_usage;
    char ram_unit[3];
    // Added in 1.3.0 in the spare last byte of the old 4-byte unit text.
    // Whole °C, 0 = not available (old backends always sent 0 here).
    uint8_t cpu_temp;
    uint8_t gpu_usage;
    uint16_t vram_max;
    uint8_t vram_usage;
    char vram_unit[3];
    uint8_t gpu_temp;
    // Added in 1.2.0. Packed speed: top 2 bits = unit (0 KB/s, 1 MB/s, 2 GB/s),
    // low 14 bits = value * 10. 0xFFFF = not available.
    uint16_t net_rx;
    uint16_t net_tx;
} DataStruct;
#pragma pack(pop)

// Size of the packet sent by backends before network stats were added.
// Still accepted so an old backend keeps working with this app.
#define DATA_STRUCT_LEGACY_SIZE offsetof(DataStruct, net_rx)

typedef struct {
    Bt* bt;
    Gui* gui;
    ViewPort* view_port;
    FuriMutex* app_mutex;
    FuriMessageQueue* event_queue;
    NotificationApp* notification;
    FuriHalBleProfileBase* ble_serial_profile;

    BtState bt_state;
    DataStruct data;
    uint8_t lines_count;
    uint32_t last_packet;

    ViewMode view_mode;
    // Ring buffers with the last HISTORY_SIZE readings, used for graphs
    uint8_t cpu_history[HISTORY_SIZE];
    uint8_t gpu_history[HISTORY_SIZE];
    uint8_t history_pos; // index where the next sample will be written
    uint8_t history_len; // how many samples are filled so far
} PcMonitorApp;
