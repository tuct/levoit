#pragma once

#include <atomic>
#include <cstdint>
#include <deque>
#include <vector>

#include "esphome/core/component.h"

#include <driver/uart.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "frame_splitter.h"

namespace esphome
{
namespace uart_listener
{

// Receives the two UART lines between a Levoit MCU and its Wi-Fi module,
// RX only, and logs each frame with its start time in microseconds since
// the listener started:
//   <boot id> <line no> <time us> <M|E> <F|P|R|S> <hex bytes>
// M = MCU TX (MCU->ESP), E = ESP TX (ESP->MCU). S is the line that says the
// UARTs are ready. The line number counts every line the listener made, so a
// gap shows a lost line. The boot id is new at each start.
//
// Every line also goes into a history of history_size bytes. When an API
// client subscribes to the logs, the listener logs the history again from its
// oldest line, so a recorder that connects late still gets the lines since
// the start. The boot id and line number let it drop the lines it has.
class UartListener : public Component
{
  public:
    void set_pins(int mcu_tx_pin, int esp_tx_pin)
    {
        pins_[0] = mcu_tx_pin;
        pins_[1] = esp_tx_pin;
    }
    void set_baud_rate(uint32_t baud) { baud_ = baud; }
    void set_frame_gap_us(uint32_t gap_us) { gap_us_ = gap_us; }
    void set_history_size(uint32_t bytes) { history_size_ = bytes; }

    void setup() override;
    void loop() override;
    void dump_config() override;
    float get_setup_priority() const override { return setup_priority::BUS; }

    struct Line
    {
        uint32_t no;
        int64_t t_us;
        char dir;
        char kind;
        uint16_t len;
        uint8_t data[FrameSplitter::MAX_BYTES];
    };

    struct Channel
    {
        UartListener *parent;
        uart_port_t port;
        QueueHandle_t events;
        char dir;
        FrameSplitter splitter;
        uint32_t errors;
    };

  protected:
    static void task_(void *arg);
    void run_(Channel &ch);
    void put_(Channel &ch, char kind, int64_t t_us, const uint8_t *data, size_t len);

    struct Record
    {
        uint32_t no;
        int64_t t_us;
        char dir;
        char kind;
        std::vector<uint8_t> data;
    };
    void keep_(Record &&r);
    void log_(const Record &r);
    uint8_t log_subscribers_() const;

    int pins_[2]{-1, -1};
    uint32_t baud_{115200};
    uint32_t gap_us_{5000};
    bool ok_{false};
    Channel ch_[2]{};
    QueueHandle_t lines_{nullptr};
    std::atomic<uint32_t> next_no_{0};
    std::atomic<uint32_t> dropped_{0};
    uint32_t reported_dropped_{0};
    uint32_t reported_errors_[2]{0, 0};
    char hex_[FrameSplitter::MAX_BYTES * 3 + 1];
    Line out_;
    uint32_t history_size_{65536};
    std::deque<Record> history_;
    size_t history_bytes_{0};
    size_t cursor_{0};  // the next history line to log
    uint8_t subscribers_{0};
    uint32_t last_loop_ms_{0};
    uint32_t replay_credit_ms_{0};
    uint16_t boot_id_{0};
};

}  // namespace uart_listener
}  // namespace esphome
