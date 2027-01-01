#include "uart_listener.h"

#include <cinttypes>
#include <cstring>

#include "esphome/core/defines.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

#ifdef USE_API
#include "esphome/components/api/api_server.h"
#endif

#include <esp_random.h>
#include <esp_timer.h>
#include <soc/soc_caps.h>

namespace esphome
{
namespace uart_listener
{

static const char *const TAG = "uart_listener";

// The logger keeps its own port (USB on the ESP32-C3/S3, UART0 on the ESP32).
#if SOC_UART_HP_NUM >= 3
static const uart_port_t PORTS[2] = {UART_NUM_1, UART_NUM_2};
#else
static const uart_port_t PORTS[2] = {UART_NUM_1, UART_NUM_0};
#endif

static const int RX_BUFFER = 4096;
static const int EVENT_QUEUE = 32;
static const int LINE_QUEUE = 24;
// An RX event comes after this many idle byte times, or when the FIFO holds
// FULL_THRESHOLD bytes. The byte times are counted back from the event.
static const uint8_t RX_TIMEOUT_BYTES = 2;
static const int FULL_THRESHOLD = 100;
// The history is replayed at REPLAY_LINES_PER_S at most, so the API's log
// stream keeps up: at approximately 160 lines/s it dropped blocks of 26 and 39
// lines of a full history (approximately 700 lines). A backlog of LIVE_BACKLOG
// lines or less is live traffic and goes out at once.
static const uint32_t REPLAY_LINES_PER_S = 50;
static const uint32_t REPLAY_MS_PER_LINE = 1000 / REPLAY_LINES_PER_S;
static const size_t LIVE_BACKLOG = 8;
static const uint32_t REPLAY_BURST = 4;  // lines at most in one loop()
// Bytes a history line costs besides its data (the record and the deque).
static const size_t RECORD_OVERHEAD = sizeof(int64_t) * 4;

void UartListener::setup()
{
    boot_id_ = (uint16_t) (esp_random() & 0xFFFF);
    lines_ = xQueueCreate(LINE_QUEUE, sizeof(Line));
    if (lines_ == nullptr)
    {
        ESP_LOGE(TAG, "No memory for the line queue");
        mark_failed();
        return;
    }
    const char dirs[2] = {'M', 'E'};
    for (int i = 0; i < 2; i++)
    {
        Channel &ch = ch_[i];
        ch.parent = this;
        ch.port = PORTS[i];
        ch.dir = dirs[i];
        ch.splitter.set_gap_us(gap_us_);
        uart_config_t cfg{};
        cfg.baud_rate = (int) baud_;
        cfg.data_bits = UART_DATA_8_BITS;
        cfg.parity = UART_PARITY_DISABLE;
        cfg.stop_bits = UART_STOP_BITS_1;
        cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
        cfg.source_clk = UART_SCLK_DEFAULT;
        esp_err_t err = uart_driver_install(ch.port, RX_BUFFER, 0, EVENT_QUEUE, &ch.events, 0);
        if (err == ESP_OK)
            err = uart_param_config(ch.port, &cfg);
        // RX only: no TX pin, so the listener never drives a line.
        if (err == ESP_OK)
            err = uart_set_pin(ch.port, UART_PIN_NO_CHANGE, pins_[i], UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
        if (err == ESP_OK)
            err = uart_set_rx_timeout(ch.port, RX_TIMEOUT_BYTES);
        if (err == ESP_OK)
            err = uart_set_rx_full_threshold(ch.port, FULL_THRESHOLD);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "UART%d on GPIO%d: %s", (int) ch.port, pins_[i], esp_err_to_name(err));
            mark_failed();
            return;
        }
    }
    // The first line of each start: the time at which both UARTs receive.
    // Stored before the receive tasks start, so it is line 0.
    keep_(Record{next_no_.fetch_add(1), esp_timer_get_time(), 'M', 'S', {}});
    for (int i = 0; i < 2; i++)
    {
        if (xTaskCreate(task_, i == 0 ? "listen_mcu" : "listen_esp", 4096, &ch_[i], 12, nullptr) != pdPASS)
        {
            ESP_LOGE(TAG, "No memory for the receive task");
            mark_failed();
            return;
        }
    }
    ok_ = true;
}

void UartListener::task_(void *arg)
{
    Channel *ch = static_cast<Channel *>(arg);
    ch->parent->run_(*ch);
}

void UartListener::run_(Channel &ch)
{
    const int64_t byte_us_x1000 = (int64_t) 10 * 1000000 * 1000 / baud_;  // 10 bits per byte
    const TickType_t poll = pdMS_TO_TICKS(gap_us_ / 1000 + 1);
    uint8_t buf[FULL_THRESHOLD * 2];
    auto emit = [this, &ch](char kind, int64_t t, const uint8_t *d, size_t n) { put_(ch, kind, t, d, n); };
    for (;;)
    {
        uart_event_t ev;
        if (xQueueReceive(ch.events, &ev, poll) != pdTRUE)
        {
            if (ch.splitter.pending() && esp_timer_get_time() - ch.splitter.last_us() > (int64_t) gap_us_)
                ch.splitter.flush(emit);
            continue;
        }
        const int64_t now = esp_timer_get_time();
        switch (ev.type)
        {
        case UART_DATA:
        {
            size_t left = ev.size;
            // The end of the last byte: at the event, or the idle time before a timeout event.
            const int64_t end_x1000 = now * 1000 - (ev.timeout_flag ? RX_TIMEOUT_BYTES * byte_us_x1000 : 0);
            size_t done = 0;
            while (left > 0)
            {
                int got = uart_read_bytes(ch.port, buf, left < sizeof(buf) ? left : sizeof(buf), 0);
                if (got <= 0)
                    break;
                for (int i = 0; i < got; i++)
                {
                    const size_t from_end = ev.size - (done + i);  // this byte and the ones after it
                    const int64_t t = (end_x1000 - (int64_t) from_end * byte_us_x1000) / 1000;
                    ch.splitter.feed(buf[i], t, emit);
                }
                done += got;
                left -= got;
            }
            break;
        }
        case UART_FIFO_OVF:
        case UART_BUFFER_FULL:
            ch.errors++;
            ch.splitter.flush(emit);
            uart_flush_input(ch.port);
            xQueueReset(ch.events);
            break;
        case UART_FRAME_ERR:
        case UART_PARITY_ERR:
        case UART_BREAK:
            ch.errors++;
            break;
        default:
            break;
        }
    }
}

void UartListener::put_(Channel &ch, char kind, int64_t t_us, const uint8_t *data, size_t len)
{
    static Line line[2];  // one for each receive task, too large for its stack
    Line &l = line[&ch == &ch_[0] ? 0 : 1];
    l.no = next_no_.fetch_add(1);
    l.t_us = t_us;
    l.dir = ch.dir;
    l.kind = kind;
    l.len = (uint16_t) len;
    memcpy(l.data, data, len);
    if (xQueueSend(lines_, &l, 0) != pdTRUE)
        dropped_.fetch_add(1);
}

void UartListener::keep_(Record &&r)
{
    history_bytes_ += r.data.size() + RECORD_OVERHEAD;
    history_.push_back(std::move(r));
    while (history_bytes_ > history_size_ && history_.size() > 1)
    {
        history_bytes_ -= history_.front().data.size() + RECORD_OVERHEAD;
        history_.pop_front();
        if (cursor_ > 0)
            cursor_--;  // a line that was not logged yet is lost: the line numbers show it
    }
}

void UartListener::log_(const Record &r)
{
    static const char H[] = "0123456789ABCDEF";
    char *p = hex_;
    for (size_t i = 0; i < r.data.size(); i++)
    {
        if (i > 0)
            *p++ = ' ';
        *p++ = H[r.data[i] >> 4];
        *p++ = H[r.data[i] & 0x0F];
    }
    *p = '\0';
    ESP_LOGI(TAG, "%04X %" PRIu32 " %" PRId64 " %c %c %s", boot_id_, r.no, r.t_us, r.dir, r.kind, hex_);
}

uint8_t UartListener::log_subscribers_() const
{
    uint8_t n = 0;
#ifdef USE_API
    if (api::global_api_server != nullptr)
    {
        for (auto &client : api::global_api_server->active_clients())
            if (client->get_log_subscription_level() >= ESPHOME_LOG_LEVEL_INFO)
                n++;
    }
#endif
    return n;
}

void UartListener::loop()
{
    if (!ok_)
        return;
    while (xQueueReceive(lines_, &out_, 0) == pdTRUE)
        keep_(Record{out_.no, out_.t_us, out_.dir, out_.kind, std::vector<uint8_t>(out_.data, out_.data + out_.len)});

    // A new log client gets the history from its oldest line.
    const uint8_t subscribers = log_subscribers_();
    if (subscribers > subscribers_)
    {
        ESP_LOGI(TAG, "Log client connected: replay of %u history lines, approximately %u s",
                 (unsigned) history_.size(), (unsigned) (history_.size() / REPLAY_LINES_PER_S));
        cursor_ = 0;
    }
    subscribers_ = subscribers;

    const uint32_t now = millis();
    if (history_.size() - cursor_ <= LIVE_BACKLOG)
    {
        while (cursor_ < history_.size())
            log_(history_[cursor_++]);
        replay_credit_ms_ = 0;
    }
    else
    {
        // Replay: one line for each REPLAY_MS_PER_LINE since the last loop().
        replay_credit_ms_ += now - last_loop_ms_;
        if (replay_credit_ms_ > REPLAY_BURST * REPLAY_MS_PER_LINE)
            replay_credit_ms_ = REPLAY_BURST * REPLAY_MS_PER_LINE;
        while (cursor_ < history_.size() && replay_credit_ms_ >= REPLAY_MS_PER_LINE)
        {
            log_(history_[cursor_++]);
            replay_credit_ms_ -= REPLAY_MS_PER_LINE;
        }
    }
    last_loop_ms_ = now;

    const uint32_t dropped = dropped_.load();
    if (dropped != reported_dropped_)
    {
        ESP_LOGW(TAG, "Line queue full: %" PRIu32 " lines lost", dropped - reported_dropped_);
        reported_dropped_ = dropped;
    }
    for (int i = 0; i < 2; i++)
    {
        if (ch_[i].errors != reported_errors_[i])
        {
            ESP_LOGW(TAG, "%s: %" PRIu32 " receive errors", i == 0 ? "MCU TX" : "ESP TX",
                     ch_[i].errors - reported_errors_[i]);
            reported_errors_[i] = ch_[i].errors;
        }
    }
}

void UartListener::dump_config()
{
    ESP_LOGCONFIG(TAG, "UART listener (RX only):");
    ESP_LOGCONFIG(TAG, "  MCU TX: GPIO%d on UART%d", pins_[0], (int) PORTS[0]);
    ESP_LOGCONFIG(TAG, "  ESP TX: GPIO%d on UART%d", pins_[1], (int) PORTS[1]);
    ESP_LOGCONFIG(TAG, "  Baud rate: %" PRIu32 ", frame gap: %" PRIu32 " us", baud_, gap_us_);
    ESP_LOGCONFIG(TAG, "  History: %" PRIu32 " bytes, boot id %04X", history_size_, boot_id_);
}

}  // namespace uart_listener
}  // namespace esphome
