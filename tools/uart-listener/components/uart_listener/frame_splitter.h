#pragma once

// Splits the byte stream of one UART line into Levoit frames:
// A5, type, sequence, length (LE16), checksum, then <length> payload bytes.
// Bytes outside a frame come out as RAW. A frame that a pause cuts off comes
// out as PARTIAL. No checksum check here: the recorder does that on the PC.
// Plain C++, no ESP-IDF, so a host test can build it.

#include <cstddef>
#include <cstdint>

namespace esphome
{
namespace uart_listener
{

class FrameSplitter
{
  public:
    static constexpr size_t MAX_BYTES = 512;
    static constexpr uint8_t START = 0xA5;
    static constexpr size_t HEADER = 6;

    enum Kind : char
    {
        FRAME = 'F',
        PARTIAL = 'P',
        RAW = 'R',
    };

    void set_gap_us(int64_t gap_us) { gap_us_ = gap_us; }

    // t_us is the start time of the byte. emit(kind, start_us, data, len).
    template <typename Emit> void feed(uint8_t b, int64_t t_us, Emit &&emit)
    {
        if (n_ > 0 && t_us - last_us_ > gap_us_)
            flush(emit);
        last_us_ = t_us;
        push_(b, t_us, emit);
    }

    // Emit what is pending, for example after a pause.
    template <typename Emit> void flush(Emit &&emit)
    {
        if (n_ == 0)
            return;
        emit(in_frame_ ? PARTIAL : RAW, start_us_, buf_, n_);
        n_ = 0;
    }

    bool pending() const { return n_ > 0; }
    int64_t last_us() const { return last_us_; }

  private:
    template <typename Emit> void push_(uint8_t b, int64_t t_us, Emit &emit)
    {
        if (n_ > 0 && !in_frame_ && b == START)
            flush(emit);  // raw bytes end where a frame starts
        if (n_ == 0)
        {
            start_us_ = t_us;
            in_frame_ = (b == START);
        }
        buf_[n_++] = b;
        if (!in_frame_)
        {
            if (n_ == MAX_BYTES)
                flush(emit);
            return;
        }
        if (n_ == 5)
        {
            need_ = HEADER + (size_t) (buf_[3] | (buf_[4] << 8));
            if (need_ > MAX_BYTES)
            {
                resync_(emit);
                return;
            }
        }
        if (n_ >= HEADER && n_ == need_)
        {
            emit(FRAME, start_us_, buf_, n_);
            n_ = 0;
        }
    }

    // The length cannot be a frame: give the A5 out as RAW and look for the
    // next A5 in the bytes after it.
    template <typename Emit> void resync_(Emit &emit)
    {
        uint8_t rest[4];
        int64_t t0 = start_us_;
        size_t m = n_ - 1;
        for (size_t i = 0; i < m; i++)
            rest[i] = buf_[i + 1];
        in_frame_ = false;
        n_ = 1;
        emit(RAW, t0, buf_, 1);
        n_ = 0;
        // The byte times inside the header are not kept; the first byte's
        // time is close enough for bytes that are not a frame.
        for (size_t i = 0; i < m; i++)
            push_(rest[i], t0, emit);
    }

    uint8_t buf_[MAX_BYTES];
    size_t n_{0};
    size_t need_{0};
    bool in_frame_{false};
    int64_t start_us_{0};
    int64_t last_us_{0};
    int64_t gap_us_{5000};
};

}  // namespace uart_listener
}  // namespace esphome
