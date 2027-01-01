#pragma once

#include <atomic>
#include <cstdint>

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
// RX only, and logs each frame with its start time in microseconds:
//   <line no> <time us> <M|E> <F|P|R> <hex bytes>
// M = MCU TX (MCU->ESP), E = ESP TX (ESP->MCU). The line number counts every
// line the listener made, so a gap shows a lost line.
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
};

}  // namespace uart_listener
}  // namespace esphome
