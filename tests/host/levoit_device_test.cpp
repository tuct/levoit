// The whole protocol core of components/levoit built without ESPHome, by a
// plain C++ compiler (.github/workflows/host-tests.yml): LevoitDevice, the
// frame parser, the decoders and builders of every model, driven through a
// fake platform and a fake host. What it proves: the core depends on nothing
// but the standard library, and captured frames decode to the state the host
// hears about. See docs/shared-core.md, step 3.
//
// It also carries the parser and ACK cases that lived in
// components/levoit/tests/test_uart_integrity.py, which compiled the parser
// by slicing levoit.cpp as text.
//
// No -I on the component folder, as in an ESPHome build (its VERSION file
// would shadow <version> on a case-insensitive file system).

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "../../components/levoit/levoit_device.h"
#include "../../components/levoit/levoit_message.h"
#include "../../components/levoit/superior_commands.h"
#include "../../components/levoit/oasismist_commands.h"
#include "../../components/levoit/classic300s_commands.h"
#include "../../components/levoit/neoclassic650s_commands.h"
#include "../../components/levoit/vital_commands.h"

using namespace levoit;

static int failures = 0;

#define CHECK(cond)                                                      \
  do {                                                                   \
    if (!(cond)) {                                                       \
      std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      failures++;                                                        \
    }                                                                    \
  } while (0)

using Bytes = std::vector<uint8_t>;

// "A5 22 D8 17 ..." as bytes
static Bytes hex(const char *text) {
  Bytes out;
  std::istringstream in(text);
  std::string tok;
  while (in >> tok)
    out.push_back(static_cast<uint8_t>(std::strtoul(tok.c_str(), nullptr, 16)));
  return out;
}

// A well-formed MCU push (0x22) with a payload of the given size, the
// Core 600S status type, as test_uart_integrity.py built it.
static Bytes frame(size_t payload) {
  Bytes f(10 + payload, 0);
  f[0] = 0xA5;
  f[1] = 0x22;
  f[3] = (payload + 4) & 255;
  f[4] = (payload + 4) >> 8;
  f[6] = 1;
  f[7] = 0x40;
  f[8] = 0x41;
  levoit_finalize_message(f, 7);
  return f;
}

struct FakePlatform : LevoitPlatform {
  std::vector<Bytes> tx;
  uint32_t now{0};
  std::map<std::string, std::function<void()>> timeouts;
  std::map<std::string, uint32_t> prefs;
  bool clock{false};
  uint32_t local{0};
  NetworkState network{NetworkState::CONNECTING};

  void write(const uint8_t *data, size_t len) override { tx.emplace_back(data, data + len); }
  uint32_t millis() override { return now; }
  void set_timeout(const char *name, uint32_t, std::function<void()> fn) override { timeouts[name] = std::move(fn); }
  void cancel_timeout(const char *name) override { timeouts.erase(name); }
  bool load_u32(const char *key, uint32_t &out) override {
    auto it = prefs.find(key);
    if (it == prefs.end())
      return false;
    out = it->second;
    return true;
  }
  void save_u32(const char *key, uint32_t value) override { prefs[key] = value; }
  bool has_clock() override { return clock; }
  bool local_time(uint32_t &epoch_local) override {
    if (!clock || local == 0)
      return false;
    epoch_local = local;
    return true;
  }
  NetworkState network_state() override { return network; }

  // Fire a named timeout once, as the platform would.
  bool fire(const char *name) {
    auto it = timeouts.find(name);
    if (it == timeouts.end())
      return false;
    auto fn = std::move(it->second);
    timeouts.erase(it);
    fn();
    return true;
  }
  // The ACKs the core sent: one per accepted MCU push, so a frame count.
  size_t acks() const {
    size_t n = 0;
    for (const auto &f : tx)
      if (f.size() >= 2 && (f[1] == 0x12 || f[1] == 0x52))
        n++;
    return n;
  }
  // The last frame carrying this command type, if any.
  const Bytes *last_with(uint8_t ptype0, uint8_t ptype1) const {
    for (auto it = tx.rbegin(); it != tx.rend(); ++it)
      if (it->size() >= 9 && (*it)[7] == ptype0 && (*it)[8] == ptype1)
        return &*it;
    return nullptr;
  }
};

struct FakeHost : LevoitHost {
  std::map<SwitchType, bool> switches;
  std::map<NumberType, float> numbers;
  std::map<SensorType, float> sensors;
  std::map<SelectType, uint32_t> selects;
  std::map<TextSensorType, std::string> texts;
  std::map<BinarySensorType, bool> binaries;
  int fan_power{-1}, fan_speed{-1}, fan_mode{-1}, fan_reports{0};
  bool nightlight_on{false};
  Bytes nightlight_rgb;
  int nightlight_reports{0};

  void switch_changed(SwitchType t, bool v) override { switches[t] = v; }
  void number_changed(NumberType t, float v) override { numbers[t] = v; }
  void sensor_changed(SensorType t, float v) override { sensors[t] = v; }
  void select_changed(SelectType t, uint32_t v) override { selects[t] = v; }
  void text_changed(TextSensorType t, const std::string &v) override { texts[t] = v; }
  void binary_changed(BinarySensorType t, bool v) override { binaries[t] = v; }
  void fan_changed(int p, int s, int m) override {
    fan_reports++;
    if (p != -1) fan_power = p;
    if (s != -1) fan_speed = s;
    if (m != -1) fan_mode = m;
  }
  void nightlight_color_changed(bool on, uint8_t r, uint8_t g, uint8_t b) override {
    nightlight_reports++;
    nightlight_on = on;
    nightlight_rgb = {r, g, b};
  }
  bool white_on{false};
  int white_brightness{-1}, white_kelvin{-1}, white_reports{0};
  void white_light_changed(bool on, uint8_t brightness, uint16_t kelvin) override {
    white_reports++;
    white_on = on;
    white_brightness = brightness;
    white_kelvin = kelvin;
  }
};

struct Rig {
  FakePlatform platform;
  FakeHost host;
  LevoitDevice device{&host, &platform};
  explicit Rig(const char *model) { device.set_device_model(model); }
  void feed(const Bytes &bytes, uint32_t now) {
    platform.now = now;
    device.receive(bytes.data(), bytes.size(), now);
  }
};

// Core 300S on the 19-byte 01 32 40 status, frames from
// devices/levoit-core300s/uart/status_32_40.txt: what the host hears, and the
// ACK the core answers with, byte for byte as the capture shows it.
static void test_core300s_capture() {
  Rig rig("CORE300S");
  messageUpCounter = 0x42;  // the ESP's counter when the capture's ack was sent

  // "speed 3" at 216.110
  rig.feed(hex("A5 22 D8 17 00 63 01 32 40 00 00 00 01 01 00 03 00 64 01 03 00 01 05 00 00 00 00 00 00"), 1000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 3 && rig.host.fan_mode == 0);
  CHECK(rig.device.state().fan.selected_speed == 3);
  CHECK(rig.host.switches[SwitchType::DISPLAY] == true);
  CHECK(rig.host.switches[SwitchType::CHILD_LOCK] == false);
  CHECK(rig.host.sensors[SensorType::AQI] == 1);
  CHECK(rig.host.sensors[SensorType::PM25] == 5);
  CHECK(rig.host.texts[TextSensorType::MCU_VERSION] == "1.0.0");
  CHECK(rig.platform.tx.size() == 1);
  CHECK(rig.platform.tx.back() == hex("A5 12 42 04 FF 90 01 32 40 00"));
  CHECK(messageUpCounter == 0x43);

  // "sleep. Mode 01, running speed 00" at 232.370: speed 0, display dark
  rig.feed(hex("A5 22 DC 17 00 61 01 32 40 00 00 00 01 01 01 03 00 64 01 00 00 01 05 00 00 00 00 00 00"), 2000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 0 && rig.host.fan_mode == 1);
  CHECK(rig.device.state().fan.selected_speed == 3);
  CHECK(rig.device.state().fan.manual_speed() == 3);  // running speed is 0 in Sleep
  CHECK(rig.host.switches[SwitchType::DISPLAY] == false);

  // "power off, at the panel" at 189.370: off, the kept manual speed 1
  rig.feed(hex("A5 22 D4 17 00 D6 01 32 40 00 00 00 01 00 00 01 00 00 01 FF 00 01 01 00 00 00 00 00 00"), 3000);
  CHECK(rig.host.fan_power == 0 && rig.host.fan_speed == 1 && rig.host.fan_mode == 0);
  CHECK(rig.device.state().fan.selected_speed == 1);
  CHECK(rig.host.fan_reports == 3);
  CHECK(rig.platform.acks() == 3);

  // The state the builders read is what the host heard
  bool display = true;
  CHECK(rig.device.try_get_switch_state(SwitchType::DISPLAY, display) && !display);
  CHECK(rig.device.state().fan.power == 0 && rig.device.state().fan.speed == 1);
}

// A command from the host: the requested value is in the state at once, the
// frame goes out well formed.
static void test_command() {
  Rig rig("CORE300S");
  rig.feed(hex("A5 22 D8 17 00 63 01 32 40 00 00 00 01 01 00 03 00 64 01 03 00 01 05 00 00 00 00 00 00"), 1000);
  const size_t sent = rig.platform.tx.size();
  rig.device.on_switch_command(SwitchType::DISPLAY, false);
  bool display = true;
  CHECK(rig.device.try_get_switch_state(SwitchType::DISPLAY, display) && !display);
  CHECK(rig.platform.tx.size() == sent + 1);
  const Bytes &f = rig.platform.tx.back();
  CHECK(f.size() >= 10 && f[0] == 0xA5 && f[1] == 0x22);
  CHECK(levoit_checksum(f.data(), f.size()) == f[5]);
  CHECK(f[3] == f.size() - 6);

  rig.device.on_fan_command(-1, 2, 0);
  CHECK(rig.device.state().fan.selected_speed == 2);
  Rig vital("VITAL100S");
  vital.device.on_fan_command(-1, 2, 0);
  CHECK(vital.device.state().fan.selected_speed == -1);
}

// The dedup gate: an unchanged push is skipped, every changed one is decoded.
// AQI 1 -> 2 with PM2.5 5 -> 3 left the old 8-bit fingerprint unchanged.
static void test_dedup() {
  Rig rig("CORE300S");
  Bytes push = hex("A5 22 D8 17 00 63 01 32 40 00 00 00 01 01 00 03 00 64 01 03 00 01 05 00 00 00 00 00 00");
  rig.feed(push, 1000);
  rig.feed(push, 2000);
  CHECK(rig.host.fan_reports == 1);

  push[21] = 0x02;
  push[22] = 0x03;
  push[5] = levoit_checksum(push.data(), push.size());
  rig.feed(push, 3000);
  CHECK(rig.host.fan_reports == 2);
  CHECK(rig.host.sensors[SensorType::AQI] == 2);
  CHECK(rig.host.sensors[SensorType::PM25] == 3);
}

// A command the MCU does not carry out: the pushes after it repeat the last
// payload. Within the grace window they stay skipped (a fast pusher still
// sends the old state while the MCU applies a command); the first one after
// it is decoded once, so the requested value does not stay in the state.
static void test_refused_command() {
  Rig rig("CORE300S");
  const Bytes push = hex("A5 22 D8 17 00 63 01 32 40 00 00 00 01 01 00 03 00 64 01 03 00 01 05 00 00 00 00 00 00");
  rig.feed(push, 1000);
  CHECK(rig.host.switches[SwitchType::DISPLAY] == true);

  rig.device.on_switch_command(SwitchType::DISPLAY, false);
  rig.host.switches.clear();
  rig.feed(push, 1000 + LevoitDevice::COMMAND_GRACE_MS - 100);
  bool display = true;
  CHECK(rig.device.try_get_switch_state(SwitchType::DISPLAY, display) && !display);
  CHECK(rig.host.switches.empty());
  CHECK(rig.host.fan_reports == 1);

  rig.feed(push, 1000 + LevoitDevice::COMMAND_GRACE_MS + 100);
  CHECK(rig.device.try_get_switch_state(SwitchType::DISPLAY, display) && display);
  CHECK(rig.host.switches.count(SwitchType::DISPLAY) == 1 && rig.host.switches[SwitchType::DISPLAY] == true);
  CHECK(rig.host.fan_reports == 2);

  rig.feed(push, 1000 + LevoitDevice::COMMAND_GRACE_MS + 900);
  CHECK(rig.host.fan_reports == 2);
}

// Core 200S, frames from devices/levoit-core200s/uart/startup.txt (MCU 2.0.11). This MCU
// pushes status only on a change, so a command it never got is followed by no push at all. The
// answer to a 01 61 40 status query is an ACK (0x12) that carries the same 12-byte status.
static void test_core200s_query_reply() {
  Rig rig("CORE200S");
  rig.feed(hex("A5 22 00 10 00 11 01 60 40 00 0B 00 02 01 00 03 64 01 00 00 00 00"), 1000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 3);
  CHECK(rig.host.texts[TextSensorType::MCU_VERSION] == "2.0.11");

  rig.device.on_fan_command(0, -1, -1);  // off, lost on the way
  CHECK(rig.device.state().fan.power == 0);

  Bytes reply = hex("A5 12 08 10 00 00 01 61 40 00 0B 00 02 01 00 03 64 00 00 00 00 00");
  reply[5] = levoit_checksum(reply.data(), reply.size());
  rig.feed(reply, 121000);
  CHECK(rig.device.state().fan.power == 1 && rig.host.fan_power == 1 && rig.host.fan_speed == 3);
}

// Vital 200S: the display switch follows the setting (0x07), not whether the
// display is lit (0x06), which Sleep turns off (docs/MCU_2.0.0_baseline.md).
// Vital 100S / 200S: PM2.5 0xFFFF is no reading and keeps the last value (#272).
static Bytes vital_status(std::initializer_list<uint8_t> tlvs) {
  Bytes f = hex("A5 22 10 00 00 00 02 00 55 00");
  f.insert(f.end(), tlvs);
  f[3] = static_cast<uint8_t>(f.size() - 6);
  f[5] = levoit_checksum(f.data(), f.size());
  return f;
}

// TLV 0x0A: on the Vital 200S and Eleva 300X an air quality percent (the
// "Vital 200s" sheet, rows 76-143), no sensor error; other models unchanged.
// Timers the MCU runs: minutes round up, and the end clears the number. Vital
// 200S frames from devices/levoit-vital200s/uart/listener/timer_and_reset.txt.
static void test_mcu_timer_end() {
  {
    Rig rig("VITAL200S");
    // No timer (1737.7882): polling stops
    rig.feed(hex("A5 12 3B 10 00 86 02 1A 50 00 01 04 00 00 00 00 02 04 00 00 00 00"), 1000);
    CHECK(!rig.device.is_timer_active());
    // Set from Home Assistant: the MCU pushes nothing, so the ESP asks again
    rig.device.on_number_command(NumberType::TIMER, 1);
    CHECK(rig.device.is_timer_active());
    // 50 s left (1756.2303), 10 s left (1796.2521)
    rig.feed(hex("A5 12 3D 10 00 16 02 1A 50 00 01 04 3C 00 00 00 02 04 32 00 00 00"), 11000);
    CHECK(rig.device.is_timer_active());
    CHECK(rig.host.sensors[SensorType::TIMER_CURRENT] == 1);
    rig.feed(hex("A5 12 41 10 00 3A 02 1A 50 00 01 04 3C 00 00 00 02 04 0A 00 00 00"), 51000);
    CHECK(rig.device.is_timer_active());
    CHECK(rig.host.sensors[SensorType::TIMER_CURRENT] == 1);
    // The end (1805.5220) still has the 60 s it was set to
    rig.feed(hex("A5 22 26 10 00 4E 02 1B 50 00 01 04 3C 00 00 00 02 04 00 00 00 00"), 60000);
    CHECK(!rig.device.is_timer_active());
    float number = -1;
    CHECK(rig.device.try_get_number_state(NumberType::TIMER, number) && number == 0);
    CHECK(rig.host.numbers[NumberType::TIMER] == 0);
    CHECK(rig.host.sensors[SensorType::TIMER_CURRENT] == 0);
    CHECK(rig.host.texts[TextSensorType::TIMER_DURATION_CURRENT] == "Off");
  }
  {
    // The Eleva 300X sends the time left first (uart/saleae/timer.txt 50.7804)
    Rig rig("ELEVA300X");
    rig.feed(hex("A5 02 86 13 00 08 02 1B 50 00 02 04 0F 0E 00 00 01 04 10 0E 00 00 03 01 00"), 1000);
    CHECK(rig.device.is_timer_active());
    CHECK(rig.host.numbers[NumberType::TIMER] == 60);
    CHECK(rig.host.sensors[SensorType::TIMER_CURRENT] == 60);
  }
  {
    // Core 600S: 30 min set, 1798 s, then 50 s left and the end; the first from
    // devices/levoit-core600s/uart/core600s_dump.txt 52.943457
    Rig rig("CORE600S");
    rig.feed(hex("A5 12 15 0C 00 0C 01 65 A2 00 FE 06 00 00 08 07 00 00"), 1000);
    CHECK(rig.host.numbers[NumberType::TIMER] == 30);
    CHECK(rig.host.sensors[SensorType::TIMER_CURRENT] == 30);
    Bytes f = hex("A5 12 16 0C 00 00 01 65 A2 00 32 00 00 00 08 07 00 00");
    levoit_finalize_message(f, f[2]);
    rig.feed(f, 2000);
    CHECK(rig.device.is_timer_active());
    CHECK(rig.host.sensors[SensorType::TIMER_CURRENT] == 1);
    f = hex("A5 12 17 0C 00 00 01 65 A2 00 00 00 00 00 08 07 00 00");
    levoit_finalize_message(f, f[2]);
    rig.feed(f, 3000);
    CHECK(!rig.device.is_timer_active());
    CHECK(rig.host.numbers[NumberType::TIMER] == 0);
  }
}

static void test_vital_air_quality_percent() {
  for (const char *model : {"VITAL200S", "ELEVA300X"}) {
    Rig rig(model);
    rig.feed(vital_status({0x09, 0x01, 0x02, 0x0A, 0x01, 0x53, 0x0B, 0x02, 0x1D, 0x00}), 1000);
    CHECK(rig.host.sensors[SensorType::AIR_QUALITY_PERCENT] == 83);  // PM2.5 29, row 78
    CHECK(rig.host.texts.count(TextSensorType::ERROR_MESSAGE) == 0);
  }
  Rig v100("VITAL100S");
  v100.feed(vital_status({0x0A, 0x01, 0x00}), 1000);
  CHECK(v100.host.sensors.count(SensorType::AIR_QUALITY_PERCENT) == 0);
  CHECK(v100.host.texts[TextSensorType::ERROR_MESSAGE] == "Sensor Error");
}

static void test_vital_display_and_pm25() {
  Rig v200("VITAL200S");
  v200.feed(vital_status({0x06, 0x01, 0x01, 0x07, 0x01, 0x01, 0x0B, 0x02, 0x0C, 0x00}), 1000);
  CHECK(v200.host.switches[SwitchType::DISPLAY] == true);
  CHECK(v200.host.sensors[SensorType::PM25] == 12);
  // Sleep: dark display, setting still on
  v200.feed(vital_status({0x03, 0x01, 0x01, 0x06, 0x01, 0x00, 0x07, 0x01, 0x01, 0x0B, 0x02, 0xFF, 0xFF}), 2000);
  CHECK(v200.host.switches[SwitchType::DISPLAY] == true);
  CHECK(v200.host.sensors[SensorType::PM25] == 12);
  // Display off: both tags go to 0
  v200.feed(vital_status({0x03, 0x01, 0x02, 0x06, 0x01, 0x00, 0x07, 0x01, 0x00}), 3000);
  CHECK(v200.host.switches[SwitchType::DISPLAY] == false);

  // Vital 100S: unchanged, the switch still follows 0x06
  Rig v100("VITAL100S");
  v100.feed(vital_status({0x06, 0x01, 0x00, 0x07, 0x01, 0x01, 0x0B, 0x02, 0x05, 0x00}), 1000);
  CHECK(v100.host.switches[SwitchType::DISPLAY] == false);
  v100.feed(vital_status({0x06, 0x01, 0x00, 0x07, 0x01, 0x01, 0x0B, 0x02, 0xFF, 0xFF}), 2000);
  CHECK(v100.host.sensors[SensorType::PM25] == 5);
}

// begin(): counters restored through the platform, the Core 300S asks for its
// status once if nothing arrived, CADR tracking runs on the device state.
static void test_capabilities() {
  struct { const char *model; uint8_t speeds; bool automode; bool aq; const char *disp; } cases[] = {
      {"CORE200S", 3, false, false, "Core 200S"},
      {"CORE300S", 3, true, true, "Core 300S"},
      {"CORE400S", 4, true, true, "Core 400S"},
      {"CORE600S", 4, true, true, "Core 600S"},
      {"SPROUT", 4, true, true, "Sprout"},
      {"EVERESTAIR", 3, true, true, "EverestAir"},
      {"VITAL100S", 4, true, true, "Vital 100S"},
      {"VITAL200S", 4, true, true, "Vital 200S"},
      {"ELEVA300X", 4, true, true, "Eleva 300X"},
      {"SUPERIOR6000S", 9, true, false, "Superior 6000S"},
  };
  for (auto &c : cases) {
    Rig rig(c.model);
    CHECK(rig.device.speed_count() == c.speeds);
    CHECK(rig.device.has_auto() == c.automode);
    CHECK(rig.device.has_air_quality() == c.aq);
    CHECK(std::string(rig.device.display_name()) == c.disp);
  }
}

static void test_set_filter_percent() {
  for (uint8_t pct = 0; pct <= 100; pct += 10) {
    Rig rig("CORE300S");
    rig.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 6);
    rig.device.begin();
    rig.device.set_filter_percent(pct);
    const int got = (int)(rig.device.calculate_filter_life_left_percent() + 0.5f);
    CHECK(got == pct);
  }
}

static void test_begin_and_tracking() {
  Rig rig("CORE300S");
  rig.platform.prefs[LevoitDevice::PREF_USED_CADR] = 1234;
  rig.platform.prefs[LevoitDevice::PREF_TOTAL_RUNTIME] = 56;
  rig.device.begin();
  CHECK(rig.device.get_used_cadr() == 1234 && rig.device.get_total_runtime() == 56);
  CHECK(rig.platform.last_with(0xE4, 0xA5) == nullptr);  // no Core 200S filter reset
  CHECK(rig.platform.timeouts.count("core300s_status_req1") == 1);
  const size_t before = rig.platform.tx.size();
  CHECK(rig.platform.fire("core300s_status_req1"));
  CHECK(rig.platform.tx.size() == before + 1);
  CHECK(rig.platform.last_with(0x33, 0x40) != nullptr);  // requestCore300sStatus
  // Once a status arrived, the next try asks nothing
  rig.feed(hex("A5 22 D8 17 00 63 01 32 40 00 00 00 01 01 00 03 00 64 01 03 00 01 05 00 00 00 00 00 00"), 1000);
  const size_t after = rig.platform.tx.size();
  CHECK(rig.platform.fire("core300s_status_req2"));
  CHECK(rig.platform.tx.size() == after);

  // Core 300S: 214 m³/h at speed 3 of 3, full CADR; the minute tick counts
  // runtime and publishes the sensors, but does not save on its own
  CHECK(rig.device.calculate_current_cadr_per_hour() == 214);
  rig.device.track_cadr_usage();
  CHECK(rig.device.get_total_runtime() == 57);
  CHECK(rig.platform.prefs[LevoitDevice::PREF_TOTAL_RUNTIME] == 56);
  CHECK(rig.host.sensors.count(SensorType::FILTER_LIFE_LEFT) == 1);
}

// Filter wear in speed-weighted seconds (#162): migrated once from the old
// cubic-metre counter, accrued per tick, saved per completed hour and at
// shutdown, reset at once.
static void test_filter_accounting() {
  Rig rig("CORE300S");
  rig.platform.prefs[LevoitDevice::PREF_USED_CADR] = 1234;  // old key only
  rig.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 12);
  rig.device.begin();
  // 1234 m³ at 214 m³/h = 20759 s at full CADR, seeded and saved under the new key
  CHECK(rig.device.get_filter_seconds() == 20759);
  CHECK(rig.device.get_used_cadr() == 1234);
  CHECK(rig.platform.prefs[LevoitDevice::PREF_FILTER_SECONDS] == 20759);

  // speed 3 of 3 in clean air (the frame reports PM2.5 0, weight 5/8): ten
  // seconds of wall time are 6.25 seconds of wear
  rig.feed(hex("A5 22 D8 17 00 63 01 32 40 00 00 00 01 01 00 03 00 64 01 03 00 01 05 00 00 00 00 00 00"), 1000);
  rig.device.tick(1000);
  rig.device.tick(11000);
  CHECK(rig.device.get_filter_seconds() == 20765);
  CHECK(rig.platform.prefs[LevoitDevice::PREF_FILTER_SECONDS] == 20759);  // no hour completed: no save

  // Sleep at running speed 0 flags the sleep speed; speed 1 of 3 derated to
  // 63 %: 214 / 3 * 0.63 = 44 m³/h, so ten seconds are two seconds of wear
  rig.feed(hex("A5 22 DC 17 00 61 01 32 40 00 00 00 01 01 01 03 00 64 01 00 00 01 05 00 00 00 00 00 00"), 12000);
  rig.device.state();  // (speed 0 in Sleep: calculate_current_cadr_per_hour is 0)
  rig.device.tick(12000);
  rig.device.tick(22000);
  CHECK(rig.device.get_filter_seconds() == 20765);
  rig.device.on_fan_command(-1, 1, 0);  // Manual, speed 1
  rig.device.tick(23000);
  rig.device.tick(33000);
  CHECK(rig.device.calculate_current_cadr_per_hour() == 71);
  CHECK(rig.device.get_filter_seconds() == 20765 + 2);  // 11 s * 71 / 214 * 5 / 8 = 2.3

  // off: nothing accrues
  rig.device.on_fan_command(0, -1, -1);
  rig.device.tick(34000);
  rig.device.tick(94000);
  CHECK(rig.device.get_filter_seconds() == 20767);

  // No PM2.5 reading (weight 1): full speed until the hour boundary (21600 s).
  // The wear accrues from the command on, and is saved at the boundary, once
  Rig hour("CORE300S");
  hour.platform.prefs[LevoitDevice::PREF_FILTER_SECONDS] = 20772;
  hour.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 12);
  hour.device.begin();
  hour.device.on_fan_command(1, 3, 0);
  hour.device.tick(94000);
  hour.device.tick(94000 + (21600 - 20772) * 1000 - 1000);
  CHECK(hour.device.get_filter_seconds() == 21599);
  CHECK(hour.platform.prefs[LevoitDevice::PREF_FILTER_SECONDS] == 20772);
  hour.device.tick(94000 + (21600 - 20772) * 1000);
  CHECK(hour.device.get_filter_seconds() == 21600);
  CHECK(hour.platform.prefs[LevoitDevice::PREF_FILTER_SECONDS] == 21600);
  CHECK(hour.platform.prefs[LevoitDevice::PREF_FILTER_USE] == 21600);

  // the percentage is seconds over the lifetime in seconds
  const float left = hour.device.calculate_filter_life_left_percent();
  CHECK(left > 99.9f && left < 100.0f);  // 21600 of 31,104,000 s

  // shutdown saves whatever is there; a reset saves at once
  hour.device.tick(94000 + (21600 - 20772) * 1000 + 5000);
  CHECK(hour.device.get_filter_seconds() == 21605);
  hour.device.shutdown();
  CHECK(hour.platform.prefs[LevoitDevice::PREF_FILTER_SECONDS] == 21605);
  hour.device.set_used_cadr(0);
  CHECK(hour.device.get_filter_seconds() == 0);
  CHECK(hour.platform.prefs[LevoitDevice::PREF_FILTER_SECONDS] == 0);

  // a fresh device with neither key starts at 0, and set_filter_percent seeds seconds
  Rig fresh("CORE300S");
  fresh.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 12);
  fresh.device.begin();
  CHECK(fresh.device.get_filter_seconds() == 0 && fresh.device.get_used_cadr() == 0);
  fresh.device.set_filter_percent(50);
  CHECK(fresh.device.get_filter_seconds() == 31104000u / 2);
  const float half = fresh.device.calculate_filter_life_left_percent();
  CHECK(half > 49.9f && half < 50.1f);
}

// The stock filter calculation on every purifier (#272): the wear weighted by
// speed and PM2.5, kept between the use time over the lifetime and over 2/3 of
// it. 8 months = 20,736,000 s; T below is 5 % of that.
static void test_filter_stock_calc() {
  const uint32_t L = 8u * 30 * 24 * 3600;
  const uint32_t T = L / 20;
  auto run = [&](const char *model, float pm25, int speed) {
    auto rig = std::make_unique<Rig>(model);
    rig->device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 8);
    rig->device.begin();
    rig->device.publish_sensor(SensorType::PM25, pm25);
    rig->device.on_fan_command(1, speed, 0);
    rig->device.tick(1000);
    rig->device.tick(1000 + T * 1000);
    return rig;
  };
  // Clean air (weight 5/8) at full speed: the wear is 96.875 %, above the
  // use time over the lifetime, 95 %, so 95 % it is
  auto clean = run("CORE300S", 3, 3);
  CHECK(clean->device.get_filter_use_seconds() == T);
  CHECK(clean->device.get_filter_seconds() == T / 8 * 5);
  float pct = clean->device.calculate_filter_life_left_percent();
  CHECK(pct > 94.99f && pct < 95.01f);
  // PM2.5 over 150 (weight 25): far below, held at 2/3 of the lifetime, 92.5 %
  auto dirty = run("CORE300S", 180, 3);
  CHECK(dirty->device.get_filter_seconds() == T * 25);
  pct = dirty->device.calculate_filter_life_left_percent();
  CHECK(pct > 92.49f && pct < 92.51f);
  // PM2.5 30 (weight 30/8) at speed 1 of 3 (71 of 214 m³/h): inside the band
  auto mid = run("CORE300S", 30, 1);
  CHECK(mid->device.get_filter_seconds() == (uint32_t)((uint64_t)T * 1000 * 71 * 30 / (214u * 1000 * 8)));
  pct = mid->device.calculate_filter_life_left_percent();
  CHECK(pct > 93.7f && pct < 93.9f);
  // Core 200S: no sensor, so a reading changes nothing (weight 1)
  auto c200 = run("CORE200S", 180, 3);
  CHECK(c200->device.get_filter_seconds() == T);
  // Off: neither counter moves
  clean->device.on_fan_command(0, -1, -1);
  clean->device.tick(1000 + T * 1000 + 60000);
  CHECK(clean->device.get_filter_use_seconds() == T);
  CHECK(clean->device.get_filter_seconds() == T / 8 * 5);

  // Vital 100S / 200S: the stock airflow per running level (TLV 04), Sleep included
  Rig v200("VITAL200S");
  v200.device.begin();
  v200.feed(vital_status({0x02, 0x01, 0x01, 0x03, 0x01, 0x01, 0x04, 0x01, 0x00}), 1000);
  CHECK(v200.device.calculate_current_cadr_per_hour() == 97);  // 415 * 98 / 421
  v200.feed(vital_status({0x02, 0x01, 0x01, 0x03, 0x01, 0x00, 0x04, 0x01, 0x04}), 2000);
  CHECK(v200.device.calculate_current_cadr_per_hour() == 415);
  v200.feed(vital_status({0x02, 0x01, 0x00, 0x03, 0x01, 0x00, 0x04, 0x01, 0xFF}), 3000);
  CHECK(v200.device.calculate_current_cadr_per_hour() == 0);
  Rig v100("VITAL100S");
  v100.device.begin();
  v100.feed(vital_status({0x02, 0x01, 0x01, 0x03, 0x01, 0x00, 0x04, 0x01, 0x02}), 1000);
  CHECK(v100.device.calculate_current_cadr_per_hour() == 133);  // 221 * 148 / 246

  // The update: no use time saved yet, so it is seeded from the wear and the
  // percentage stays where it was
  Rig old("CORE300S");
  old.platform.prefs[LevoitDevice::PREF_FILTER_SECONDS] = L / 4;
  old.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 8);
  old.device.begin();
  CHECK(old.device.get_filter_use_seconds() == L / 4);
  CHECK(old.platform.prefs[LevoitDevice::PREF_FILTER_USE] == L / 4);
  pct = old.device.calculate_filter_life_left_percent();
  CHECK(pct > 74.99f && pct < 75.01f);
  // A reset clears both, at once
  old.device.set_used_cadr(0);
  CHECK(old.device.get_filter_use_seconds() == 0);
  CHECK(old.platform.prefs[LevoitDevice::PREF_FILTER_USE] == 0);

  // A long use time pulls a purifier down; a humidifier keeps the plain wear
  for (const char *model : {"CORE300S", "SUPERIOR6000S"}) {
    Rig r(model);
    r.platform.prefs[LevoitDevice::PREF_FILTER_SECONDS] = 0;
    r.platform.prefs[LevoitDevice::PREF_FILTER_USE] = L / 2;
    r.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 8);
    r.device.begin();
    pct = r.device.calculate_filter_life_left_percent();
    if (std::string(model) == "CORE300S")
      CHECK(pct > 49.99f && pct < 50.01f);
    else
      CHECK(pct == 100.0f);
  }
}

// tick(): the Wi-Fi LED follows the network through the platform.
static void test_wifi_led() {
  Rig rig("VITAL100S");
  rig.platform.network = NetworkState::CONNECTING;
  rig.platform.now = 1000;
  rig.device.tick(1000);
  CHECK(rig.platform.last_with(0x29, 0xA1) != nullptr || rig.platform.tx.size() >= 1);  // blinking sent
  const size_t sent = rig.platform.tx.size();
  rig.platform.network = NetworkState::CONNECTED;
  rig.device.tick(2000);
  CHECK(rig.platform.tx.size() == sent + 1);  // LED off first
  CHECK(rig.platform.timeouts.count("wifi_led_on") == 1);
  CHECK(rig.platform.fire("wifi_led_on"));
  CHECK(rig.platform.tx.size() == sent + 2);  // then solid
}

// Core models: the filter LED starts off, never blinks, is lit while the
// filter is under 5 %, and goes out when it is reset. The Core 200S keeps it off.
static void test_filter_led() {
  auto leds = [](const FakePlatform &p) {
    std::vector<uint8_t> out;
    for (const Bytes &f : p.tx)
      if (f.size() >= 11 && f[7] == 0xE2 && f[8] == 0xA5)
        out.push_back(f.back());
    return out;
  };
  const uint32_t worn = 214u * 24 * 30 * 6 / 100 * 97;  // Core 300S, 6 months: 3 % left
  Rig rig("CORE300S");
  rig.platform.prefs[LevoitDevice::PREF_USED_CADR] = worn;
  rig.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 6);
  rig.device.begin();
  rig.platform.network = NetworkState::CONNECTING;
  rig.device.tick(1000);
  rig.device.tick(2000);
  CHECK(leds(rig.platform) == std::vector<uint8_t>({0x00}));

  rig.device.publish_filter_stats_now();
  rig.device.publish_filter_stats_now();
  rig.platform.network = NetworkState::CONNECTED;
  rig.device.tick(3000);
  CHECK(leds(rig.platform) == std::vector<uint8_t>({0x00, 0x01}));

  rig.device.set_used_cadr(0);
  rig.device.publish_filter_stats_now();
  CHECK(leds(rig.platform) == std::vector<uint8_t>({0x00, 0x01, 0x00}));

  Rig c200("CORE200S");
  c200.platform.prefs[LevoitDevice::PREF_USED_CADR] = 167u * 24 * 30 * 6;
  c200.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 6);
  c200.device.begin();
  c200.device.publish_filter_stats_now();
  CHECK(leds(c200.platform) == std::vector<uint8_t>({0x00}));
}

// The ACK bytes, as test_uart_integrity.py checked them against captures.
static void test_acks() {
  // The stock Core trace replies to sequence 0 with exactly these ten bytes.
  Rig core("CORE600S");
  messageUpCounter = 93;
  core.device.ackMessage(0x40, 0x41, 0);
  CHECK(core.platform.tx.back() == hex("A5 52 00 04 00 81 01 40 41 01"));
  CHECK(messageUpCounter == 93);

  // Core 200S: the stock ESP's ACK to the status push (startup.txt 10.630) and to the
  // filter counter report (filter_from_device.txt 12.761), byte for byte.
  Rig core200("CORE200S");
  core200.device.ackMessage(0x60, 0x40, 0);
  CHECK(core200.platform.tx.back() == hex("A5 52 00 04 00 62 01 60 40 01"));
  core200.device.ackMessage(0xE4, 0xA5, 0);
  CHECK(core200.platform.tx.back() == hex("A5 52 00 04 00 79 01 E4 A5 01"));
  CHECK(messageUpCounter == 93);

  Rig vital("VITAL100S");
  vital.device.ackMessage(0, 0x55, 0xF2);
  const Bytes &v = vital.platform.tx.back();
  CHECK(v[2] == 0xF2 && v[4] == 0 && v[6] == 2);
  CHECK(levoit_checksum(v.data(), v.size()) == v[5]);
  CHECK(messageUpCounter == 93);

  // Eleva 300X (saleae/filter_reset.txt 14.777 / 15.474): the SEND's ACK echoes
  // its sequence with 04 00; a REPORT's ACK carries the last SEND's sequence
  Rig eleva("ELEVA300X");
  eleva.feed(hex("A5 22 40 07 00 91 02 05 55 00 03 01 00"), 1000);
  auto acks = [](const FakePlatform &p, uint8_t a, uint8_t b) {
    std::vector<Bytes> out;
    for (const Bytes &f : p.tx)
      if (f.size() == 10 && f[1] == 0x12 && f[7] == a && f[8] == b)
        out.push_back(f);
    return out;
  };
  CHECK(acks(eleva.platform, 0x05, 0x55).size() == 1);
  CHECK(acks(eleva.platform, 0x05, 0x55).back() == hex("A5 12 40 04 00 A8 02 05 55 00"));
  Bytes report = vital_status({0x02, 0x01, 0x01});
  report[1] = 0x02;
  report[2] = 0x57;
  report[5] = levoit_checksum(report.data(), report.size());
  eleva.feed(report, 2000);
  CHECK(acks(eleva.platform, 0x00, 0x55).size() == 1);
  CHECK(acks(eleva.platform, 0x00, 0x55).back()[2] == 0x40);
  CHECK(acks(eleva.platform, 0x00, 0x55).back()[4] == 0x00);
  CHECK(messageUpCounter == 93);

  // Vital 200S (listener/boot.txt): the stock ESP's ACK to the status push at
  // 90.2495 and to the power key at 141.8031, byte for byte.
  Rig vital200("VITAL200S");
  vital200.feed(hex("A5 22 D4 6C 00 33 02 00 55 00 00 01 01 01 03 05 00 01 02 01 01 03 01 01 04 01 00 05 01 01"
                    " 06 01 00 07 01 01 08 01 00 09 01 01 0A 01 64 0B 02 01 00 0E 01 00 0F 01 00 10 02 7E 00"
                    " 11 02 00 00 12 01 01 13 01 00 16 01 00 17 01 00 18 01 00 19 01 01 1A 02 05 00 1B 01 03"
                    " 1C 01 01 1D 02 2D 00 1E 01 01 20 02 E0 01 1F 01 05 21 01 01 22 01 02 23 01 01"),
                1000);
  CHECK(acks(vital200.platform, 0x00, 0x55).size() == 1);
  CHECK(acks(vital200.platform, 0x00, 0x55).back() == hex("A5 12 D4 04 00 19 02 00 55 00"));
  vital200.feed(hex("A5 22 E3 07 00 B5 02 42 51 00 01 01 02"), 2000);
  CHECK(acks(vital200.platform, 0x42, 0x51).size() == 1);
  CHECK(acks(vital200.platform, 0x42, 0x51).back() == hex("A5 12 E3 04 00 CC 02 42 51 00"));
  CHECK(messageUpCounter == 93);

  // Superior MCU 1.0.9 accepts pv=02 with the existing outgoing counter.
  // status_acks.txt: incoming sequence 2C, ACK sequence 18; no retry follows.
  Rig superior("SUPERIOR6000S");
  messageUpCounter = 0x18;
  superior.device.ackMessage(0x30, 0x55, 0x2C);
  CHECK(superior.platform.tx.back() == hex("A5 12 18 04 FF A6 02 30 55 00"));
  CHECK(messageUpCounter == 0x19);

  // Match the existing Core 300S ACK convention captured in status_32_40.txt.
  Rig core300("CORE300S");
  messageUpCounter = 0x1C;
  core300.device.ackMessage(0x32, 0x40, 0xD0);
  CHECK(core300.platform.tx.back() == hex("A5 12 1C 04 FF B6 01 32 40 00"));
  CHECK(messageUpCounter == 0x1D);
  messageUpCounter = 255;
  core300.device.ackMessage(0x32, 0x40, 0xD1);
  CHECK(messageUpCounter == 16);
}

// process_message: the protocol version and result byte gate a frame.
static void test_version_guard() {
  Rig guard("CORE600S");
  Bytes status = frame(23);
  guard.device.process_message(status.data(), status.size());
  CHECK(guard.platform.acks() == 1);
  status[6] = 2;
  guard.device.process_message(status.data(), status.size());
  CHECK(guard.platform.acks() == 1);
  status[6] = 1;
  status[9] = 1;
  guard.device.process_message(status.data(), status.size());
  CHECK(guard.platform.acks() == 1);

  Rig vital("VITAL100S");
  status[9] = 0;
  status[6] = 1;
  vital.device.process_message(status.data(), status.size());
  CHECK(vital.platform.acks() == 0);
  status[6] = 2;
  vital.device.process_message(status.data(), status.size());
  CHECK(vital.platform.acks() == 1);
}

// The parser: fragments, bad lengths, bad checksums, silence, bursts, wrap.
static void test_parser() {
  const Bytes good = frame(23);
  Rig d("CORE600S");
  d.feed(good, 100);
  CHECK(d.platform.acks() == 1);

  // Correct 16-bit length, split at a byte boundary between bursts.
  const Bytes long_frame = frame(300);
  d.feed(Bytes(long_frame.begin(), long_frame.begin() + 200), 100);
  CHECK(d.platform.acks() == 1);
  d.feed(Bytes(long_frame.begin() + 200, long_frame.end()), 200);
  CHECK(d.platform.acks() == 2);

  // A partial frame survives a short gap and dies after 250 ms of silence.
  const Bytes header(good.begin(), good.begin() + 6);
  const Bytes tail(good.begin() + 6, good.end());
  Rig gap("CORE600S");
  gap.feed(header, 0);
  gap.feed(tail, 240);
  CHECK(gap.platform.acks() == 1);
  Rig expired("CORE600S");
  expired.feed(header, 0);
  expired.feed(tail, 260);
  CHECK(expired.platform.acks() == 0);
  expired.feed(good, 261);
  CHECK(expired.platform.acks() == 1);

  // A stuck length is discarded before the next burst after 250 ms silence.
  d.feed(hex("A5 22 00 F0 00 00"), 300);
  d.feed(good, 551);
  CHECK(d.platform.acks() == 3);

  // Large high byte and impossible short lengths must resynchronize immediately.
  for (Bytes junk : {hex("A5 22 00 04 FF 00"), hex("A5 22 00 00 00 00")}) {
    junk.insert(junk.end(), good.begin(), good.end());
    const size_t old = d.platform.acks();
    d.feed(junk, 600);
    CHECK(d.platform.acks() == old + 1);
  }
  Bytes corrupt = good;
  corrupt[5] ^= 1;
  corrupt.insert(corrupt.end(), good.begin(), good.end());
  const size_t old = d.platform.acks();
  d.feed(corrupt, 600);
  CHECK(d.platform.acks() == old + 1);

  // A driver may hand over more than the 512-byte buffer in one burst.
  Rig burst("CORE600S");
  Bytes bytes;
  for (unsigned i = 0; i < 30; ++i)
    bytes.insert(bytes.end(), good.begin(), good.end());
  burst.feed(bytes, 100);
  CHECK(burst.platform.acks() == 30);

  // Milliseconds wrap between a partial frame and the next burst.
  Rig wrap("CORE600S");
  wrap.feed(hex("A5 22"), 0xFFFFFFF0);
  wrap.feed(good, 300);
  CHECK(wrap.platform.acks() == 1);
}

// Full captured ESP RX frames from devices/levoit-lv600s/uart/. Each
// status updates the shared state, including 0x02 pushes between polls.
static void test_lv600s_captures() {
  unsigned frames = 0, statuses = 0;
  unsigned mist_levels = 0, warm_levels = 0;
  for (const char *name : {"poll-standby.csv", "panel-mode-timer.csv", "api-control-feedback.csv"}) {
    const auto path = std::string("devices/levoit-lv600s/uart/") + name;
    std::ifstream input(path);
    CHECK(input.is_open());
    if (!input) continue;
    std::string line;
    std::getline(input, line);  // CSV header
    Rig rig("LV600S");
    uint32_t now = 0;
    while (std::getline(input, line)) {
      std::istringstream row(line);
      std::string test_case, elapsed, direction, opcode, data;
      std::getline(row, test_case, ',');
      std::getline(row, elapsed, ',');
      std::getline(row, direction, ',');
      std::getline(row, opcode, ',');
      std::getline(row, data);
      frames++;
      const auto packet = hex(data.c_str());
      CHECK(packet.size() >= 10 && levoit_checksum(packet.data(), packet.size()) == packet[5]);
      if (direction == "TX") continue;
      CHECK(direction == "RX");
      const bool status = opcode == "4110" || opcode == "4111";
      const int reports = rig.host.fan_reports;
      rig.feed(packet, ++now);
      CHECK(rig.host.fan_reports == reports + (status ? 1 : 0));
      if (!status || packet.size() != 30) continue;
      statuses++;
      const auto *p = packet.data() + 10;
      CHECK(rig.host.texts[TextSensorType::MCU_VERSION] == "1.0.56");
      CHECK(rig.host.fan_power == p[3] && rig.host.fan_speed == p[12]);
      CHECK(rig.host.binaries[BinarySensorType::TANK_REMOVED] == (p[4] == 1));
      CHECK(rig.host.binaries[BinarySensorType::WATER_TANK_EMPTY] == (p[5] == 1));
      CHECK(rig.host.switches[SwitchType::DISPLAY] == (p[3] == 1 && p[6] == 100 && p[11] != 2));
      CHECK(rig.host.sensors[SensorType::HUMIDITY] == p[9]);
      CHECK(rig.host.sensors[SensorType::TEMPERATURE] == p[10]);
      CHECK(rig.host.numbers[NumberType::WARM_LEVEL] == p[13]);
      if (p[12] <= 9) mist_levels |= 1u << p[12];
      if (p[13] <= 3) warm_levels |= 1u << p[13];
      if (test_case == "humidity-sleep-manual" && p[11] == 3) {
        CHECK(rig.host.fan_mode == 3 && rig.host.texts[TextSensorType::REPORTED_MODE] == "Humidity");
        CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == p[8]);
      }
      if (test_case == "humidity-sleep-manual" && p[11] == 2)
        CHECK(rig.host.fan_mode == 1 && rig.host.texts[TextSensorType::REPORTED_MODE] == "Sleep");
    }
    CHECK(rig.platform.tx.empty());
  }
  CHECK(frames == 90 && statuses == 42);
  constexpr unsigned mist_presets = (1u << 1) | (1u << 5) | (1u << 9);
  CHECK((mist_levels & mist_presets) == mist_presets);
  CHECK(warm_levels == 0x0F);
}

static void test_lv600s_status_guard() {
  // Panel warmth push at 2230 ms in panel-mode-timer.csv.
  const auto good = hex("A5 02 30 18 00 77 01 11 41 00 38 00 01 01 00 00 64 00 64 29 14 01 05 01 00 00 00 00 00 00");
  Rig rig("LV600S");
  auto bad_result = good;
  bad_result[9] = 1;
  levoit_finalize_message(bad_result, good[2]);
  rig.feed(bad_result, 10);
  auto bad_version = good;
  bad_version[6] = 2;
  levoit_finalize_message(bad_version, good[2]);
  rig.feed(bad_version, 11);
  auto short_push = good;
  short_push.resize(26);
  short_push[3] = 20;
  levoit_finalize_message(short_push, good[2]);
  rig.feed(short_push, 12);
  CHECK(rig.host.fan_reports == 0);

  // The standalone component also accepts 16-byte poll replies.
  auto short_reply = short_push;
  short_reply[1] = 0x12;
  short_reply[7] = 0x10;
  levoit_finalize_message(short_reply, good[2]);
  rig.feed(short_reply, 13);
  CHECK(rig.host.fan_reports == 1 && rig.host.fan_mode == 0);

  rig.feed(good, 14);
  CHECK(rig.host.fan_reports == 2 && rig.host.binaries[BinarySensorType::HEATING_ENABLED]);
  // Same status is still received by the LV600S model; normal typed slots deduplicate.
  rig.feed(good, 15);
  CHECK(rig.host.fan_reports == 3);
  auto original_auto = good;
  original_auto[1] = 0x22;
  original_auto[21] = 0;
  original_auto[25] = 3;
  levoit_finalize_message(original_auto, good[2]);
  rig.feed(original_auto, 16);
  CHECK(rig.host.fan_mode == 0 && rig.host.texts[TextSensorType::REPORTED_MODE] == "Auto (Original)");
  CHECK(rig.host.binaries[BinarySensorType::MCU_FAULT]);
  CHECK(!rig.host.binaries[BinarySensorType::HEATING_ENABLED] && !rig.host.binaries[BinarySensorType::HUMIDIFYING]);
  CHECK(rig.platform.tx.empty());

  Rig purifier("CORE600S");
  purifier.feed(good, 17);
  CHECK(purifier.host.fan_reports == 0 && purifier.host.sensors.count(SensorType::HUMIDITY) == 0);
}

static void test_lv600s_shared_commands() {
  Rig rig("LV600S");
  auto &device = rig.device;
  auto &controls = device.lv600s();
  device.begin();
  CHECK(rig.platform.tx.size() == 2);
  CHECK(rig.platform.last_with(0x10, 0x41) && rig.platform.last_with(0x65, 0xA2));

  // Status and timer ACK/report from panel-mode-timer.csv. Modify the
  // decoded standby and water flags to exercise the guard deterministically.
  auto status = hex("A5 12 EE 18 00 A3 01 10 41 00 38 00 01 01 00 00 64 00 64 32 13 01 05 00 00 00 00 00 00 00");
  auto report = [&](size_t offset, uint8_t value, uint32_t now) {
    status[10 + offset] = value;
    levoit_finalize_message(status, status[2]);
    rig.feed(status, now);
  };
  report(3, 0, 100);
  CHECK(rig.host.binaries[BinarySensorType::MCU_CONNECTION]);
  const auto poll_count = rig.platform.tx.size();
  device.on_fan_command(-1, 5, -1);
  device.on_fan_command(-1, -1, 3);
  device.on_fan_command(-1, 9, -1);
  CHECK(rig.platform.tx.size() == poll_count + 1 && rig.platform.last_with(0x00, 0xA0));
  rig.feed(lv600s::packet(lv600s::Command::POWER, {}, 0, 0x12), 105);
  device.tick(105);
  CHECK(!rig.platform.last_with(0x60, 0xA2) && !rig.platform.last_with(0x14, 0x41));
  CHECK(rig.host.fan_power == 0);
  report(3, 1, 110);
  device.tick(110);
  const auto *mist = rig.platform.last_with(0x60, 0xA2);
  CHECK(mist && (*mist)[12] == 9 && !rig.platform.last_with(0x14, 0x41));
  CHECK(rig.host.fan_speed == 5);
  report(12, 9, 120);
  CHECK(rig.host.fan_speed == 9 && rig.host.sensors[SensorType::MIST_LEVEL] == 9);
  device.on_switch_command(SwitchType::DISPLAY, false);
  CHECK(rig.platform.last_with(0x05, 0xA1));
  CHECK(rig.host.switches[SwitchType::DISPLAY]);
  report(6, 0, 130);
  CHECK(!rig.host.switches[SwitchType::DISPLAY]);

  device.on_fan_command(-1, -1, 3);
  const auto *humidity = rig.platform.last_with(0x14, 0x41);
  CHECK(humidity && (*humidity)[10] == 55);
  CHECK(rig.host.fan_mode == 0);
  report(8, 55, 131);
  report(11, 3, 132);
  CHECK(rig.host.fan_mode == 3);
  device.on_number_command(NumberType::HUMIDITY_TARGET, 66);
  const auto *target = rig.platform.last_with(0xE8, 0xA2);
  CHECK(target && (*target)[11] == 66);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 55);
  report(8, 66, 133);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 66);
  device.on_number_command(NumberType::WARM_LEVEL, 2);
  const auto *warm = rig.platform.last_with(0x12, 0x41);
  CHECK(warm && (*warm)[10] == 2);
  CHECK(rig.host.numbers[NumberType::WARM_LEVEL] == 0);
  report(13, 2, 134);
  CHECK(rig.host.numbers[NumberType::WARM_LEVEL] == 2);
  device.on_fan_command(-1, -1, 1);
  const auto *sleep = rig.platform.last_with(0x82, 0x40);
  CHECK(sleep && (*sleep)[10] == 66);
  report(11, 2, 135);
  CHECK(rig.host.fan_mode == 1);

  uint32_t timer_id = 0;
  CHECK(controls.set_timer_seconds(60, &timer_id));
  const auto *timer = rig.platform.last_with(0x64, 0xA2);
  CHECK(timer && (*timer)[10] == 60);
  rig.feed(hex("A5 12 F0 04 00 4D 01 64 A2 00"), 140);
  CHECK(!controls.timer_write_confirmed(timer_id));
  const auto running_timer = hex("A5 22 59 0C 00 52 01 66 A2 00 3C 00 00 00 3C 00 00 00");
  const auto cleared_timer = hex("A5 22 5B 0C 00 8C 01 66 A2 00 00 00 00 00 3C 00 00 00");
  rig.feed(running_timer, 150);
  CHECK(controls.timer_write_confirmed(timer_id) && controls.get_timer_duration() == 60);
  rig.platform.now = 1150;
  device.tick(1150);
  CHECK(controls.get_timer_remaining() == 59);
  CHECK(rig.host.texts[TextSensorType::TIMER_DURATION_CURRENT] == "1 min");
  CHECK(rig.host.numbers[NumberType::TIMER] == 1);
  device.on_number_command(NumberType::TIMER, 0);
  timer = rig.platform.last_with(0x64, 0xA2);
  CHECK(timer && (*timer)[10] == 0);
  rig.feed(cleared_timer, 1200);
  CHECK(controls.get_timer_remaining() == 0 && controls.get_timer_duration() == 0);

  report(5, 1, 1250);
  const auto before_rejected = rig.platform.tx.size();
  device.on_number_command(NumberType::WARM_LEVEL, 3);
  device.on_fan_command(-1, 1, 0);
  CHECK(rig.platform.tx.size() == before_rejected);
  device.on_fan_command(0, -1, -1);
  CHECK(rig.platform.tx.size() == before_rejected + 1);
  report(3, 0, 1300);
  CHECK(rig.host.texts[TextSensorType::REPORTED_MODE] == "Sleep");
  CHECK(rig.host.texts[TextSensorType::ERROR_MESSAGE] == "No reported MCU fault");
  rig.platform.now = 16400;
  device.tick(16400);
  CHECK(!rig.host.binaries[BinarySensorType::MCU_CONNECTION]);
  CHECK(std::isnan(rig.host.sensors[SensorType::HUMIDITY]));
  CHECK(std::isnan(rig.host.numbers[NumberType::WARM_LEVEL]));
  CHECK(std::isnan(rig.host.numbers[NumberType::HUMIDITY_TARGET]));
  CHECK(rig.host.texts[TextSensorType::REPORTED_MODE] == "Unknown");
  CHECK(rig.host.texts[TextSensorType::ERROR_MESSAGE] == "Unknown");
  CHECK(rig.host.texts[TextSensorType::TIMER_DURATION_CURRENT] == "Unknown");
  CHECK(std::isnan(rig.host.numbers[NumberType::TIMER]));
  CHECK(rig.platform.acks() == 0);

  report(3, 1, 16500);
  CHECK(rig.host.numbers[NumberType::WARM_LEVEL] == 2);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 66);
  CHECK(rig.host.texts[TextSensorType::REPORTED_MODE] == "Sleep");
  CHECK(rig.host.texts[TextSensorType::ERROR_MESSAGE] == "No reported MCU fault");
  rig.feed(running_timer, 16600);
  rig.platform.now = 17400;
  device.tick(17400);
  CHECK(rig.host.numbers[NumberType::TIMER] == 1);

  // The MCU is still reachable, but the expiry confirmation never arrived.
  report(3, 1, 86600);
  device.tick(86600);
  CHECK(rig.host.binaries[BinarySensorType::MCU_CONNECTION]);
  CHECK(rig.host.texts[TextSensorType::TIMER_DURATION_CURRENT] == "Unknown");
  CHECK(std::isnan(rig.host.numbers[NumberType::TIMER]));

  rig.feed(cleared_timer, 86700);
  rig.platform.now = 87600;
  device.tick(87600);
  CHECK(rig.host.texts[TextSensorType::TIMER_DURATION_CURRENT] == "Off");
  CHECK(rig.host.numbers[NumberType::TIMER] == 0);
}

static void test_lv600s_deferred_fan_cancelled() {
  // Same fixed status layout as panel-mode-timer.csv, with synthetic power
  // and water changes during a wake-up.
  const auto frame = hex("A5 12 EE 18 00 A3 01 10 41 00 38 00 01 01 00 00 64 00 64 32 13 01 05 00 00 00 00 00 00 00");
  enum class Abort { POWER_OFF, WATER_SHORTAGE, UNSAFE_STATUS_BURST, TIMEOUT };
  for (const auto cause : {Abort::POWER_OFF, Abort::WATER_SHORTAGE, Abort::UNSAFE_STATUS_BURST, Abort::TIMEOUT}) {
    Rig rig("LV600S");
    auto status = frame;
    status[13] = 0;
    levoit_finalize_message(status, status[2]);
    rig.feed(status, 1);
    if (cause == Abort::WATER_SHORTAGE)
      rig.device.on_fan_command(-1, 9, -1);
    else
      rig.device.on_fan_command(-1, -1, 1);
    CHECK(rig.platform.last_with(0x00, 0xA0));
    if (cause == Abort::POWER_OFF) {
      rig.device.on_fan_command(0, -1, -1);
    } else if (cause == Abort::WATER_SHORTAGE || cause == Abort::UNSAFE_STATUS_BURST) {
      if (cause == Abort::UNSAFE_STATUS_BURST) rig.feed(frame, 2); // Wake confirmed before the unsafe report
      status[15] = 1;
      levoit_finalize_message(status, status[2]);
      rig.feed(status, 3);
    } else {
      rig.platform.now = 5002;
      rig.device.tick(2502);
      rig.device.tick(5002);
    }
    const uint32_t now = rig.platform.now + 1;
    status[13] = 1;
    status[15] = 0;
    levoit_finalize_message(status, status[2]);
    rig.feed(status, now);
    rig.device.tick(now);
    CHECK(!rig.platform.last_with(0x82, 0x40) && !rig.platform.last_with(0x60, 0xA2));
  }
}

// Full MCU frames from devices/levoit-superior-6000s/uart/ (MCU 1.0.9).
static void test_superior_capture() {
  Rig rig("SUPERIOR6000S");
  // 00-idle-off, 2026-11-27T15:30:51.688+00:00
  rig.feed(hex("A5 22 EA 5D 00 0C 02 30 55 00 00 01 01 01 03 09 00 01 02 01 00 03 01 00 04 01 00 05 02 01 00 06 01 01 07 01 00 08 01 2D 09 01 3A 0A 01 11 0B 01 01 0C 01 00 11 01 00 13 01 01 14 05 20 1C 00 02 01 15 01 01 16 01 78 17 01 62 18 01 00 1E 02 AC 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00 2C 01 3A"), 1000);
  CHECK(rig.host.fan_power == 0 && rig.host.fan_speed == 0 && rig.host.fan_mode == 0);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == false);
  // 02-power-on-manual-1, 2026-11-27T15:31:17.043+00:00
  rig.feed(hex("A5 22 EC 5D 00 06 02 30 55 00 00 01 01 01 03 09 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 2D 09 01 3A 0A 01 11 0B 01 01 0C 01 01 11 01 00 13 01 01 14 05 20 1C 00 02 01 15 01 01 16 01 78 17 01 62 18 01 00 1E 02 AC 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00 2C 01 3A"), 2000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 1 && rig.host.fan_mode == 0);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == true);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == false);
  // 03-power-off-after-on, 2026-11-27T15:31:33.508+00:00
  rig.feed(hex("A5 22 EF 5D 00 0B 02 30 55 00 00 01 01 01 03 09 00 01 02 01 00 03 01 00 04 01 00 05 02 01 00 06 01 01 07 01 00 08 01 2D 09 01 38 0A 01 11 0B 01 01 0C 01 00 11 01 00 13 01 01 14 05 20 1C 00 02 01 15 01 01 16 01 78 17 01 62 18 01 00 1E 02 AC 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00 2C 01 38"), 3000);
  CHECK(rig.host.fan_power == 0 && rig.host.fan_speed == 0 && rig.host.fan_mode == 0);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == false);
  // 04-manual-5, 2026-11-27T15:31:51.772+00:00
  rig.feed(hex("A5 22 F1 5D 00 FB 02 30 55 00 00 01 01 01 03 09 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 2D 09 01 39 0A 01 11 0B 01 01 0C 01 05 11 01 00 13 01 01 14 05 20 1C 00 02 01 15 01 05 16 01 78 17 01 62 18 01 00 1E 02 AC 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00 2C 01 39"), 4000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 5 && rig.host.fan_mode == 0);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == true);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == false);
  // 05-auto, 2026-11-27T15:32:07.055+00:00
  rig.feed(hex("A5 22 F4 5D 00 E8 02 30 55 00 00 01 01 01 03 09 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 3C 09 01 38 0A 01 11 0B 01 04 0C 01 05 11 01 00 13 01 01 14 05 20 1C 00 02 01 15 01 05 16 01 78 17 01 62 18 01 00 1E 02 AC 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00 2C 01 38"), 5000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 5 && rig.host.fan_mode == 2);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == true);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == false);
  // 06-auto-to-manual-1, 2026-11-27T15:32:24.511+00:00
  rig.feed(hex("A5 22 F6 5D 00 E9 02 30 55 00 00 01 01 01 03 09 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 3C 09 01 39 0A 01 11 0B 01 01 0C 01 01 11 01 00 13 01 01 14 05 20 1C 00 02 01 15 01 01 16 01 78 17 01 62 18 01 00 1E 02 B2 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00 2C 01 39"), 6000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 1 && rig.host.fan_mode == 0);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == true);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == false);
  // 08-off-with-auto-dry, 2026-11-27T15:33:07.240+00:00
  const Bytes drying = hex("A5 22 FC 5D 00 E7 02 30 55 00 00 01 01 01 03 09 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 00 08 01 3C 09 01 38 0A 01 11 0B 01 01 0C 01 01 11 01 00 13 01 01 14 05 1F 1C 01 01 01 15 01 01 16 01 78 17 01 62 18 01 00 1E 02 B2 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00 2C 01 38");
  rig.feed(drying, 7000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 1 && rig.host.fan_mode == 6);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == true);
  CHECK(rig.host.switches[SwitchType::AUTO_DRY_POWER_OFF] == true);
  CHECK(rig.device.get_dry_remaining() == 7199); // tag 14: 1F 1C, excluding auto-dry flag
  // Repeated off while drying: the unchanged push is suppressed during grace,
  // but neither the core nor the host may optimistically report power off.
  const int reports = rig.host.fan_reports;
  const auto cadr = rig.device.calculate_current_cadr_per_hour();
  rig.device.on_fan_command(0, -1, -1);
  CHECK(rig.device.state().fan.power == 1 && rig.host.fan_power == 1);
  rig.feed(drying, 7100);
  CHECK(rig.host.fan_reports == reports);
  CHECK(rig.device.state().fan.power == 1 && rig.host.fan_power == 1);
  CHECK(rig.device.calculate_current_cadr_per_hour() == cadr);
  rig.device.on_fan_command(0, -1, -1);
  CHECK(rig.device.state().fan.power == 1);
  // 10-full-off-after-drying, 2026-11-27T15:33:31.709+00:00
  rig.feed(hex("A5 22 00 5D 00 FC 02 30 55 00 00 01 01 01 03 09 00 01 02 01 00 03 01 00 04 01 00 05 02 01 00 06 01 01 07 01 00 08 01 3C 09 01 39 0A 01 11 0B 01 01 0C 01 00 11 01 00 13 01 01 14 05 07 1C 00 02 01 15 01 01 16 01 78 17 01 62 18 01 00 1E 02 B2 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00 2C 01 39"), 8000);
  CHECK(rig.host.fan_power == 0 && rig.host.fan_speed == 0 && rig.host.fan_mode == 0);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == false);
  CHECK(rig.host.switches[SwitchType::AUTO_DRY_POWER_OFF] == false);
  CHECK(rig.host.texts[TextSensorType::MCU_VERSION] == "1.0.9");
}

// Replay dry_controls.txt: Manual, High start, Low start, High/Low changes.
static void test_superior_dry_controls_capture() {
  Rig rig("SUPERIOR6000S");
  // baseline, 2026-11-27T16:43:24.734+00:00
  rig.feed(hex("A5 22 6A 5D 00 89 02 30 55 00 00 01 01 01 03 09 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 2D 09 01 39 0A 01 11 0B 01 01 0C 01 01 11 01 00 13 01 01 14 05 20 1C 00 02 02 15 01 01 16 01 78 17 01 62 18 01 00 1E 02 AC 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00 2C 01 39"), 1000);
  CHECK(rig.host.fan_mode == 0);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == false);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == true);
  CHECK(rig.device.get_dry_remaining() == 7200);
  CHECK(rig.device.get_dry_level_preference() == 1);
  // 01-manual-to-dry-high, 2026-11-27T16:43:34.702+00:00
  rig.feed(hex("A5 22 6C 5D 00 B9 02 30 55 00 00 01 01 01 03 09 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 00 08 01 2D 09 01 38 0A 01 11 0B 01 01 0C 01 01 11 01 00 13 01 01 14 05 07 07 00 01 02 15 01 01 16 01 78 17 01 62 18 01 00 1E 02 AC 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00 2C 01 38"), 2000);
  CHECK(rig.host.fan_mode == 6);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == true);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.device.get_dry_remaining() == 1799);
  CHECK(rig.device.get_dry_level_preference() == 1);
  // 04-fixed-manual-to-dry-low, 2026-11-27T16:45:44.687+00:00
  rig.feed(hex("A5 22 79 5D 00 7A 02 30 55 00 00 01 01 01 03 09 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 00 08 01 2D 09 01 38 0A 01 11 0B 01 01 0C 01 01 11 01 00 13 01 01 14 05 1F 1C 00 01 01 15 01 01 16 01 78 17 01 62 18 01 00 1E 02 B2 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00 2C 01 38"), 3000);
  CHECK(rig.host.fan_mode == 6);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == true);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.device.get_dry_remaining() == 7199);
  CHECK(rig.device.get_dry_level_preference() == 0);
  // 05-fixed-active-select-high, 2026-11-27T16:46:08.546+00:00
  rig.feed(hex("A5 22 7C 5D 00 A4 02 30 55 00 00 01 01 01 03 09 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 00 08 01 2D 09 01 38 0A 01 11 0B 01 01 0C 01 01 11 01 00 13 01 01 14 05 07 07 00 01 02 15 01 01 16 01 78 17 01 62 18 01 00 1E 02 B2 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00 2C 01 37"), 4000);
  CHECK(rig.host.fan_mode == 6);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == true);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.device.get_dry_remaining() == 1799);
  CHECK(rig.device.get_dry_level_preference() == 1);
  // 06-fixed-active-select-low, 2026-11-27T16:46:23.356+00:00
  rig.feed(hex("A5 22 7F 5D 00 74 02 30 55 00 00 01 01 01 03 09 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 00 08 01 2D 09 01 38 0A 01 11 0B 01 01 0C 01 01 11 01 00 13 01 01 14 05 1F 1C 00 01 01 15 01 01 16 01 78 17 01 62 18 01 00 1E 02 B2 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00 2C 01 38"), 5000);
  CHECK(rig.host.fan_mode == 6);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == true);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.device.get_dry_remaining() == 7199);
  CHECK(rig.device.get_dry_level_preference() == 0);
}

// Synthetic malformed-field and command-emission checks.
static void test_superior_power_and_commands() {
  Rig rig("SUPERIOR6000S");
  auto report = [&rig](Bytes payload, uint32_t now) {
    Bytes f(10 + payload.size(), 0);
    f[0] = 0xA5; f[1] = 0x22;
    f[3] = static_cast<uint8_t>(payload.size() + 4);
    f[6] = 2; f[7] = 0x30; f[8] = 0x55;
    std::copy(payload.begin(), payload.end(), f.begin() + 10);
    levoit_finalize_message(f, 7);
    rig.feed(f, now);
  };
  report({0x00, 1, 1, 0x02, 1, 0}, 1000);
  CHECK(rig.host.fan_power == 0);
  report({0x00, 1, 1, 0x02, 1, 1}, 2000);
  CHECK(rig.host.fan_power == 1);
  report({0x00, 1, 1, 0x02, 1, 0}, 3000);
  CHECK(rig.host.fan_power == 0);
  // Synthetic compatibility cases: no non-1.0.9 hardware capture is available.
  report({0x00, 1, 1}, 4000); // legacy tag-only on
  CHECK(rig.host.fan_power == 1);
  report({0x00, 1, 0}, 4100); // legacy tag-only off
  CHECK(rig.host.fan_power == 0);
  report({0x02, 1, 0, 0x00, 1, 1}, 4200); // tag 02 wins in reverse order too
  CHECK(rig.host.fan_power == 0);
  report({0x00, 1, 0, 0x02, 1, 1}, 4300); // conflicting legacy off
  CHECK(rig.host.fan_power == 1);
  report({0x02, 1, 2, 0x00, 1, 0}, 4400); // invalid tag 02: valid legacy fallback
  CHECK(rig.host.fan_power == 0);
  report({0x00, 1, 1, 0x02, 2, 0, 0}, 4500); // invalid tag 02 width
  CHECK(rig.host.fan_power == 1);
  report({0x00, 1, 0}, 4600);
  report({0x00, 1, 2}, 4700); // invalid legacy enum
  CHECK(rig.host.fan_power == 0);
  report({0x00, 2, 1, 0}, 4800); // invalid legacy width
  CHECK(rig.host.fan_power == 0);
  report({0x09, 1, 45}, 4900); // neither power field: retain state
  CHECK(rig.host.fan_power == 0);
  report({0x02, 1, 2}, 5000); // invalid enum: do not invent a state
  CHECK(rig.host.fan_power == 0);
  report({0x02, 2, 1, 0}, 6000); // invalid width
  CHECK(rig.host.fan_power == 0);
  // Tag 0x1F (Auto Dry Water Empty): valid 0/1 toggle; invalid enum/width ignored.
  report({0x1F, 1, 1}, 6020);
  CHECK(rig.host.switches[SwitchType::AUTO_DRY_WATER_EMPTY] == true);
  report({0x1F, 1, 2}, 6040); // invalid enum
  CHECK(rig.host.switches[SwitchType::AUTO_DRY_WATER_EMPTY] == true);
  report({0x1F, 2, 0, 0}, 6060); // invalid width
  CHECK(rig.host.switches[SwitchType::AUTO_DRY_WATER_EMPTY] == true);
  report({0x1F, 1, 0}, 6080);
  CHECK(rig.host.switches[SwitchType::AUTO_DRY_WATER_EMPTY] == false);

  // A level preference while inactive must survive subsequent MCU reports.
  report({0x14, 5, 0x1F, 0x1C, 1, 2, 1}, 6100);
  CHECK(rig.device.get_dry_remaining() == 7199);
  rig.platform.tx.clear();
  rig.device.on_select_command(SelectType::DRY_LEVEL, 1);
  CHECK(rig.platform.tx.empty()); // sending the level here would start drying
  report({0x14, 5, 0x1E, 0x1C, 0, 2, 1}, 6200);
  CHECK(rig.device.get_dry_level_preference() == 1);
  uint32_t level = 0;
  CHECK(rig.device.state().get_select(SelectType::DRY_LEVEL, level) && level == 1);
  rig.platform.tx.clear();
  rig.device.on_fan_command(-1, -1, 6);
  CHECK(rig.platform.tx.size() == 1);
  if (rig.platform.tx.size() == 1)
    CHECK(Bytes(rig.platform.tx[0].begin() + 6, rig.platform.tx[0].end()) ==
          Bytes({2, 0x46, 0x55, 0, 2, 1, 2}));
  report({0x14, 5, 0x07, 0x07, 0, 1, 2}, 6300);
  CHECK(rig.device.get_dry_remaining() == 1799);
  rig.platform.tx.clear();
  rig.device.on_select_command(SelectType::DRY_LEVEL, 0);
  CHECK(rig.platform.tx.size() == 1);
  if (rig.platform.tx.size() == 1)
    CHECK(Bytes(rig.platform.tx[0].begin() + 6, rig.platform.tx[0].end()) ==
          Bytes({2, 0x46, 0x55, 0, 2, 1, 1}));
  report({0x14, 5, 0x1F, 0x1C, 0, 1, 1}, 6400);
  CHECK(rig.device.get_dry_level_preference() == 0);
  CHECK(rig.device.get_dry_remaining() == 7199);
  // Short fields leave the decoded countdown alone.
  report({0x14, 4, 0, 0, 1, 2}, 6500);
  CHECK(rig.device.get_dry_remaining() == 7199);

  rig.platform.tx.clear();
  rig.device.on_fan_command(1, 1, 0);
  CHECK(rig.device.state().fan.power == 0); // wait for the MCU, including on requests
  CHECK(rig.platform.tx.size() == 3);
  if (rig.platform.tx.size() == 3) {
    // Power, Manual, speed 1, in that order; compare command and payload.
    const Bytes commands[] = {{2, 0, 0x50}, {2, 0x32, 0x55}, {2, 0x33, 0x55}};
    for (size_t i = 0; i < 3; i++) {
      const auto &f = rig.platform.tx[i];
      CHECK(f.size() == 13);
      if (f.size() == 13) {
        CHECK(Bytes(f.begin() + 6, f.begin() + 9) == commands[i]);
        CHECK(Bytes(f.begin() + 10, f.end()) == Bytes({1, 1, 1}));
        CHECK(f[5] == levoit_checksum(f.data(), f.size()));
      }
    }
  }
  rig.platform.tx.clear();
  rig.device.on_fan_command(0, -1, -1);
  CHECK(rig.platform.tx.size() == 1);
  if (rig.platform.tx.size() == 1)
    CHECK(rig.platform.tx[0].back() == 0);
  // An explicit retry must still reach the wire when core state is already off.
  rig.device.on_fan_command(0, -1, -1);
  CHECK(rig.platform.tx.size() == 2);
  report({0x00, 1, 1, 0x02, 1, 1}, 7000);
  CHECK(rig.host.fan_power == 1); // MCU still running after the off request
  report({0x00, 1, 1, 0x02, 1, 0}, 8000);
  CHECK(rig.host.fan_power == 0);
}

// Humidity mode, the two Superior selects and the timer in hours (discussion #78).
static void test_superior_humidity_selects_timer() {
  Rig rig("SUPERIOR6000S");
  auto report = [&rig](Bytes payload, uint32_t now) {
    Bytes f(10 + payload.size(), 0);
    f[0] = 0xA5; f[1] = 0x22;
    f[3] = static_cast<uint8_t>(payload.size() + 4);
    f[6] = 2; f[7] = 0x30; f[8] = 0x55;
    std::copy(payload.begin(), payload.end(), f.begin() + 10);
    levoit_finalize_message(f, 7);
    rig.feed(f, now);
  };
  auto sent = [&rig](const Bytes &cmd_and_payload) {
    CHECK(rig.platform.tx.size() == 1);
    if (rig.platform.tx.size() == 1)
      CHECK(Bytes(rig.platform.tx[0].begin() + 6, rig.platform.tx[0].end()) == cmd_and_payload);
    rig.platform.tx.clear();
  };
  // MCU mode 3 (Humidity) reaches the fan as mode 3, and mode 3 sends it back.
  report({0x02, 1, 1, 0x0B, 1, 3}, 1000);
  CHECK(rig.host.fan_mode == 3);
  rig.platform.tx.clear();
  rig.device.on_fan_command(-1, -1, 3);
  sent({2, 0x32, 0x55, 0, 1, 1, 3});
  // Select index = wire value - 1, both ways.
  report({0x13, 1, 2, 0x21, 1, 2}, 2000);
  uint32_t idx = 9;
  CHECK(rig.device.state().get_select(SelectType::AUTO_PROFILE, idx) && idx == 1);
  CHECK(rig.device.state().get_select(SelectType::HUMIDITY_SUBTYPE, idx) && idx == 1);
  rig.platform.tx.clear(); // the status ACK
  rig.device.on_select_command(SelectType::AUTO_PROFILE, 0);
  sent({2, 0x37, 0x55, 0, 1, 1, 1});
  rig.device.on_select_command(SelectType::HUMIDITY_SUBTYPE, 1);
  sent({2, 0x37, 0x55, 0, 2, 1, 2});
  // The timer number is in hours: 2 h is 7,200 s on the wire.
  rig.device.on_number_command(NumberType::TIMER, 2);
  sent({2, 0x19, 0x50, 0, 1, 4, 0x20, 0x1C, 0, 0});
}

// Superior 6000S MCU filter life (tag 0x17) drives FILTER_LOW (< 5%) and is
// not overwritten by the ESP CADR estimator; reset_filter_stats also reaches
// the MCU via has_mcu_filter_reset(). Other models keep CADR-driven FILTER_LOW.
static void test_superior_mcu_filter() {
  Rig rig("SUPERIOR6000S");
  auto report = [&rig](Bytes payload, uint32_t now) {
    Bytes f(10 + payload.size(), 0);
    f[0] = 0xA5; f[1] = 0x22;
    f[3] = static_cast<uint8_t>(payload.size() + 4);
    f[6] = 2; f[7] = 0x30; f[8] = 0x55;
    std::copy(payload.begin(), payload.end(), f.begin() + 10);
    levoit_finalize_message(f, 7);
    rig.feed(f, now);
  };

  CHECK(rig.device.has_mcu_filter_reset());

  // 5% MCU filter life -> not low
  report({0x17, 1, 5}, 1000);
  CHECK(rig.host.sensors[SensorType::FILTER_LIFE_MCU] == 5.0f);
  CHECK(rig.host.binaries.count(BinarySensorType::FILTER_LOW) == 1);
  CHECK(rig.host.binaries[BinarySensorType::FILTER_LOW] == false);

  // 4% MCU filter life -> low
  report({0x17, 1, 4}, 2000);
  CHECK(rig.host.sensors[SensorType::FILTER_LIFE_MCU] == 4.0f);
  CHECK(rig.host.binaries[BinarySensorType::FILTER_LOW] == true);

  // Periodic ESP CADR publish (at 100% ESP life) must NOT clear MCU FILTER_LOW
  rig.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 6);
  rig.device.publish_filter_stats_now();
  CHECK(rig.host.binaries[BinarySensorType::FILTER_LOW] == true);

  // Invalid 0x17 values (> 100 or wrong length) are ignored
  report({0x17, 1, 101}, 3000);
  CHECK(rig.host.sensors[SensorType::FILTER_LIFE_MCU] == 4.0f);
  CHECK(rig.host.binaries[BinarySensorType::FILTER_LOW] == true);
  report({0x17, 2, 50, 0}, 4000);
  CHECK(rig.host.sensors[SensorType::FILTER_LIFE_MCU] == 4.0f);
  CHECK(rig.host.binaries[BinarySensorType::FILTER_LOW] == true);

  // After MCU filter reset brings life back to 100% -> FILTER_LOW clears
  report({0x17, 1, 100}, 5000);
  CHECK(rig.host.sensors[SensorType::FILTER_LIFE_MCU] == 100.0f);
  CHECK(rig.host.binaries[BinarySensorType::FILTER_LOW] == false);

  // Other models keep ESP CADR-driven FILTER_LOW unchanged
  Rig core("CORE300S");
  core.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 6);
  core.device.begin();
  core.device.set_filter_percent(3);
  core.device.publish_filter_stats_now();
  CHECK(core.host.binaries.count(BinarySensorType::FILTER_LOW) == 1);
  CHECK(core.host.binaries[BinarySensorType::FILTER_LOW] == true);
  core.device.set_filter_percent(80);
  core.device.publish_filter_stats_now();
  CHECK(core.host.binaries[BinarySensorType::FILTER_LOW] == false);
}

// Superior 6000S timer expiry: minute updates while remaining > 0, then 5
// zero-timer updates at 1-second intervals followed by setDeviceOFF (~5 s
// after expiry, not 5 minutes late).
static void test_superior_timer_expiry() {
  Rig rig("SUPERIOR6000S");
  // Settle initial Wi-Fi LED state before recording timer TX frames.
  rig.platform.now = 1000;
  rig.device.tick(rig.platform.now);
  rig.platform.tx.clear();

  rig.device.on_number_command(NumberType::TIMER, 1.0f); // 3600 s
  CHECK(rig.platform.tx.size() == 1);
  rig.platform.tx.clear();

  // Before 60 s: no timer update sent.
  rig.platform.now = 59000;
  rig.device.tick(rig.platform.now);
  CHECK(rig.platform.tx.empty());

  // At 60 s: minute update pushes 3540 s (0x00000DD4).
  rig.platform.now = 61000;
  rig.device.tick(rig.platform.now);
  CHECK(rig.platform.tx.size() == 1);
  if (rig.platform.tx.size() == 1)
    CHECK(Bytes(rig.platform.tx[0].begin() + 6, rig.platform.tx[0].end()) ==
          Bytes({2, 0x19, 0x50, 0, 1, 4, 0xD4, 0x0D, 0, 0}));
  rig.platform.tx.clear();

  // At 59 min: pushes 60 s (0x0000003C).
  rig.platform.now = 1000 + 59u * 60000u;
  rig.device.tick(rig.platform.now);
  CHECK(rig.platform.tx.size() == 1);
  if (rig.platform.tx.size() == 1)
    CHECK(Bytes(rig.platform.tx[0].begin() + 6, rig.platform.tx[0].end()) ==
          Bytes({2, 0x19, 0x50, 0, 1, 4, 0x3C, 0, 0, 0}));
  rig.platform.tx.clear();

  // At 60 min (expiry): sends 5 zero-timer updates at 1-second intervals.
  const Bytes zero_cmd = {2, 0x19, 0x50, 0, 1, 4, 0, 0, 0, 0};
  const uint32_t expiry = 1000 + 3600u * 1000u;
  for (uint32_t i = 0; i < 5; i++)
  {
    if (i > 0)
    {
      // Sub-second tick must not send early.
      rig.platform.now = expiry + i * 1000u - 100u;
      rig.device.tick(rig.platform.now);
      CHECK(rig.platform.tx.empty());
    }
    rig.platform.now = expiry + i * 1000u;
    rig.device.tick(rig.platform.now);
    CHECK(rig.platform.tx.size() == 1);
    if (rig.platform.tx.size() == 1)
      CHECK(Bytes(rig.platform.tx[0].begin() + 6, rig.platform.tx[0].end()) == zero_cmd);
    rig.platform.tx.clear();
  }

  // 1 s after the 5th zero: timer clears and sends setDeviceOFF.
  rig.platform.now = expiry + 4500u;
  rig.device.tick(rig.platform.now);
  CHECK(rig.platform.tx.empty());

  rig.platform.now = expiry + 5000u;
  rig.device.tick(rig.platform.now);
  CHECK(rig.platform.tx.size() == 1);
  if (rig.platform.tx.size() == 1)
    CHECK(Bytes(rig.platform.tx[0].begin() + 6, rig.platform.tx[0].end()) ==
          Bytes({2, 0x00, 0x50, 0, 1, 1, 0}));
  CHECK(rig.host.numbers[NumberType::TIMER] == 0.0f);
  CHECK(rig.host.sensors[SensorType::TIMER_CURRENT] == 0.0f);
  CHECK(rig.host.texts[TextSensorType::TIMER_DURATION_CURRENT] == "Off");
  rig.platform.tx.clear();

  // Subsequent ticks do nothing once stopped.
  rig.platform.now = expiry + 70000u;
  rig.device.tick(rig.platform.now);
  CHECK(rig.platform.tx.empty());
}

// Status and panel-timer reports from
// devices/levoit-superior-6000s/uart/protocol_sheet_1.0.5.txt (MCU 1.0.5,
// Jyers' unit, issue #10). Comments name the file's sections.
static void test_superior_sheet_status() {
  Rig rig("SUPERIOR6000S");
  auto near = [](float a, float b) { return a > b - 0.01f && a < b + 0.01f; };
  uint32_t idx = 9;
  // s01-fan-level-5: Manual 5, everything at rest
  rig.feed(hex("A5 22 C5 5A 00 9E 02 30 55 00 00 01 01 01 03 05 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 37 09 01 34 0A 01 13 0B 01 01 0C 01 05 11 01 00 13 01 02 14 05 06 07 00 02 02 15 01 05 16 01 78 17 01 63 18 01 00 1E 02 C7 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00"), 1000);
  CHECK(rig.host.texts[TextSensorType::MCU_VERSION] == "1.0.5");
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 5 && rig.host.fan_mode == 0);
  CHECK(rig.host.sensors[SensorType::HUMIDITY] == 52);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 55);
  CHECK(near(rig.host.sensors[SensorType::TEMPERATURE], 19.9f));
  CHECK(rig.host.sensors[SensorType::FILTER_LIFE_MCU] == 99);
  CHECK(rig.host.switches[SwitchType::DISPLAY] == true);
  CHECK(rig.host.switches[SwitchType::CHILD_LOCK] == false);
  CHECK(rig.host.binaries[BinarySensorType::COVER_OPEN] == false);
  CHECK(rig.host.binaries[BinarySensorType::WATER_TANK_EMPTY] == false);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == true);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == false);
  CHECK(rig.host.switches[SwitchType::AUTO_DRY_POWER_OFF] == false);
  CHECK(rig.device.get_dry_remaining() == 1798);
  CHECK(rig.device.state().get_select(SelectType::AUTO_PROFILE, idx) && idx == 1);
  CHECK(rig.device.state().get_select(SelectType::HUMIDITY_SUBTYPE, idx) && idx == 0);
  // s03-temp-reads-68-0f-17-8c: tag 1E is tenths of a degree
  rig.feed(hex("A5 22 A1 5A 00 D5 02 30 55 00 00 01 01 01 03 05 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 37 09 01 40 0A 01 11 0B 01 01 0C 01 01 11 01 00 13 01 02 14 05 06 07 00 02 02 15 01 01 16 01 78 17 01 63 18 01 00 1E 02 B2 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00"), 2000);
  CHECK(near(rig.host.sensors[SensorType::TEMPERATURE], 17.8f));
  CHECK(rig.host.sensors[SensorType::HUMIDITY] == 64);
  CHECK(rig.host.fan_speed == 1);
  // s11-auto-mode-home: tag 13 is 1 for Home
  rig.feed(hex("A5 22 ED 5A 00 7F 02 30 55 00 00 01 01 01 03 05 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 3C 09 01 37 0A 01 12 0B 01 04 0C 01 05 11 01 00 13 01 01 14 05 06 07 00 02 02 15 01 01 16 01 78 17 01 63 18 01 00 1E 02 B9 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00"), 3000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 5 && rig.host.fan_mode == 2);
  CHECK(rig.device.state().get_select(SelectType::AUTO_PROFILE, idx) && idx == 0);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 60);
  // s12-auto-mode-away: Away, idle: running speed 0, not humidifying
  rig.feed(hex("A5 22 FF 5A 00 6F 02 30 55 00 00 01 01 01 03 05 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 00 08 01 37 09 01 37 0A 01 13 0B 01 04 0C 01 00 11 01 00 13 01 02 14 05 06 07 00 02 02 15 01 01 16 01 78 17 01 63 18 01 00 1E 02 C0 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00"), 4000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 0 && rig.host.fan_mode == 2);
  CHECK(rig.device.state().get_select(SelectType::AUTO_PROFILE, idx) && idx == 1);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  // s13-filter-life-99: Sleep; display setting on, screen dark (tag 05 01 00)
  rig.feed(hex("A5 22 57 5A 00 1C 02 30 55 00 00 01 01 01 03 05 00 01 02 01 01 03 01 00 04 01 00 05 02 01 00 06 01 01 07 01 01 08 01 37 09 01 3B 0A 01 12 0B 01 02 0C 01 01 11 01 00 13 01 02 14 05 06 07 00 02 02 15 01 01 16 01 78 17 01 63 18 01 00 1E 02 B9 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00"), 5000);
  CHECK(rig.host.fan_mode == 1);
  CHECK(rig.host.switches[SwitchType::DISPLAY] == true);
  // s14-filter-life-100
  rig.feed(hex("A5 22 5D 5A 00 15 02 30 55 00 00 01 01 01 03 05 00 01 02 01 01 03 01 00 04 01 00 05 02 01 00 06 01 01 07 01 01 08 01 37 09 01 3B 0A 01 12 0B 01 02 0C 01 01 11 01 00 13 01 02 14 05 06 07 00 02 02 15 01 01 16 01 78 17 01 64 18 01 00 1E 02 B9 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00"), 6000);
  CHECK(rig.host.sensors[SensorType::FILTER_LIFE_MCU] == 100);
  // s16-dry-mode-high: tag 14 FB 06 00 01 02 = 1,787 s, active, High
  rig.feed(hex("A5 22 82 5A 00 00 02 30 55 00 00 01 01 01 03 05 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 00 08 01 37 09 01 39 0A 01 12 0B 01 02 0C 01 00 11 01 00 13 01 02 14 05 FB 06 00 01 02 15 01 01 16 01 78 17 01 64 18 01 00 1E 02 B9 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00"), 7000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_mode == 6);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == true);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.device.get_dry_remaining() == 1787);
  CHECK(rig.device.get_dry_level_preference() == 1);
  // s17-dry-mode-low: 1F 1C 00 01 01 = 7,199 s, active, Low
  rig.feed(hex("A5 22 87 5A 00 C4 02 30 55 00 00 01 01 01 03 05 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 00 08 01 37 09 01 37 0A 01 12 0B 01 02 0C 01 00 11 01 00 13 01 02 14 05 1F 1C 00 01 01 15 01 01 16 01 78 17 01 64 18 01 00 1E 02 B9 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00"), 8000);
  CHECK(rig.host.fan_mode == 6);
  CHECK(rig.device.get_dry_remaining() == 7199);
  CHECK(rig.device.get_dry_level_preference() == 0);
  // s24-display-off: setting off (tag 05 00 00); drying stopped, Low kept
  rig.feed(hex("A5 22 78 5A 00 98 02 30 55 00 00 01 01 01 03 05 00 01 02 01 01 03 01 00 04 01 00 05 02 00 00 06 01 01 07 01 01 08 01 37 09 01 3E 0A 01 11 0B 01 01 0C 01 01 11 01 00 13 01 02 14 05 60 17 00 02 01 15 01 01 16 01 78 17 01 64 18 01 00 1E 02 B2 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00"), 9000);
  CHECK(rig.host.switches[SwitchType::DISPLAY] == false);
  CHECK(rig.host.fan_mode == 0);
  CHECK(rig.host.binaries[BinarySensorType::DRY_ACTIVE] == false);
  CHECK(rig.device.get_dry_level_preference() == 0);
  // s26-display-lock-enabled
  rig.feed(hex("A5 22 61 5A 00 BA 02 30 55 00 00 01 01 01 03 05 00 01 02 01 01 03 01 00 04 01 00 05 02 00 00 06 01 01 07 01 01 08 01 37 09 01 40 0A 01 10 0B 01 01 0C 01 01 11 01 00 13 01 02 14 05 60 17 00 02 01 15 01 01 16 01 78 17 01 64 18 01 01 1E 02 A5 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00"), 10000);
  CHECK(rig.host.switches[SwitchType::CHILD_LOCK] == true);
  // s27-humidity-mode-smart, s28-humidity-mode-fan: tag 21 is 1 / 2
  rig.feed(hex("A5 22 98 5A 00 81 02 30 55 00 00 01 01 01 03 05 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 00 08 01 32 09 01 3E 0A 01 11 0B 01 03 0C 01 00 11 01 00 13 01 02 14 05 60 17 00 02 01 15 01 01 16 01 78 17 01 64 18 01 00 1E 02 AC 00 1F 01 00 20 01 00 21 01 01 27 04 00 00 00 00"), 11000);
  CHECK(rig.host.fan_mode == 3);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 50);
  CHECK(rig.device.state().get_select(SelectType::HUMIDITY_SUBTYPE, idx) && idx == 0);
  rig.feed(hex("A5 22 9D 5A 00 76 02 30 55 00 00 01 01 01 03 05 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 00 08 01 32 09 01 3E 0A 01 11 0B 01 03 0C 01 05 11 01 00 13 01 02 14 05 60 17 00 02 01 15 01 01 16 01 78 17 01 64 18 01 00 1E 02 AC 00 1F 01 00 20 01 00 21 01 02 27 04 00 00 00 00"), 12000);
  CHECK(rig.host.fan_mode == 3 && rig.host.fan_speed == 5);
  CHECK(rig.device.state().get_select(SelectType::HUMIDITY_SUBTYPE, idx) && idx == 1);
  // s33-powered-off, s34-water-tank-empty, s35-cover-lifted
  rig.feed(hex("A5 22 91 5A 00 9E 02 30 55 00 00 01 01 01 03 05 00 01 02 01 00 03 01 00 04 01 00 05 02 01 00 06 01 01 07 01 00 08 01 32 09 01 36 0A 01 15 0B 01 03 0C 01 00 11 01 00 13 01 02 14 05 20 1C 00 02 02 15 01 01 16 01 78 17 01 64 18 01 00 1E 02 D5 00 1F 01 00 20 01 00 21 01 02 27 04 00 00 00 00"), 13000);
  CHECK(rig.host.fan_power == 0);
  CHECK(rig.host.binaries[BinarySensorType::WATER_TANK_EMPTY] == false);
  rig.feed(hex("A5 22 D5 5A 00 59 02 30 55 00 00 01 01 01 03 05 00 01 02 01 00 03 01 00 04 01 01 05 02 01 00 06 01 01 07 01 00 08 01 32 09 01 36 0A 01 15 0B 01 03 0C 01 00 11 01 00 13 01 02 14 05 20 1C 00 02 02 15 01 01 16 01 78 17 01 64 18 01 00 1E 02 D5 00 1F 01 00 20 01 00 21 01 02 27 04 00 00 00 00"), 14000);
  CHECK(rig.host.binaries[BinarySensorType::WATER_TANK_EMPTY] == true);
  CHECK(rig.host.binaries[BinarySensorType::COVER_OPEN] == false);
  rig.feed(hex("A5 22 E2 5A 00 4C 02 30 55 00 00 01 01 01 03 05 00 01 02 01 00 03 01 01 04 01 01 05 02 01 00 06 01 01 07 01 00 08 01 32 09 01 35 0A 01 15 0B 01 03 0C 01 00 11 01 00 13 01 02 14 05 20 1C 00 02 02 15 01 01 16 01 78 17 01 64 18 01 00 1E 02 D5 00 1F 01 00 20 01 00 21 01 02 27 04 00 00 00 00"), 15000);
  CHECK(rig.host.binaries[BinarySensorType::COVER_OPEN] == true);
  CHECK(rig.host.binaries[BinarySensorType::WATER_TANK_EMPTY] == true);

  // c29-panel-timer-5h, c30-panel-timer-7h, c28-panel-timer-stop (02 1B 50):
  // tag 01 total and tag 02 remaining, seconds LE; each one is acknowledged.
  const size_t acks = rig.platform.acks();
  rig.feed(hex("A5 22 13 10 00 71 02 1B 50 00 01 04 50 46 00 00 02 04 50 46 00 00"), 16000);
  CHECK(near(rig.host.numbers[NumberType::TIMER], 5.0f));
  CHECK(near(rig.host.sensors[SensorType::TIMER_CURRENT], 5.0f));
  rig.feed(hex("A5 22 2E 10 00 DE 02 1B 50 00 01 04 70 62 00 00 02 04 70 62 00 00"), 17000);
  CHECK(near(rig.host.numbers[NumberType::TIMER], 7.0f));
  CHECK(near(rig.host.sensors[SensorType::TIMER_CURRENT], 7.0f));
  rig.feed(hex("A5 22 F7 10 00 B9 02 1B 50 00 01 04 00 00 00 00 02 04 00 00 00 00"), 18000);
  CHECK(rig.host.numbers[NumberType::TIMER] == 0);
  CHECK(rig.host.sensors[SensorType::TIMER_CURRENT] == 0);
  CHECK(rig.platform.acks() == acks + 3);
  const Bytes *ack = rig.platform.last_with(0x1B, 0x50);
  CHECK(ack && ack->size() == 10 && (*ack)[1] == 0x12 && (*ack)[6] == 0x02);
}

// Stock-app commands from protocol_sheet_1.0.5.txt, byte for byte: at the
// sheet's sequence the builder gives the sheet's frame, checksum included.
static void test_superior_sheet_commands() {
  Rig rig("SUPERIOR6000S");
  const struct
  {
    CommandType cmd;
    const char *frame;
  } fixed[] = {
      {CommandType::setFanModeAuto, "A5 22 41 07 00 61 02 32 55 00 01 01 04"}, // c00
      {CommandType::setAutoProfileHome, "A5 22 42 07 00 5E 02 37 55 00 01 01 01"}, // c00
      {CommandType::setFanModeAuto, "A5 22 43 07 00 5F 02 32 55 00 01 01 04"}, // c01
      {CommandType::setAutoProfileAway, "A5 22 44 07 00 5B 02 37 55 00 01 01 02"}, // c01
      {CommandType::setFanModeSleep, "A5 22 45 07 00 5F 02 32 55 00 01 01 02"}, // c02
      {CommandType::setDryLevelLow, "A5 22 4D 07 00 43 02 46 55 00 02 01 01"}, // c03
      {CommandType::setDryLevelHigh, "A5 22 50 07 00 3F 02 46 55 00 02 01 02"}, // c04
      {CommandType::setFanModeHumidity, "A5 22 67 07 00 3C 02 32 55 00 01 01 03"}, // c05
      {CommandType::setHumiditySubtypeSmart, "A5 22 68 07 00 37 02 37 55 00 02 01 01"}, // c05
      {CommandType::setFanModeHumidity, "A5 22 65 07 00 3E 02 32 55 00 01 01 03"}, // c06
      {CommandType::setHumiditySubtypeFan, "A5 22 66 07 00 38 02 37 55 00 02 01 02"}, // c06
      {CommandType::setFanModeManual, "A5 22 75 07 00 30 02 32 55 00 01 01 01"}, // c09
      {CommandType::setDeviceFanLvl1, "A5 22 76 07 00 2E 02 33 55 00 01 01 01"}, // c10
      {CommandType::setDeviceFanLvl2, "A5 22 77 07 00 2C 02 33 55 00 01 01 02"}, // c11
      {CommandType::setDeviceFanLvl5, "A5 22 78 07 00 28 02 33 55 00 01 01 05"}, // c12
      {CommandType::setDisplayOff, "A5 22 7A 07 00 54 02 0F 50 00 01 01 00"}, // c13
      {CommandType::setDisplayOn, "A5 22 7B 07 00 52 02 0F 50 00 01 01 01"}, // c14
      {CommandType::setDisplayLockOff, "A5 22 7E 07 00 1E 02 40 51 00 01 01 00"}, // c15
      {CommandType::setDisplayLockOn, "A5 22 7D 07 00 1E 02 40 51 00 01 01 01"}, // c16
      {CommandType::setAutoDryPowerOffOn, "A5 22 81 07 00 10 02 46 55 00 01 01 01"}, // c17
      {CommandType::setAutoDryPowerOffOff, "A5 22 82 07 00 10 02 46 55 00 01 01 00"}, // c18
      {CommandType::setAutoDryWaterEmptyOn, "A5 22 83 07 00 0C 02 46 55 00 03 01 01"}, // c19
      {CommandType::setAutoDryWaterEmptyOff, "A5 22 84 07 00 0C 02 46 55 00 03 01 00"}, // c20
      {CommandType::resetFilter, "A5 22 9C 04 00 FD 02 44 55 00"}, // c21
      {CommandType::setDeviceON, "A5 22 AD 07 00 2F 02 00 50 00 01 01 01"}, // c22
      {CommandType::setDeviceOFF, "A5 22 AE 07 00 2F 02 00 50 00 01 01 00"}, // c23
  };
  for (const auto &row : fixed)
  {
    const Bytes want = hex(row.frame);
    messageUpCounter = want[2];
    CHECK(build_superior_command(&rig.device, row.cmd) == want);
  }
  // The target and the timer come from the number entities, in % and hours.
  const struct
  {
    NumberType type;
    float value;
    const char *frame;
  } numbers[] = {
      {NumberType::HUMIDITY_TARGET, 45, "A5 22 57 07 00 1E 02 36 55 00 01 01 2D"}, // c07
      {NumberType::HUMIDITY_TARGET, 55, "A5 22 58 07 00 13 02 36 55 00 01 01 37"}, // c08
      {NumberType::TIMER, 1.0f, "A5 22 B8 0A 00 E8 02 19 50 00 01 04 10 0E 00 00"}, // c24
      {NumberType::TIMER, 1.75f, "A5 22 C8 0A 00 42 02 19 50 00 01 04 9C 18 00 00"}, // c25
      {NumberType::TIMER, 2.5f, "A5 22 CB 0A 00 A8 02 19 50 00 01 04 28 23 00 00"}, // c26
      {NumberType::TIMER, 0.0f, "A5 22 BA 0A 00 04 02 19 50 00 01 04 00 00 00 00"}, // c27
  };
  for (const auto &row : numbers)
  {
    const Bytes want = hex(row.frame);
    messageUpCounter = want[2];
    rig.platform.tx.clear();
    rig.device.on_number_command(row.type, row.value);
    CHECK(rig.platform.tx.size() == 1);
    if (!rig.platform.tx.empty())
      CHECK(rig.platform.tx.front() == want);
  }
}

// Replay LEH-S601S-WCA / MCU 2.0.11 frames from
// devices/levoit-superior-6000s/uart/capture_2.0.11.txt: tag 0x1F toggles
// AUTO_DRY_WATER_EMPTY on 02 46 55 / 03 01 <0|1>, plus 0x08 target readback
// and 0x21 Humidity subtype (Smart / Fan) on the 107-byte (0x6F) status frame.
static void test_superior_mcu_2_0_11_capture() {
  Rig rig("SUPERIOR6000S");
  auto near = [](float a, float b) { return a > b - 0.01f && a < b + 0.01f; };
  uint32_t idx = 9;

  // 01-auto-dry-water-empty-off, 2026-12-16T01:10:09.004+00:00 (1F=01) -> 01:10:11.794 (1F=00)
  rig.feed(hex("A5 22 F3 6F 00 B0 02 30 55 00 00 01 02 01 03 0B 00 02 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 28 09 01 24 0A 01 13 0B 01 01 0C 01 09 11 01 00 13 01 01 14 05 20 1C 01 02 02 15 01 09 16 01 78 17 01 51 18 01 00 19 03 65 65 65 1B 01 02 1C 03 3A 4A 35 1D 03 46 68 03 1E 02 BE 00 1F 01 01 20 01 00 21 01 02 27 04 00 00 41 00 2C 01 24"), 1000);
  CHECK(rig.host.texts[TextSensorType::MCU_VERSION] == "2.0.11");
  CHECK(rig.host.switches[SwitchType::AUTO_DRY_WATER_EMPTY] == true);
  CHECK(rig.host.switches[SwitchType::AUTO_DRY_POWER_OFF] == true);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 9 && rig.host.fan_mode == 0);
  CHECK(rig.host.sensors[SensorType::HUMIDITY] == 36);
  CHECK(near(rig.host.sensors[SensorType::TEMPERATURE], 19.0f));
  CHECK(rig.host.sensors[SensorType::FILTER_LIFE_MCU] == 81);
  CHECK(rig.host.sensors[SensorType::FAN_OUTPUT] == 9);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 40);

  rig.feed(hex("A5 22 F4 6F 00 B0 02 30 55 00 00 01 02 01 03 0B 00 02 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 28 09 01 24 0A 01 13 0B 01 01 0C 01 09 11 01 00 13 01 01 14 05 20 1C 01 02 02 15 01 09 16 01 78 17 01 51 18 01 00 19 03 65 65 65 1B 01 02 1C 03 3A 4A 35 1D 03 46 68 03 1E 02 BE 00 1F 01 00 20 01 00 21 01 02 27 04 00 00 41 00 2C 01 24"), 2000);
  CHECK(rig.host.switches[SwitchType::AUTO_DRY_WATER_EMPTY] == false);

  // 02-auto-dry-water-empty-on, 2026-12-16T01:12:26.824+00:00 (1F=01)
  rig.feed(hex("A5 22 06 6F 00 9F 02 30 55 00 00 01 02 01 03 0B 00 02 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 28 09 01 25 0A 01 12 0B 01 01 0C 01 09 11 01 00 13 01 01 14 05 20 1C 01 02 02 15 01 09 16 01 78 17 01 51 18 01 00 19 03 65 65 65 1B 01 02 1C 03 3A 4A 35 1D 03 46 68 03 1E 02 BB 00 1F 01 01 20 01 00 21 01 02 27 04 00 00 41 00 2C 01 25"), 3000);
  CHECK(rig.host.switches[SwitchType::AUTO_DRY_WATER_EMPTY] == true);

  // Captured TX frames for AUTO_DRY_WATER_EMPTY OFF (01:10:11.679) and ON (01:12:26.672)
  Rig cmd_rig("SUPERIOR6000S");
  messageUpCounter = 0x32;
  cmd_rig.device.on_switch_command(SwitchType::AUTO_DRY_WATER_EMPTY, false);
  CHECK(cmd_rig.platform.tx.size() == 1 &&
        cmd_rig.platform.tx.front() == hex("A5 22 32 07 00 5E 02 46 55 00 03 01 00"));
  cmd_rig.platform.tx.clear();
  messageUpCounter = 0x45;
  cmd_rig.device.on_switch_command(SwitchType::AUTO_DRY_WATER_EMPTY, true);
  CHECK(cmd_rig.platform.tx.size() == 1 &&
        cmd_rig.platform.tx.front() == hex("A5 22 45 07 00 4A 02 46 55 00 03 01 01"));

  // 03-humidity-mode-and-target: 01:17:43.246 (target 50) -> 01:18:08.105 (target 35)
  rig.feed(hex("A5 22 43 6F 00 63 02 30 55 00 00 01 02 01 03 0B 00 02 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 32 09 01 25 0A 01 12 0B 01 03 0C 01 05 11 01 00 13 01 01 14 05 20 1C 01 02 02 15 01 07 16 01 78 17 01 51 18 01 00 19 03 65 65 65 1B 01 01 1C 03 3A 4A 35 1D 03 46 68 03 1E 02 B5 00 1F 01 01 20 01 00 21 01 02 27 04 00 00 41 00 2C 01 25"), 4000);
  CHECK(rig.host.fan_mode == 3 && rig.host.numbers[NumberType::HUMIDITY_TARGET] == 50);
  rig.feed(hex("A5 22 49 6F 00 6A 02 30 55 00 00 01 02 01 03 0B 00 02 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 23 09 01 27 0A 01 12 0B 01 03 0C 01 05 11 01 00 13 01 01 14 05 20 1C 01 02 02 15 01 07 16 01 78 17 01 51 18 01 00 19 03 65 65 65 1B 01 01 1C 03 3A 4A 35 1D 03 46 68 03 1E 02 B4 00 1F 01 01 20 01 00 21 01 02 27 04 00 00 41 00 2C 01 26"), 5000);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 35);

  // 04-humidity-subtype-smart-fan: Smart (21=01, 0C=1) -> Fan (21=02, 0C=5) -> Smart idle (0C=0, 07=0)
  rig.feed(hex("A5 22 4C 6F 00 6F 02 30 55 00 00 01 02 01 03 0B 00 02 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 23 09 01 26 0A 01 11 0B 01 03 0C 01 01 11 01 00 13 01 01 14 05 20 1C 01 02 02 15 01 07 16 01 78 17 01 51 18 01 00 19 03 65 65 65 1B 01 01 1C 03 3A 4A 35 1D 03 46 68 03 1E 02 B3 00 1F 01 01 20 01 00 21 01 01 27 04 00 00 41 00 2C 01 26"), 6000);
  CHECK(rig.device.state().get_select(SelectType::HUMIDITY_SUBTYPE, idx) && idx == 0);
  CHECK(rig.host.fan_speed == 1 && rig.host.binaries[BinarySensorType::HUMIDIFYING] == true);
  CHECK(rig.host.sensors[SensorType::FAN_OUTPUT] == 1);
  rig.feed(hex("A5 22 4E 6F 00 67 02 30 55 00 00 01 02 01 03 0B 00 02 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 23 09 01 27 0A 01 11 0B 01 03 0C 01 05 11 01 00 13 01 01 14 05 20 1C 01 02 02 15 01 07 16 01 78 17 01 51 18 01 00 19 03 65 65 65 1B 01 00 1C 03 3A 4A 35 1D 03 46 68 03 1E 02 B3 00 1F 01 01 20 01 00 21 01 02 27 04 00 00 41 00 2C 01 27"), 7000);
  CHECK(rig.device.state().get_select(SelectType::HUMIDITY_SUBTYPE, idx) && idx == 1);
  CHECK(rig.host.fan_speed == 5);
  CHECK(rig.host.sensors[SensorType::FAN_OUTPUT] == 5);
  rig.feed(hex("A5 22 54 6F 00 65 02 30 55 00 00 01 02 01 03 0B 00 02 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 00 08 01 23 09 01 2A 0A 01 11 0B 01 03 0C 01 00 11 01 00 13 01 01 14 05 20 1C 01 02 02 15 01 07 16 01 78 17 01 51 18 01 00 19 03 65 65 65 1B 01 00 1C 03 3A 4A 35 1D 03 46 68 03 1E 02 B0 00 1F 01 01 20 01 00 21 01 01 27 04 00 00 41 00 2C 01 2A"), 8000);
  CHECK(rig.device.state().get_select(SelectType::HUMIDITY_SUBTYPE, idx) && idx == 0);
  CHECK(rig.host.fan_speed == 0 && rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  // The fan entity shows speed 1 for this (levoit_fan clamps below 1); the
  // sensor shows what the MCU runs.
  CHECK(rig.host.sensors[SensorType::FAN_OUTPUT] == 0);
}

// OasisMist 450S, MCU 1.0.21: frames from devices/levoit-oasismist-450s/uart/,
// cited as file and time. The status pushes (0x02) and the status in the ACK
// to 01 10 41 decode to what the host hears; neither is ACKed.
static void test_oasismist_status() {
  Rig rig("OASISMIST450S");
  rig.device.begin();
  // Boot: one status request, as the stock ESP sends it (session2 4.511)
  messageUpCounter = 0x03;
  CHECK(rig.platform.fire("oasismist_boot_status"));
  CHECK(!rig.platform.tx.empty() && rig.platform.tx.back() == hex("A5 22 03 04 00 DF 01 10 41 00"));
  rig.platform.tx.clear();

  // session2 4.630: the reply after mains power, off, Auto, humidity not read yet
  rig.feed(hex("A5 12 03 20 00 AB 01 10 41 00 01 15 00 01 00 00 00 64 01 50 00 18 00 09 00 00 00 01 FE 00 3C 00 00 00 00 00 00 00"), 1000);
  CHECK(rig.host.texts[TextSensorType::MCU_VERSION] == "1.0.21");
  CHECK(rig.host.fan_power == 0 && rig.host.fan_speed == 9 && rig.host.fan_mode == 2);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 80);
  CHECK(rig.host.numbers[NumberType::WARM_LEVEL] == 0);
  CHECK(std::isnan(rig.host.sensors[SensorType::HUMIDITY]));
  CHECK(rig.host.sensors[SensorType::TEMPERATURE] == 24);
  CHECK(rig.host.sensors[SensorType::MIST_LEVEL] == 0);
  CHECK(rig.host.switches[SwitchType::DISPLAY] == true);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.host.binaries[BinarySensorType::TANK_REMOVED] == false);
  CHECK(rig.host.binaries[BinarySensorType::WATER_TANK_EMPTY] == false);
  CHECK(rig.host.nightlight_reports == 1 && !rig.host.nightlight_on && rig.host.nightlight_rgb == Bytes({0xFE, 0x00, 0x3C}));

  // session1 31.710: Manual, mist 3, misting
  rig.feed(hex("A5 02 15 20 00 FD 01 11 41 00 01 15 00 01 01 00 00 64 00 3C 30 18 01 03 00 00 00 01 F7 00 D4 00 00 03 00 00 00 00"), 2000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 3 && rig.host.fan_mode == 0);
  CHECK(rig.host.sensors[SensorType::HUMIDITY] == 48);
  CHECK(rig.host.sensors[SensorType::MIST_LEVEL] == 3);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 60);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == true);

  // session1 50.960: warm 2
  rig.feed(hex("A5 02 1D 20 00 E7 01 11 41 00 01 15 00 01 01 00 00 64 00 3C 30 18 01 09 02 00 00 01 F7 00 D4 00 00 09 00 00 00 00"), 3000);
  CHECK(rig.host.numbers[NumberType::WARM_LEVEL] == 2);
  CHECK(rig.host.fan_speed == 9);

  // session1 85.068: night light on, F7 00 D4; the same report again is not news
  rig.feed(hex("A5 02 26 20 00 CC 01 11 41 00 01 15 00 01 01 00 00 64 00 50 30 18 00 09 00 00 01 01 F7 00 D4 00 00 09 00 00 00 00"), 4000);
  CHECK(rig.host.nightlight_on && rig.host.nightlight_rgb == Bytes({0xF7, 0x00, 0xD4}));
  CHECK(rig.host.fan_mode == 2);
  const int reports = rig.host.nightlight_reports;
  rig.feed(hex("A5 02 26 20 00 CC 01 11 41 00 01 15 00 01 01 00 00 64 00 50 30 18 00 09 00 00 01 01 F7 00 D4 00 00 09 00 00 00 00"), 4100);
  CHECK(rig.host.nightlight_reports == reports);

  // session2 150.559: tank lifted, power stays on, no mist
  rig.feed(hex("A5 02 24 20 00 E1 01 11 41 00 01 15 00 01 01 01 00 64 01 50 30 18 00 09 00 00 00 01 43 87 ED 00 00 09 00 00 00 00"), 5000);
  CHECK(rig.host.binaries[BinarySensorType::TANK_REMOVED] == true);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.host.fan_power == 1);

  // session3 6.714: empty tank fitted
  rig.feed(hex("A5 02 49 20 00 BA 01 11 41 00 01 15 00 01 01 00 01 64 01 50 31 18 01 09 00 00 00 01 43 87 ED 00 00 09 00 00 00 00"), 6000);
  CHECK(rig.host.binaries[BinarySensorType::TANK_REMOVED] == false);
  CHECK(rig.host.binaries[BinarySensorType::WATER_TANK_EMPTY] == true);
  CHECK(rig.host.sensors[SensorType::HUMIDITY] == 49);

  // session6 50.539: Auto above its 40 % target, not misting
  rig.feed(hex("A5 02 26 20 00 1F 01 11 41 00 01 15 00 01 01 00 00 64 01 28 33 0D 00 01 00 00 00 01 43 87 ED 00 01 01 00 00 00 00"), 7000);
  CHECK(rig.host.binaries[BinarySensorType::WATER_TANK_EMPTY] == false);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 1 && rig.host.fan_mode == 2);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 40);
  CHECK(rig.host.sensors[SensorType::TEMPERATURE] == 13);
  CHECK(rig.host.binaries[BinarySensorType::TARGET_REACHED] == true);

  // A 1 in offset 22 proves auto-off is on
  CHECK(rig.host.switches[SwitchType::AUTO_OFF] == true);

  // session7 241.677: target raised to 50 %, misting again, offset 22 back to 0
  rig.feed(hex("A5 12 08 20 00 22 01 10 41 00 01 15 00 01 01 00 00 64 00 32 2D 17 00 01 00 00 00 01 43 87 ED 00 00 01 00 00 00 00"), 7100);
  CHECK(rig.host.binaries[BinarySensorType::TARGET_REACHED] == false);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == true);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 50);
  // session7 185.558: humidity reaches the 46 % target, misting stops
  rig.feed(hex("A5 02 0A 20 00 30 01 11 41 00 01 15 00 01 01 00 00 64 01 2E 2E 17 00 01 00 00 00 01 43 87 ED 00 01 01 00 00 00 00"), 7200);
  CHECK(rig.host.binaries[BinarySensorType::TARGET_REACHED] == true);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.host.fan_power == 1);
  // session9 119.904: auto-off switched off at the target, misting again;
  // the switch keeps its state, since a 0 proves nothing about auto-off
  rig.feed(hex("A5 02 38 20 00 04 01 11 41 00 01 15 00 01 01 00 00 64 00 2E 2E 17 00 01 00 00 00 01 43 87 ED 00 00 01 00 00 00 00"), 7300);
  CHECK(rig.host.binaries[BinarySensorType::TARGET_REACHED] == false);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == true);
  CHECK(rig.host.switches[SwitchType::AUTO_OFF] == true);

  // The MCU's reports and ACK replies get no ACK, as with the stock ESP
  CHECK(rig.platform.tx.empty());

  // A reply with a nonzero result byte is not status
  rig.feed(hex("A5 12 21 20 00 FA 01 10 41 01 01 15 00 01 01 00 00 64 00 28 30 18 00 01 00 00 00 01 F7 00 D4 00 00 01 00 00 00 00"), 8000);
  CHECK(rig.host.sensors[SensorType::HUMIDITY] == 46);
}

// Every command the builder makes, byte for byte as the stock ESP sent it
static void test_oasismist_commands() {
  Rig rig("OASISMIST450S");
  const struct
  {
    CommandType cmd;
    const char *frame;
  } fixed[] = {
      {CommandType::setDeviceOFF, "A5 22 0D 05 00 85 01 00 A0 00 00"},                       // session1 9.552
      {CommandType::setDeviceON, "A5 22 0E 05 00 83 01 00 A0 00 01"},                        // session1 19.486
      {CommandType::setDeviceFanLvl1, "A5 22 10 07 00 1C 01 60 A2 00 00 01 01"},             // session1 25.977
      {CommandType::setDeviceFanLvl2, "A5 22 13 07 00 18 01 60 A2 00 00 01 02"},             // session1 30.558
      {CommandType::setDeviceFanLvl5, "A5 22 16 07 00 12 01 60 A2 00 00 01 05"},             // session1 34.038
      {CommandType::setDeviceFanLvl9, "A5 22 1A 07 00 0A 01 60 A2 00 00 01 09"},             // session1 39.668
      {CommandType::requestHumidifierStatus, "A5 22 21 04 00 C1 01 10 41 00"},               // session1 61.940
      {CommandType::setAutoOffOff, "A5 22 31 05 00 77 01 E5 A5 00 00"},                      // session1 110.130
      {CommandType::setAutoOffOn, "A5 22 32 05 00 75 01 E5 A5 00 01"},                       // session1 111.979
      {CommandType::setDisplayOff, "A5 22 33 05 00 59 01 05 A1 00 00"},                      // session1 123.100
      {CommandType::setDisplayOn, "A5 22 34 05 00 F4 01 05 A1 00 64"},                       // session1 124.450
      {CommandType::setWifiLedBlinking, "A5 22 02 0A 00 67 01 29 A1 00 00 7D 00 7D 00 00"}, // session2 4.441
      {CommandType::setWifiLedOn, "A5 22 05 0A 00 63 01 29 A1 00 01 7D 00 7D 00 00"},       // session2 21.763
  };
  for (const auto &row : fixed)
  {
    const Bytes want = hex(row.frame);
    messageUpCounter = want[2];
    CHECK(build_oasismist_command(&rig.device, row.cmd) == want);
  }
  // No frame the stock ESP never sent
  CHECK(build_oasismist_command(&rig.device, CommandType::setWifiLedOff).empty());
  CHECK(build_oasismist_command(&rig.device, CommandType::requestTimerStatus).empty());

  // The numbers: warm level, and the target followed by a status request
  const struct
  {
    NumberType type;
    float value;
    const char *frame;
  } numbers[] = {
      {NumberType::WARM_LEVEL, 1, "A5 22 1B 09 00 BF 01 12 41 00 01 00 00 00 00"}, // session1 49.408
      {NumberType::WARM_LEVEL, 3, "A5 22 1D 09 00 BB 01 12 41 00 03 00 00 00 00"}, // session1 52.271
      {NumberType::HUMIDITY_TARGET, 40, "A5 22 20 06 00 5F 01 E8 A2 00 00 28"},    // session1 61.892
      {NumberType::HUMIDITY_TARGET, 67, "A5 22 08 06 00 5C 01 E8 A2 00 00 43"},    // session5 6.913
  };
  for (const auto &row : numbers)
  {
    const Bytes want = hex(row.frame);
    messageUpCounter = want[2];
    rig.platform.tx.clear();
    rig.device.on_number_command(row.type, row.value);
    CHECK(rig.platform.tx.size() == 1);
    if (!rig.platform.tx.empty())
      CHECK(rig.platform.tx.front() == want);
  }
  // session1 61.940: the request follows the 40 % target with the next sequence
  messageUpCounter = 0x20;
  rig.platform.tx.clear();
  rig.device.on_number_command(NumberType::HUMIDITY_TARGET, 40);
  CHECK(rig.platform.fire("oasismist_target_status"));
  CHECK(rig.platform.tx.size() == 2 && rig.platform.tx.back() == hex("A5 22 21 04 00 C1 01 10 41 00"));

  // Auto carries the target: session1 57.431 at 60 %, session5 1.198 at 80 %
  rig.device.note_number_state(NumberType::HUMIDITY_TARGET, 60);
  messageUpCounter = 0x1F;
  CHECK(build_oasismist_command(&rig.device, CommandType::setFanModeAuto) ==
        hex("A5 22 1F 0A 00 79 01 80 40 00 3C 04 FE 3F 54 04"));
  rig.device.note_number_state(NumberType::HUMIDITY_TARGET, 80);
  messageUpCounter = 0x07;
  rig.platform.tx.clear();
  rig.device.on_fan_command(-1, -1, 2);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == hex("A5 22 07 0A 00 7D 01 80 40 00 50 04 FE 3F 54 04"));

  // session2 61.664: Manual at the level the MCU last reported (mist 1, 61.792)
  rig.feed(hex("A5 02 08 20 00 8B 01 11 41 00 01 15 00 01 01 00 00 64 00 50 30 18 01 01 00 00 00 01 FE 00 3C 00 00 01 00 00 00 00"), 1000);
  messageUpCounter = 0x07;
  rig.platform.tx.clear();
  rig.device.on_fan_command(-1, -1, 0);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == hex("A5 22 07 07 00 25 01 60 A2 00 00 01 01"));

  // Night light: session1 84.925 on in F7 00 D4; 100.085 off keeps FE 00 3C,
  // the colour the MCU reported last (97.774)
  messageUpCounter = 0x26;
  rig.platform.tx.clear();
  rig.device.send_nightlight_color(true, 0xF7, 0x00, 0xD4);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == hex("A5 22 26 09 00 39 01 C2 40 00 01 01 F7 00 D4"));
  rig.feed(hex("A5 02 2F 20 00 54 01 11 41 00 01 15 00 01 01 00 00 64 00 50 30 18 00 09 00 00 01 01 FE 00 3C 00 00 09 00 00 00 00"), 2000);
  messageUpCounter = 0x30;
  rig.platform.tx.clear();
  rig.device.send_nightlight_color(false, 0, 0, 0);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == hex("A5 22 30 09 00 C1 01 C2 40 00 00 01 FE 00 3C"));

  // Auto-off is an Auto setting: refused in Manual (session2 61.792), the
  // switch goes back
  rig.feed(hex("A5 02 08 20 00 8B 01 11 41 00 01 15 00 01 01 00 00 64 00 50 30 18 01 01 00 00 00 01 FE 00 3C 00 00 01 00 00 00 00"), 2500);
  CHECK(rig.host.fan_mode == 0);
  rig.platform.tx.clear();
  rig.device.on_switch_command(SwitchType::AUTO_OFF, true);
  CHECK(rig.platform.tx.empty());
  CHECK(rig.host.switches.count(SwitchType::AUTO_OFF) == 1 && rig.host.switches[SwitchType::AUTO_OFF] == false);
  // session8 13.828: Auto at 50 %; then auto-off on as at 24.502
  rig.feed(hex("A5 02 1E 20 00 18 01 11 41 00 01 15 00 01 01 00 00 64 00 32 30 17 00 01 00 00 00 01 43 87 ED 00 00 01 00 00 00 00"), 3000);
  CHECK(rig.host.fan_mode == 2);
  messageUpCounter = 0x26;
  rig.platform.tx.clear();
  rig.device.on_switch_command(SwitchType::AUTO_OFF, true);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == hex("A5 22 26 05 00 81 01 E5 A5 00 01"));
  // session8 13.700: Auto at 50 %, the same five fixed bytes
  messageUpCounter = 0x25;
  CHECK(build_oasismist_command(&rig.device, CommandType::setFanModeAuto) ==
        hex("A5 22 25 0A 00 7D 01 80 40 00 32 04 FE 3F 54 04"));
}

// The timer runs on the ESP and ends in a plain power off (session6), and
// ends early when the unit is switched off.
static void test_oasismist_timer() {
  Rig rig("OASISMIST450S");
  rig.device.begin();
  rig.platform.network = NetworkState::CONNECTED;
  // session2 61.792: on, Manual 1
  rig.feed(hex("A5 02 08 20 00 8B 01 11 41 00 01 15 00 01 01 00 00 64 00 50 30 18 01 01 00 00 00 01 FE 00 3C 00 00 01 00 00 00 00"), 1000);
  rig.platform.now = 1000;
  rig.device.on_number_command(NumberType::TIMER, 1);
  CHECK(rig.host.texts[TextSensorType::TIMER_DURATION_CURRENT] == "1 min");
  rig.platform.now = 30000;
  rig.device.tick(30000);
  CHECK(rig.platform.last_with(0x00, 0xA0) == nullptr);
  CHECK(rig.platform.last_with(0x64, 0xA2) == nullptr && rig.platform.last_with(0x65, 0xA2) == nullptr);
  messageUpCounter = 0x10;
  rig.platform.now = 61000;
  rig.device.tick(61000);
  const Bytes *off = rig.platform.last_with(0x00, 0xA0);
  CHECK(off != nullptr && *off == hex("A5 22 10 05 00 82 01 00 A0 00 00"));  // session6 71.736
  CHECK(rig.host.numbers[NumberType::TIMER] == 0);
  CHECK(rig.host.texts[TextSensorType::TIMER_DURATION_CURRENT] == "Off");

  // Switched off on the panel before the end: the timer clears, nothing is sent
  Rig early("OASISMIST450S");
  early.device.begin();
  early.feed(hex("A5 02 08 20 00 8B 01 11 41 00 01 15 00 01 01 00 00 64 00 50 30 18 01 01 00 00 00 01 FE 00 3C 00 00 01 00 00 00 00"), 1000);
  early.platform.now = 1000;
  early.device.on_number_command(NumberType::TIMER, 5);
  // session6 71.854: off
  early.feed(hex("A5 02 27 20 00 21 01 11 41 00 01 15 00 01 00 00 00 64 01 28 33 0D 00 01 00 00 00 01 43 87 ED 00 00 00 00 00 00 00"), 2000);
  early.device.tick(2000);
  CHECK(early.host.numbers[NumberType::TIMER] == 0);
  early.device.tick(400000);
  CHECK(early.platform.last_with(0x00, 0xA0) == nullptr);
}

// Classic 300S, MCU 1.0.25: frames from devices/levoit-classic-300s/uart/,
// cited as file and time. The status pushes (0x02) and the status in the ACK
// to 01 84 40 decode to what the host hears; neither is ACKed.
static void test_classic300s_status() {
  Rig rig("CLASSIC300S");
  rig.device.begin();
  // Boot: the timer icon off, then one status request (session1 14.089, 14.382)
  messageUpCounter = 0x02;
  CHECK(rig.platform.fire("classic300s_boot_status"));
  CHECK(rig.platform.tx.size() == 2);
  if (rig.platform.tx.size() == 2) {
    CHECK(rig.platform.tx[0] == hex("A5 22 02 05 00 24 01 6A A2 00 00"));
    CHECK(rig.platform.tx[1] == hex("A5 22 03 04 00 6C 01 84 40 00"));
  }
  rig.platform.tx.clear();

  // session1 14.499: the reply after mains power, off, Auto, humidity not read yet
  rig.feed(hex("A5 12 03 14 00 AA 01 84 40 00 19 00 01 00 00 00 00 64 00 2D 00 17 00 00 00 00"), 1000);
  CHECK(rig.host.texts[TextSensorType::MCU_VERSION] == "1.0.25");
  CHECK(rig.host.fan_power == 0 && rig.host.fan_mode == 2);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 45);
  CHECK(std::isnan(rig.host.sensors[SensorType::HUMIDITY]));
  CHECK(rig.host.sensors[SensorType::TEMPERATURE] == 23);
  CHECK(rig.host.sensors[SensorType::MIST_LEVEL] == 0);
  CHECK(rig.host.switches[SwitchType::DISPLAY] == true);
  CHECK(rig.host.selects[SelectType::NIGHTLIGHT] == 0);
  CHECK(rig.host.binaries[BinarySensorType::WATER_TANK_EMPTY] == false);
  CHECK(rig.host.binaries[BinarySensorType::TANK_REMOVED] == false);
  CHECK(rig.host.binaries[BinarySensorType::MCU_FAULT] == false);
  CHECK(rig.host.texts[TextSensorType::ERROR_MESSAGE] == "Ok");

  // session1 15.321: the empty tank seen, humidity read
  rig.feed(hex("A5 02 05 14 00 86 01 85 40 00 19 00 01 00 00 01 00 64 00 2D 30 17 00 00 00 00"), 1100);
  CHECK(rig.host.binaries[BinarySensorType::WATER_TANK_EMPTY] == true);
  CHECK(rig.host.sensors[SensorType::HUMIDITY] == 48);

  // session4 5.407: Manual, mist 1, misting
  rig.feed(hex("A5 02 2C 14 00 57 01 85 40 00 19 00 01 01 00 00 00 64 01 2D 34 18 01 01 00 00"), 2000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 1 && rig.host.fan_mode == 0);
  CHECK(rig.host.binaries[BinarySensorType::WATER_TANK_EMPTY] == false);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == true);
  CHECK(rig.host.sensors[SensorType::MIST_LEVEL] == 1);
  CHECK(rig.host.sensors[SensorType::HUMIDITY] == 52);
  CHECK(rig.host.sensors[SensorType::TEMPERATURE] == 24);

  // session5 3.192: Auto at 45 %, above it: stopped at the target. The Auto
  // level (00) does not replace the Manual speed.
  rig.feed(hex("A5 02 3B 14 00 48 01 85 40 00 19 00 01 01 00 00 01 64 00 2D 37 17 00 00 00 00"), 3000);
  CHECK(rig.host.fan_mode == 2 && rig.host.fan_speed == 1);
  CHECK(rig.host.binaries[BinarySensorType::TARGET_REACHED] == true);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.host.sensors[SensorType::MIST_LEVEL] == 0);
  CHECK(rig.host.sensors[SensorType::HUMIDITY] == 55);
  // A 1 in offset 6 proves auto-off is on
  CHECK(rig.host.switches[SwitchType::AUTO_OFF] == true);

  // session5 42.287: target 66 %, misting at 9 in Auto
  rig.feed(hex("A5 02 41 14 00 21 01 85 40 00 19 00 01 01 00 00 00 64 01 42 3A 17 00 09 00 00"), 4000);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 66);
  CHECK(rig.host.binaries[BinarySensorType::TARGET_REACHED] == false);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == true);
  CHECK(rig.host.sensors[SensorType::MIST_LEVEL] == 9);
  CHECK(rig.host.fan_speed == 1);

  // session7 4.177: Sleep, display off, misting at 5
  rig.feed(hex("A5 02 2A 14 00 9B 01 85 40 00 19 00 01 01 00 00 00 00 01 42 3D 17 02 05 00 00"), 5000);
  CHECK(rig.host.fan_mode == 1);
  CHECK(rig.host.switches[SwitchType::DISPLAY] == false);
  CHECK(rig.host.sensors[SensorType::MIST_LEVEL] == 5);

  // session8 3.820, 7.293: night light 50 %, 100 %
  rig.feed(hex("A5 02 27 14 00 88 01 85 40 00 19 00 01 01 00 00 01 00 00 32 36 17 02 00 32 00"), 6000);
  CHECK(rig.host.selects[SelectType::NIGHTLIGHT] == 1);
  rig.feed(hex("A5 02 28 14 00 55 01 85 40 00 19 00 01 01 00 00 01 00 00 32 36 17 02 00 64 00"), 6100);
  CHECK(rig.host.selects[SelectType::NIGHTLIGHT] == 2);

  // session11 5.171: tank out while misting in Manual 5; mode and level kept
  rig.feed(hex("A5 02 54 14 00 24 01 85 40 00 19 00 01 01 01 00 00 64 00 35 33 18 01 05 00 00"), 7000);
  CHECK(rig.host.binaries[BinarySensorType::TANK_REMOVED] == true);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.host.sensors[SensorType::MIST_LEVEL] == 0);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 5 && rig.host.fan_mode == 0);
  // session11 9.075: tank back, misting again
  rig.feed(hex("A5 02 55 14 00 23 01 85 40 00 19 00 01 01 00 00 00 64 01 35 33 18 01 05 00 00"), 7100);
  CHECK(rig.host.binaries[BinarySensorType::TANK_REMOVED] == false);
  CHECK(rig.host.sensors[SensorType::MIST_LEVEL] == 5);

  // session8 11.587: power off from the app
  rig.feed(hex("A5 02 2A 14 00 B9 01 85 40 00 19 00 01 00 00 00 00 00 00 32 36 17 02 00 00 00"), 8000);
  CHECK(rig.host.fan_power == 0);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);

  // Power button: session14 11.654 held 5 s, 21.881 held 15 s with no
  // release after it; session2 36.282 / 36.734 held 5 s and released
  rig.feed(hex("A5 02 72 05 00 0B 01 02 D1 00 02"), 9000);
  CHECK(rig.host.binaries[BinarySensorType::POWER_BUTTON_HELD] == true);
  rig.feed(hex("A5 02 76 05 00 04 01 03 D1 00 04"), 9100);
  CHECK(rig.host.binaries[BinarySensorType::POWER_BUTTON_HELD] == false);
  rig.feed(hex("A5 02 07 05 00 76 01 02 D1 00 02"), 9200);
  CHECK(rig.host.binaries[BinarySensorType::POWER_BUTTON_HELD] == true);
  rig.feed(hex("A5 02 09 05 00 73 01 02 D1 00 03"), 9300);
  CHECK(rig.host.binaries[BinarySensorType::POWER_BUTTON_HELD] == false);

  // The MCU's reports and ACK replies get no ACK, as with the stock ESP
  CHECK(rig.platform.tx.empty());

  // A5 52, the MCU refusing a command: not captured here, the frame is built
  // from Taxom's notes (display 4B, code 34). Neither status nor ACKed.
  rig.feed(hex("A5 52 3E 04 00 EB 01 05 A1 34"), 9400);
  CHECK(rig.platform.tx.empty());
  CHECK(rig.host.fan_power == 0);
}

// Every command the builder makes, byte for byte as the stock ESP sent it
static void test_classic300s_commands() {
  Rig rig("CLASSIC300S");
  const struct
  {
    CommandType cmd;
    const char *frame;
  } fixed[] = {
      {CommandType::setDeviceON, "A5 22 07 05 00 8A 01 00 A0 00 01"},                       // session3 10.580
      {CommandType::setDeviceOFF, "A5 22 28 05 00 6A 01 00 A0 00 00"},                      // session8 11.471
      {CommandType::setDeviceFanLvl1, "A5 22 0D 07 00 1F 01 60 A2 00 00 01 01"},            // session4 5.284
      {CommandType::setDeviceFanLvl5, "A5 22 11 07 00 17 01 60 A2 00 00 01 05"},            // session4 10.193
      {CommandType::setDeviceFanLvl9, "A5 22 15 07 00 0F 01 60 A2 00 00 01 09"},            // session4 15.813
      {CommandType::requestHumidifierStatus, "A5 22 03 04 00 6C 01 84 40 00"},              // session1 14.382
      {CommandType::setDisplayOff, "A5 22 1C 05 00 70 01 05 A1 00 00"},                     // session6 1.092
      {CommandType::setDisplayOn, "A5 22 1D 05 00 0B 01 05 A1 00 64"},                      // session6 3.963
      {CommandType::setNightlightMid, "A5 22 25 06 00 36 01 03 A0 00 01 32"},               // session8 3.701
      {CommandType::setNightlightFull, "A5 22 26 06 00 03 01 03 A0 00 01 64"},              // session8 7.191
      {CommandType::setNightlightOff, "A5 22 27 06 00 66 01 03 A0 00 01 00"},               // session8 8.921
      {CommandType::setAutoOffOff, "A5 22 1A 05 00 8E 01 E5 A5 00 00"},                     // session5 61.285
      {CommandType::setAutoOffOn, "A5 22 1B 05 00 8C 01 E5 A5 00 01"},                      // session5 62.834
      {CommandType::setTimerIndicatorOn, "A5 22 36 05 00 EF 01 6A A2 00 01"},               // session12 13.602
      {CommandType::setTimerIndicatorOff, "A5 22 38 05 00 EE 01 6A A2 00 00"},              // session12 73.627
      {CommandType::setWifiLedOff, "A5 22 01 0A 00 CC 01 29 A1 00 00 4B 00 4B 00 00"},      // session1 13.965
      {CommandType::setWifiLedBlinking, "A5 22 05 0A 00 62 01 29 A1 00 02 7D 00 7D 00 00"}, // session2 46.282
      {CommandType::setWifiLedOn, "A5 22 06 0A 00 62 01 29 A1 00 01 7D 00 7D 00 00"},       // session2 59.497
  };
  for (const auto &row : fixed)
  {
    const Bytes want = hex(row.frame);
    messageUpCounter = want[2];
    CHECK(build_classic300s_command(&rig.device, row.cmd) == want);
  }
  // No frame the stock ESP never sent
  CHECK(build_classic300s_command(&rig.device, CommandType::requestTimerStatus).empty());
  CHECK(build_classic300s_command(&rig.device, CommandType::setWarmLevel).empty());

  // Auto and Sleep carry the target and its band: session5 2.135 at 45 %,
  // 41.746 at 66 %; session7 4.057 Sleep at 66 %
  rig.device.note_number_state(NumberType::HUMIDITY_TARGET, 45);
  messageUpCounter = 0x17;
  CHECK(build_classic300s_command(&rig.device, CommandType::setFanModeAuto) ==
        hex("A5 22 17 0A 00 C0 01 80 40 00 2D 28 32 09 05 01"));
  rig.device.note_number_state(NumberType::HUMIDITY_TARGET, 66);
  messageUpCounter = 0x18;
  rig.platform.tx.clear();
  rig.device.on_fan_command(-1, -1, 2);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == hex("A5 22 18 0A 00 80 01 80 40 00 42 3D 47 09 05 01"));
  messageUpCounter = 0x20;
  rig.platform.tx.clear();
  rig.device.on_fan_command(-1, -1, 1);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == hex("A5 22 20 0A 00 76 01 82 40 00 42 3D 47 09 05 01"));

  // A new target in Sleep sends Sleep again (session7 40.652), in Auto sends
  // Auto again (session5 41.746)
  rig.feed(hex("A5 02 2A 14 00 9B 01 85 40 00 19 00 01 01 00 00 00 00 01 42 3D 17 02 05 00 00"), 1000);  // session7 4.177
  CHECK(rig.host.fan_mode == 1);
  messageUpCounter = 0x21;
  rig.platform.tx.clear();
  rig.device.on_number_command(NumberType::HUMIDITY_TARGET, 50);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == hex("A5 22 21 0A 00 A5 01 82 40 00 32 2D 37 09 05 01"));
  rig.feed(hex("A5 02 3B 14 00 48 01 85 40 00 19 00 01 01 00 00 01 64 00 2D 37 17 00 00 00 00"), 2000);  // session5 3.192
  CHECK(rig.host.fan_mode == 2);
  messageUpCounter = 0x18;
  rig.platform.tx.clear();
  rig.device.on_number_command(NumberType::HUMIDITY_TARGET, 66);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == hex("A5 22 18 0A 00 80 01 80 40 00 42 3D 47 09 05 01"));

  // The night light select: session8 3.701
  messageUpCounter = 0x25;
  rig.platform.tx.clear();
  rig.device.on_select_command(SelectType::NIGHTLIGHT, 1);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == hex("A5 22 25 06 00 36 01 03 A0 00 01 32"));

  // Manual at the level the MCU last reported (session4 10.320, mist 5)
  rig.feed(hex("A5 02 30 14 00 50 01 85 40 00 19 00 01 01 00 00 00 64 01 2D 34 17 01 05 00 00"), 3000);
  messageUpCounter = 0x11;
  rig.platform.tx.clear();
  rig.device.on_fan_command(-1, -1, 0);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == hex("A5 22 11 07 00 17 01 60 A2 00 00 01 05"));

  // A target in Manual would change the mode: refused, the number goes back
  rig.platform.tx.clear();
  rig.device.on_number_command(NumberType::HUMIDITY_TARGET, 60);
  CHECK(rig.platform.tx.empty());
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 45);

  // Auto-off: refused in Manual, the switch goes back; sent in Sleep
  // (session7 55.780)
  rig.platform.tx.clear();
  rig.device.on_switch_command(SwitchType::AUTO_OFF, false);
  CHECK(rig.platform.tx.empty());
  rig.feed(hex("A5 02 2A 14 00 9B 01 85 40 00 19 00 01 01 00 00 00 00 01 42 3D 17 02 05 00 00"), 4000);  // session7 4.177
  messageUpCounter = 0x23;
  rig.platform.tx.clear();
  rig.device.on_switch_command(SwitchType::AUTO_OFF, false);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == hex("A5 22 23 05 00 85 01 E5 A5 00 00"));
}

// The timer runs on the ESP: the icon on, and at the end a plain power off
// and the icon off (session12); it ends early when the unit is switched off.
static void test_classic300s_timer() {
  Rig rig("CLASSIC300S");
  rig.device.begin();
  rig.platform.network = NetworkState::CONNECTED;
  // session11 9.075: on, Manual 5
  rig.feed(hex("A5 02 55 14 00 23 01 85 40 00 19 00 01 01 00 00 00 64 01 35 33 18 01 05 00 00"), 1000);
  rig.platform.now = 1000;
  messageUpCounter = 0x36;
  rig.platform.tx.clear();
  rig.device.on_number_command(NumberType::TIMER, 1);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == hex("A5 22 36 05 00 EF 01 6A A2 00 01"));  // session12 13.602
  CHECK(rig.host.texts[TextSensorType::TIMER_DURATION_CURRENT] == "1 min");
  rig.platform.now = 30000;
  rig.device.tick(30000);
  CHECK(rig.platform.last_with(0x00, 0xA0) == nullptr);
  messageUpCounter = 0x37;
  rig.platform.tx.clear();
  rig.platform.now = 61000;
  rig.device.tick(61000);
  CHECK(rig.platform.last_with(0x00, 0xA0) != nullptr && *rig.platform.last_with(0x00, 0xA0) == hex("A5 22 37 05 00 5B 01 00 A0 00 00"));  // session12 73.588
  CHECK(rig.platform.last_with(0x6A, 0xA2) != nullptr && *rig.platform.last_with(0x6A, 0xA2) == hex("A5 22 38 05 00 EE 01 6A A2 00 00"));  // session12 73.627
  CHECK(rig.host.numbers[NumberType::TIMER] == 0);
  CHECK(rig.host.texts[TextSensorType::TIMER_DURATION_CURRENT] == "Off");

  // Switched off before the end: the timer clears and the icon goes off,
  // without a power off
  Rig early("CLASSIC300S");
  early.device.begin();
  early.feed(hex("A5 02 55 14 00 23 01 85 40 00 19 00 01 01 00 00 00 64 01 35 33 18 01 05 00 00"), 1000);
  early.platform.now = 1000;
  early.device.on_number_command(NumberType::TIMER, 5);
  // session12 73.744: off
  early.feed(hex("A5 02 59 14 00 21 01 85 40 00 19 00 01 00 00 00 00 64 00 35 33 18 01 05 00 00"), 2000);
  early.platform.tx.clear();
  early.device.tick(2000);
  CHECK(early.host.numbers[NumberType::TIMER] == 0);
  CHECK(early.platform.last_with(0x00, 0xA0) == nullptr);
  CHECK(early.platform.last_with(0x6A, 0xA2) != nullptr && early.platform.last_with(0x6A, 0xA2)->back() == 0x00);
}

// Vital Pet Pro, MCU 1.0.01: a frame from devices/levoit-vital-pet-pro/uart/,
// picked by session file and time stamp ("6.776"). Empty when not found.
static Bytes petpro_frame(const char *session, const char *time) {
  std::ifstream input(std::string("devices/levoit-vital-pet-pro/uart/") + session + ".txt");
  std::string line;
  while (std::getline(input, line)) {
    std::istringstream row(line);
    std::string stamp, direction;
    if (!(row >> stamp >> direction) || stamp != time)
      continue;
    std::string rest;
    std::getline(row, rest);
    return hex(rest.c_str());
  }
  std::fprintf(stderr, "frame %s %s not found\n", session, time);
  failures++;
  return {};
}

// The status as the stock ESP saw it: mode, speed, display, mute, TVOC, self
// clean and the panel's events.
static void test_vitalpetpro_status() {
  {
    // Booted in Manual (session3 4.829, Manual 2): the status has no Auto
    // level, so the select shows the one Auto would use, balanced, instead
    // of staying unknown; Sleep (session7 13.072) keeps it
    Rig manual("VITALPETPRO");
    manual.feed(petpro_frame("session3", "4.829"), 1000);
    CHECK(manual.host.fan_mode == 0);
    CHECK(manual.host.selects.count(SelectType::AUTO_MODE) == 1);
    CHECK(manual.host.selects[SelectType::AUTO_MODE] == 1);
    // Auto quiet seen (session5 5.476), then Sleep: quiet stays shown
    manual.feed(petpro_frame("session5", "5.476"), 2000);
    manual.feed(petpro_frame("session7", "13.072"), 3000);
    CHECK(manual.host.fan_mode == 1);
    CHECK(manual.host.selects[SelectType::AUTO_MODE] == 0);
  }

  Rig rig("VITALPETPRO");
  CHECK(rig.device.speed_count() == 3);
  CHECK(std::strcmp(rig.device.display_name(), "Vital Pet Pro") == 0);

  // session1 6.776: the first status after mains power, off, Auto balanced (09),
  // level FF, Manual speed 1; the stock ESP's ACK (6.788)
  messageUpCounter = 0x10;
  rig.feed(petpro_frame("session1", "6.776"), 1000);
  CHECK(rig.host.texts[TextSensorType::MCU_VERSION] == "1.0.1");
  CHECK(rig.host.fan_power == 0 && rig.host.fan_mode == 2 && rig.host.fan_speed == 1);
  CHECK(rig.host.selects[SelectType::AUTO_MODE] == 1);
  CHECK(rig.device.petpro_auto_mode() == 0x09);
  CHECK(rig.host.switches[SwitchType::DISPLAY] == true);
  CHECK(rig.host.switches[SwitchType::MUTE] == false);
  CHECK(rig.host.switches[SwitchType::SELF_CLEAN] == false);
  CHECK(rig.host.switches[SwitchType::CHILD_LOCK] == false);
  CHECK(rig.host.sensors[SensorType::AQI] == 1);
  CHECK(rig.host.sensors[SensorType::TVOC_LEVEL] == 2);
  CHECK(rig.platform.last_with(0x00, 0x55) != nullptr &&
        *rig.platform.last_with(0x00, 0x55) == petpro_frame("session1", "6.788"));

  // session3 4.829: Manual 2
  rig.feed(petpro_frame("session3", "4.829"), 2000);
  CHECK(rig.host.fan_power == 1 && rig.host.fan_mode == 0 && rig.host.fan_speed == 2);
  {
    // begin() sets the spec CADR, 251 m³/h (148 CFM) at level 3 of 3. The
    // CADR follows the running level (TLV 04), not the Manual speed the fan
    // keeps through Auto and Sleep
    Rig cadr("VITALPETPRO");
    cadr.device.begin();
    cadr.feed(petpro_frame("session3", "4.829"), 1000);  // Manual 2, level 2
    CHECK(cadr.device.calculate_current_cadr_per_hour() == 167);
    cadr.feed(petpro_frame("session5", "5.476"), 2000);  // Auto quiet, level 1, Manual 3
    CHECK(cadr.host.fan_speed == 3);
    CHECK(cadr.device.calculate_current_cadr_per_hour() == 83);
    cadr.feed(petpro_frame("session7", "13.072"), 3000);  // Sleep, level 06: lowest, derated
    CHECK(cadr.device.calculate_current_cadr_per_hour() == 52);
    cadr.feed(petpro_frame("session8", "3.033"), 4000);  // Auto balanced, level 0F
    CHECK(cadr.device.calculate_current_cadr_per_hour() == 52);
    cadr.feed(petpro_frame("session25", "19.514"), 5000);  // off, level FF
    CHECK(cadr.device.calculate_current_cadr_per_hour() == 0);
  }
  // session5 5.476: Auto quiet (08); the Manual speed 3 is kept, not the running level 1
  rig.feed(petpro_frame("session5", "5.476"), 3000);
  CHECK(rig.host.fan_mode == 2 && rig.host.fan_speed == 3);
  CHECK(rig.host.selects[SelectType::AUTO_MODE] == 0);
  CHECK(rig.device.petpro_auto_mode() == 0x08);
  // session7 13.072: Sleep, running level 06 is not a speed
  rig.feed(petpro_frame("session7", "13.072"), 4000);
  CHECK(rig.host.fan_mode == 1 && rig.host.fan_speed == 3);

  // session4 1.997: display off (06 and 07 both 00); 5.657: mute on
  rig.feed(petpro_frame("session4", "1.997"), 5000);
  CHECK(rig.host.switches[SwitchType::DISPLAY] == false);
  rig.feed(petpro_frame("session4", "5.657"), 5100);
  CHECK(rig.host.switches[SwitchType::DISPLAY] == true);
  CHECK(rig.host.switches[SwitchType::MUTE] == true);
  // session12 12.019: schedule end 20:30; 15.973: the display dark (06 = 00)
  // with the setting still on (07 = 01): the switch stays on
  rig.feed(petpro_frame("session12", "12.019"), 6000);
  CHECK(rig.device.petpro_display().end == 73800);
  CHECK(rig.device.petpro_display().start == 28800);
  CHECK(rig.device.petpro_display().mode == 2);
  rig.feed(petpro_frame("session12", "15.973"), 6100);
  CHECK(rig.host.switches[SwitchType::DISPLAY] == true);

  // session9 4.349: child lock on
  rig.feed(petpro_frame("session9", "4.349"), 7000);
  CHECK(rig.host.switches[SwitchType::CHILD_LOCK] == true);
  // session10 52.119: TVOC 500, level 4
  rig.feed(petpro_frame("session10", "52.119"), 8000);
  CHECK(rig.host.sensors[SensorType::TVOC] == 500);
  CHECK(rig.host.sensors[SensorType::TVOC_LEVEL] == 4);

  // session14 9.094: self clean started, 720 s left
  rig.feed(petpro_frame("session14", "9.094"), 9000);
  CHECK(rig.host.switches[SwitchType::SELF_CLEAN] == true);
  CHECK(rig.host.sensors[SensorType::SELF_CLEAN_REMAINING] == 720);
  CHECK(rig.host.binaries[BinarySensorType::SELF_CLEAN_PAUSED] == false);
  // session16 6.680: paused from the app, 615 s left, back to Auto balanced;
  // 7.059: the run cleared
  rig.feed(petpro_frame("session16", "6.680"), 10000);
  CHECK(rig.host.binaries[BinarySensorType::SELF_CLEAN_PAUSED] == true);
  CHECK(rig.host.fan_mode == 2 && rig.host.selects[SelectType::AUTO_MODE] == 1);
  rig.feed(petpro_frame("session16", "7.059"), 10100);
  CHECK(rig.host.switches[SwitchType::SELF_CLEAN] == false);
  CHECK(rig.host.sensors[SensorType::SELF_CLEAN_REMAINING] == 0);

  // session24 65.865 / 68.208: the power key held, then let go; each ACKed
  // as the stock ESP did (65.868)
  messageUpCounter = 0x10;
  rig.feed(petpro_frame("session24", "65.865"), 11000);
  CHECK(rig.host.binaries[BinarySensorType::POWER_BUTTON_HELD] == true);
  CHECK(rig.platform.last_with(0x42, 0x51) != nullptr &&
        *rig.platform.last_with(0x42, 0x51) == petpro_frame("session24", "65.868"));
  rig.feed(petpro_frame("session24", "68.208"), 11100);
  CHECK(rig.host.binaries[BinarySensorType::POWER_BUTTON_HELD] == false);
}

// Every command the builder makes, byte for byte as the stock ESP sent it
static void test_vitalpetpro_commands() {
  Rig rig("VITALPETPRO");
  const struct
  {
    CommandType cmd;
    const char *session;
    const char *time;
  } fixed[] = {
      {CommandType::setDeviceOFF, "session7", "4.036"},
      {CommandType::setDeviceON, "session7", "5.601"},
      {CommandType::setDeviceFanLvl1, "session3", "6.698"},
      {CommandType::setDeviceFanLvl2, "session3", "4.458"},
      {CommandType::setDeviceFanLvl3, "session3", "10.010"},
      {CommandType::setFanModeManual, "session25", "95.733"},
      {CommandType::setFanModeSleep, "session7", "12.656"},
      {CommandType::setFanModeAuto, "session5", "1.917"},  // balanced, the default
      {CommandType::setDisplayOff, "session4", "1.608"},
      {CommandType::setDisplayOn, "session4", "2.838"},
      {CommandType::setMuteOn, "session4", "5.297"},
      {CommandType::setMuteOff, "session4", "6.830"},
      {CommandType::setDisplayLockOn, "session9", "3.982"},
      {CommandType::setDisplayLockOff, "session9", "16.886"},
      {CommandType::setSelfCleanStart, "session14", "9.052"},
      {CommandType::setSelfCleanPause, "session16", "6.631"},
      {CommandType::resetFilter, "session23", "8.328"},
      {CommandType::setFilterPercent, "session1", "8.080"},  // 100 %
      {CommandType::setWifiLedOff, "session1", "6.030"},
      {CommandType::setWifiLedBlinking, "session24", "65.869"},
      {CommandType::setWifiLedOn, "session24", "112.242"},
  };
  for (const auto &row : fixed)
  {
    const Bytes want = petpro_frame(row.session, row.time);
    if (want.size() < 3)
      continue;
    messageUpCounter = want[2];
    const Bytes got = build_vital_command(&rig.device, row.cmd);
    if (got != want)
      std::fprintf(stderr, "  %s %s %s\n", command_type_to_string(row.cmd), row.session, row.time);
    CHECK(got == want);
  }

  // Auto quiet and performance (session5 5.118, 10.518)
  rig.device.set_petpro_auto_mode(0x08);
  Bytes want = petpro_frame("session5", "5.118");
  messageUpCounter = want.size() > 2 ? want[2] : 0;
  CHECK(build_vital_command(&rig.device, CommandType::setFanModeAuto) == want);
  rig.device.set_petpro_auto_mode(0x0A);
  want = petpro_frame("session5", "10.518");
  messageUpCounter = want.size() > 2 ? want[2] : 0;
  CHECK(build_vital_command(&rig.device, CommandType::setFanModeAuto) == want);

  // The Auto Mode select: Quiet sends 08 alone (session5 5.118)
  rig.platform.tx.clear();
  want = petpro_frame("session5", "5.118");
  messageUpCounter = want.size() > 2 ? want[2] : 0;
  rig.device.on_select_command(SelectType::AUTO_MODE, 0);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == want);

  // The display switch: 02 04 55, then the display setting with the mode
  // and window as the status last had them. session4 1.608 / 1.617: off,
  // always on (01), 08:00 to 22:00
  rig.platform.tx.clear();
  messageUpCounter = 0x31;
  rig.device.on_switch_command(SwitchType::DISPLAY, false);
  CHECK(rig.platform.tx.size() == 2);
  if (rig.platform.tx.size() == 2) {
    CHECK(rig.platform.tx[0] == petpro_frame("session4", "1.608"));
    CHECK(rig.platform.tx[1] == petpro_frame("session4", "1.617"));
  }
  // session13 3.589: on, always on, window 08:00 to 22:15 as session12 left it
  rig.device.petpro_display().end = 80100;
  want = petpro_frame("session13", "3.589");
  messageUpCounter = want.size() > 2 ? want[2] : 0;
  rig.device.publish_switch(SwitchType::DISPLAY, true);
  CHECK(build_vital_command(&rig.device, CommandType::setDisplaySetting) == want);

  // Self clean switch off: the pause (session16 6.631)
  rig.platform.tx.clear();
  want = petpro_frame("session16", "6.631");
  messageUpCounter = want.size() > 2 ? want[2] : 0;
  rig.device.on_switch_command(SwitchType::SELF_CLEAN, false);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == want);

  // A speed from Auto: Manual first, then the speed, as the stock ESP's
  // burst after pairing (session25 95.733, 95.787)
  rig.platform.tx.clear();
  messageUpCounter = 0x0D;
  rig.device.on_fan_command(-1, 1, 0);
  CHECK(rig.platform.tx.size() == 2);
  if (rig.platform.tx.size() == 2) {
    CHECK(rig.platform.tx[0] == petpro_frame("session25", "95.733"));
    CHECK(rig.platform.tx[1] == petpro_frame("session25", "95.787"));
  }

  // No timer frame: the MCU keeps none
  CHECK(build_vital_command(&rig.device, CommandType::setTimerIndicatorOn).empty());
}

// The filter: life on the ESP, its % to the panel at boot, the panel's reset
// (session20 9.339) and the app's (session23 8.328)
static void test_vitalpetpro_filter() {
  Rig rig("VITALPETPRO");
  rig.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 12);
  rig.device.begin();
  Bytes want = petpro_frame("session1", "8.080");
  messageUpCounter = want.size() > 2 ? want[2] : 0;
  rig.platform.tx.clear();
  CHECK(rig.platform.fire("petpro_filter_init"));
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.front() == want);

  // Worn to half, then reset on the panel: the counters clear, 100 % goes
  // back to the panel, and the MCU's frame is ACKed as the stock ESP did
  rig.device.set_filter_percent(50);
  CHECK(std::lround(rig.host.sensors[SensorType::FILTER_LIFE_LEFT]) == 50);
  rig.platform.tx.clear();
  messageUpCounter = 0x10;
  rig.feed(petpro_frame("session20", "9.339"), 5000);
  CHECK(std::lround(rig.host.sensors[SensorType::FILTER_LIFE_LEFT]) == 100);
  CHECK(rig.platform.last_with(0x05, 0x55) != nullptr);
  bool acked = false, pushed = false;
  for (const auto &f : rig.platform.tx) {
    if (f == petpro_frame("session20", "9.356")) acked = true;
    if (f.size() == 13 && f[1] == 0x22 && f[7] == 0x05 && f[10] == 0x02 && f[12] == 0x64) pushed = true;
  }
  CHECK(acked);
  CHECK(pushed);

  // The app's reset is a reset of the MCU's own too
  CHECK(rig.device.has_mcu_filter_reset());
}

// Vital 200S: the filter reset on the panel (listener/filter_reset_from_device.txt
// 755.4065) clears the filter counters. The stock ESP only ACKs it: it sends no
// filter % to the MCU, in the 13 minutes of that capture or after the reset.
static void test_vital200s_panel_filter_reset() {
  Rig rig("VITAL200S");
  rig.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 8);
  rig.device.begin();
  rig.device.set_filter_percent(50);
  CHECK(std::lround(rig.host.sensors[SensorType::FILTER_LIFE_LEFT]) == 50);
  CHECK(rig.device.get_used_cadr() > 0);
  rig.platform.tx.clear();
  rig.feed(hex("A5 22 63 07 00 6E 02 05 55 00 03 01 00"), 5000);
  CHECK(std::lround(rig.host.sensors[SensorType::FILTER_LIFE_LEFT]) == 100);
  CHECK(rig.device.get_used_cadr() == 0 && rig.device.get_filter_use_seconds() == 0);
  size_t acks = 0, sends = 0;
  for (const auto &f : rig.platform.tx) {
    if (f.size() == 10 && f[1] == 0x12 && f[7] == 0x05 && f[8] == 0x55) acks++;
    if (f[1] == 0x22 && f[7] == 0x05 && f[8] == 0x55) sends++;
  }
  CHECK(acks == 1);
  CHECK(sends == 0);

  // Only the panel's reset key: a filter % frame (key 02) is not a reset
  rig.device.set_filter_percent(50);
  rig.platform.tx.clear();
  rig.feed(hex("A5 22 64 07 00 3C 02 05 55 00 02 01 32"), 6000);
  CHECK(rig.platform.tx.size() == 1 && rig.platform.tx.back()[1] == 0x12);  // parsed and ACKed
  CHECK(std::lround(rig.host.sensors[SensorType::FILTER_LIFE_LEFT]) == 50);
}

// The timer runs on the ESP and ends with a plain power off (session11 75.493)
// Vital Pet Pro auto clean, run by the ESP: no capture shows the setting
// reaching the MCU, whose only cleaning command is start / pause (02 07 55).
// The schedule fires once a day in its window, Auto waits for the filter
// wear, any clean that starts restarts the count, a filter reset does too,
// and the settings come back after a reboot.
static void test_vitalpetpro_auto_clean() {
  const uint32_t day = 20000;  // days since the epoch
  auto at = [](uint32_t d, uint32_t h, uint32_t m) { return (d * 1440 + h * 60 + m) * 60; };
  // ESP -> MCU 02 07 55 {01 01 01}: self clean start (session14 9.052)
  auto starts = [](const Rig &r) {
    size_t n = 0;
    for (const auto &f : r.platform.tx)
      if (f.size() >= 13 && f[7] == 0x07 && f[8] == 0x55 && f[12] == 0x01)
        n++;
    return n;
  };
  Rig rig("VITALPETPRO");
  rig.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 6.0f);
  rig.device.begin();
  CHECK(rig.platform.fire("petpro_filter_init"));
  CHECK(rig.host.selects[SelectType::AUTO_CLEAN_MODE] == 0);
  CHECK(rig.host.numbers[NumberType::AUTO_CLEAN_TIME] == 600);
  CHECK(rig.host.numbers[NumberType::AUTO_CLEAN_AFTER] == 5);

  uint32_t now = 1000;
  auto tick_at = [&](uint32_t epoch) {
    rig.platform.local = epoch;
    now += 10000;
    rig.platform.now = now;
    rig.device.tick(now);
  };
  // Off; and Schedule without a clock does nothing
  tick_at(at(day, 10, 0));
  CHECK(starts(rig) == 0);
  rig.device.on_select_command(SelectType::AUTO_CLEAN_MODE, 1);
  rig.device.on_number_command(NumberType::AUTO_CLEAN_TIME, 21 * 60 + 30);
  CHECK(rig.platform.prefs["levoit_ac_mode"] == 1 && rig.platform.prefs["levoit_ac_time"] == 1290);
  CHECK(rig.host.selects[SelectType::AUTO_CLEAN_MODE] == 1);
  CHECK(rig.host.numbers[NumberType::AUTO_CLEAN_TIME] == 1290);
  tick_at(at(day, 21, 30));
  CHECK(starts(rig) == 0);
  rig.platform.clock = true;

  // Schedule 21:30: once a day, up to 14 min late, not after
  tick_at(at(day, 21, 29));
  CHECK(starts(rig) == 0);
  tick_at(at(day, 21, 30));
  CHECK(starts(rig) == 1);
  tick_at(at(day, 21, 35));
  CHECK(starts(rig) == 1);
  tick_at(at(day + 1, 21, 44));
  CHECK(starts(rig) == 2);
  tick_at(at(day + 2, 21, 45));
  CHECK(starts(rig) == 2);
  // Not while a clean runs
  rig.device.petpro_self_clean_running(true);
  tick_at(at(day + 3, 21, 30));
  CHECK(starts(rig) == 2);
  rig.device.petpro_self_clean_running(false);
  // A window over midnight counts once
  rig.device.on_number_command(NumberType::AUTO_CLEAN_TIME, 23 * 60 + 55);
  tick_at(at(day + 4, 23, 55));
  CHECK(starts(rig) == 3);
  tick_at(at(day + 5, 0, 5));
  CHECK(starts(rig) == 3);

  // Auto, after 10 % of a 6-month filter (1555200 s at full CADR) since the
  // last clean, which started at 100000 s of wear
  rig.device.on_select_command(SelectType::AUTO_CLEAN_MODE, 2);
  rig.device.on_number_command(NumberType::AUTO_CLEAN_TIME, 600);
  rig.device.on_number_command(NumberType::AUTO_CLEAN_AFTER, 10);
  CHECK(rig.platform.prefs["levoit_ac_after"] == 10);
  rig.device.set_filter_seconds(100000);
  rig.device.petpro_self_clean_running(true);
  CHECK(rig.platform.prefs["levoit_ac_base"] == 100000);
  CHECK(rig.host.sensors[SensorType::AUTO_CLEAN_FILTER_USED] == 0.0f);
  rig.device.petpro_self_clean_running(false);
  rig.device.set_filter_seconds(100000 + 1555200 - 3600);
  tick_at(at(day + 10, 10, 0));
  CHECK(starts(rig) == 3);
  rig.device.set_filter_seconds(100000 + 1555200);
  tick_at(at(day + 10, 10, 5));  // looked at once today already
  CHECK(starts(rig) == 3);
  rig.device.publish_filter_stats_now();
  CHECK(std::fabs(rig.host.sensors[SensorType::AUTO_CLEAN_FILTER_USED] - 10.0f) < 0.05f);
  tick_at(at(day + 11, 10, 0));
  CHECK(starts(rig) == 4);
  // The start the MCU reports restarts the count
  rig.device.petpro_self_clean_running(true);
  CHECK(rig.platform.prefs["levoit_ac_base"] == 100000 + 1555200);
  CHECK(rig.device.petpro_filter_used_since_clean() == 0.0f);
  rig.device.petpro_self_clean_running(false);
  // A new filter starts it again too
  rig.device.set_filter_seconds(0);
  CHECK(rig.platform.prefs["levoit_ac_base"] == 0);
  rig.device.set_filter_seconds(155520);
  CHECK(std::fabs(rig.device.petpro_filter_used_since_clean() - 1.0f) < 0.01f);
  // Out-of-range values are refused and the entity goes back
  rig.device.on_number_command(NumberType::AUTO_CLEAN_TIME, 1440);
  CHECK(rig.host.numbers[NumberType::AUTO_CLEAN_TIME] == 600);
  rig.device.on_select_command(SelectType::AUTO_CLEAN_MODE, 3);
  CHECK(rig.host.selects[SelectType::AUTO_CLEAN_MODE] == 2);

  // After a reboot: the settings, and today's run is not repeated
  Rig again("VITALPETPRO");
  again.platform.prefs = rig.platform.prefs;
  again.platform.clock = true;
  again.device.note_number_state(NumberType::FILTER_LIFETIME_MONTHS, 6.0f);
  again.device.begin();
  CHECK(again.platform.fire("petpro_filter_init"));
  CHECK(again.host.selects[SelectType::AUTO_CLEAN_MODE] == 2);
  CHECK(again.host.numbers[NumberType::AUTO_CLEAN_TIME] == 600);
  CHECK(again.host.numbers[NumberType::AUTO_CLEAN_AFTER] == 10);
  again.device.set_filter_seconds(0);
  again.device.set_filter_seconds(1555200);
  again.platform.local = at(day + 11, 10, 3);
  again.platform.now = 20000;
  again.device.tick(20000);
  CHECK(starts(again) == 0);
  again.platform.local = at(day + 12, 10, 0);
  again.platform.now = 40000;
  again.device.tick(40000);
  CHECK(starts(again) == 1);

  // Other models: the select is not theirs
  Rig other("VITAL200S");
  other.device.on_select_command(SelectType::AUTO_CLEAN_MODE, 1);
  CHECK(other.platform.prefs.count("levoit_ac_mode") == 0);
}

static void test_vitalpetpro_timer() {
  {
    // After a boot the timer reads idle, not unknown
    Rig idle("VITALPETPRO");
    idle.device.begin();
    CHECK(idle.host.numbers.count(NumberType::TIMER) == 0);
    CHECK(idle.platform.fire("petpro_filter_init"));
    CHECK(idle.host.numbers.count(NumberType::TIMER) == 1 && idle.host.numbers[NumberType::TIMER] == 0);
    CHECK(idle.host.texts[TextSensorType::TIMER_DURATION_CURRENT] == "Off");
    CHECK(idle.host.texts[TextSensorType::TIMER_DURATION_INITIAL] == "Off");
  }
  {
    // A timer set within the first 3 s is not reset by the boot step
    Rig early("VITALPETPRO");
    early.device.begin();
    early.device.on_number_command(NumberType::TIMER, 5);
    CHECK(early.platform.fire("petpro_filter_init"));
    CHECK(early.host.texts[TextSensorType::TIMER_DURATION_CURRENT] == "5 min");
  }

  Rig rig("VITALPETPRO");
  rig.device.begin();
  rig.feed(petpro_frame("session3", "4.829"), 1000);  // on, Manual 2
  rig.platform.now = 1000;
  rig.platform.tx.clear();
  rig.device.on_number_command(NumberType::TIMER, 1);
  CHECK(rig.platform.tx.empty());  // nothing goes to the MCU
  CHECK(rig.host.texts[TextSensorType::TIMER_DURATION_CURRENT] == "1 min");
  rig.platform.now = 30000;
  rig.device.tick(30000);
  CHECK(rig.platform.last_with(0x00, 0x50) == nullptr);
  const Bytes want = petpro_frame("session11", "75.493");
  messageUpCounter = want.size() > 2 ? want[2] : 0;
  rig.platform.now = 61000;
  rig.device.tick(61000);
  CHECK(rig.platform.last_with(0x00, 0x50) != nullptr && *rig.platform.last_with(0x00, 0x50) == want);
  CHECK(rig.host.numbers[NumberType::TIMER] == 0);
  // No timer status is polled (02 1A 50)
  CHECK(rig.platform.last_with(0x1A, 0x50) == nullptr);
}

// ---- NeoClassic 650S ----
// No capture of the stock ESP exists. The expected bytes below are what the stock
// firmware's own functions produce when run in an emulator (image built
// 2026-08-17), and the two status frames decode to the values its decoder stores
// for them. test_neoclassic650s_capture() replays the frames of a real MCU.

// A well-formed 650S frame around these TLV bytes
static Bytes neo(uint8_t control, uint8_t seq, uint8_t op_low, uint8_t op_high, const char *tlv, uint8_t code = 0) {
  Bytes f = build_levoit_message({0x02, op_low, op_high}, hex(tlv), seq, control);
  f[9] = code;
  levoit_finalize_message(f, seq);
  return f;
}

// The MCU's ACK to the last command sent
static void neo_ack(Rig &rig, uint32_t now) {
  const Bytes sent = rig.platform.tx.back();
  rig.feed(neo(0x12, sent[2], sent[7], sent[8], ""), now);
}

// ACKs every command sequence that could be in flight
static void neo_ack_any(Rig &rig) {
  for (int seq = 0; seq < 256; seq++)
    rig.feed(neo(0x12, static_cast<uint8_t>(seq), 0x00, 0x50, ""), rig.platform.now + 1);
}

static const char *const NEO_STATUS_AUTO = "A5 22 07 55 00 F5 02 30 55 00 00 01 01 01 03 09 00 01 02 01 01 03 01 00 04 01 00 05 02 01 01 06 01 01 07 01 01 08 01 37 09 01 29 0A 01 16 0B 04 04 00 00 00 0C 01 03 0E 01 00 11 01 00 13 01 06 15 01 02 1E 02 C7 02 22 09 01 00 50 00 0F A0 02 14 50 29 01 01 2A 01 23 2B 01 00";
static const char *const NEO_STATUS_REFILL = "A5 22 07 46 00 2C 02 30 55 00 01 03 09 00 01 02 01 01 03 01 01 04 01 01 05 02 00 00 07 01 00 08 01 0A 09 01 26 0B 04 01 00 00 00 0C 01 05 11 01 00 13 01 09 15 01 05 1E 02 9E 02 22 06 00 00 28 00 0B B8 29 01 00 2A 01 00 2B 01 09";

static void test_neoclassic650s_commands() {
  Rig rig("NEOCLASSIC650S");
  messageUpCounter = 0x42;
  const struct {
    CommandType cmd;
    const char *frame;
  } rows[] = {
      {CommandType::setDeviceON, "A5 22 42 07 00 9A 02 00 50 00 01 01 01"},
      {CommandType::setDeviceOFF, "A5 22 42 07 00 9B 02 00 50 00 01 01 00"},
      {CommandType::setDeviceFanLvl1, "A5 22 42 07 00 62 02 33 55 00 01 01 01"},
      {CommandType::setDeviceFanLvl2, "A5 22 42 07 00 61 02 33 55 00 01 01 02"},
      {CommandType::setDeviceFanLvl3, "A5 22 42 07 00 60 02 33 55 00 01 01 03"},
      {CommandType::setDeviceFanLvl4, "A5 22 42 07 00 5F 02 33 55 00 01 01 04"},
      {CommandType::setDeviceFanLvl5, "A5 22 42 07 00 5E 02 33 55 00 01 01 05"},
      {CommandType::setFanModeManual, "A5 22 42 07 00 63 02 32 55 00 01 01 01"},
      {CommandType::setFanModeSleep, "A5 22 42 07 00 62 02 32 55 00 01 01 02"},
      {CommandType::setFanModeAuto, "A5 22 42 07 00 60 02 32 55 00 01 01 04"},
      {CommandType::setDisplayOn, "A5 22 42 07 00 8B 02 0F 50 00 01 01 01"},
      {CommandType::setDisplayOff, "A5 22 42 07 00 8C 02 0F 50 00 01 01 00"},
      {CommandType::setNightlightOff, "A5 22 42 07 00 89 02 0D 55 00 01 01 00"},
      {CommandType::requestHumidifierStatus, "A5 22 42 04 00 6A 02 31 55 00"},
      {CommandType::resetCleanReminder, "A5 22 42 07 00 32 02 65 55 00 00 01 00"},
      {CommandType::setWifiLedOn, "A5 22 42 12 00 6F 02 18 50 00 01 01 01 02 02 7D 00 03 02 7D 00 04 01 00"},
      {CommandType::setWifiLedBlinking, "A5 22 42 12 00 7E 02 18 50 00 01 01 02 02 02 F4 01 03 02 F4 01 04 01 00"},
      {CommandType::setWifiLedOff, "A5 22 42 12 00 D4 02 18 50 00 01 01 00 02 02 4B 00 03 02 4B 00 04 01 00"},
  };
  for (const auto &row : rows)
    CHECK(build_neoclassic650s_command(&rig.device, row.cmd) == hex(row.frame));
  const struct {
    uint32_t option;
    const char *frame;
  } prefs[] = {
      {0, "A5 22 42 07 00 5C 02 37 55 00 01 01 03"},
      {1, "A5 22 42 07 00 5A 02 37 55 00 01 01 05"},
      {2, "A5 22 42 07 00 59 02 37 55 00 01 01 06"},
      {3, "A5 22 42 07 00 58 02 37 55 00 01 01 07"},
  };
  for (const auto &row : prefs) {
    rig.device.publish_select(SelectType::AUTO_MODE, row.option);
    CHECK(build_neoclassic650s_command(&rig.device, CommandType::setAutoPreference) == hex(row.frame));
  }
  rig.device.publish_number(NumberType::HUMIDITY_TARGET, 50);
  CHECK(build_neoclassic650s_command(&rig.device, CommandType::setHumidityTarget) == hex("A5 22 42 07 00 2E 02 36 55 00 01 01 32"));
  rig.device.publish_number(NumberType::HUMIDITY_TARGET, 90);
  CHECK(build_neoclassic650s_command(&rig.device, CommandType::setHumidityTarget) == hex("A5 22 42 07 00 06 02 36 55 00 01 01 5A"));
  // The stock ESP sends nothing outside 20-90
  rig.device.publish_number(NumberType::HUMIDITY_TARGET, 91);
  CHECK(build_neoclassic650s_command(&rig.device, CommandType::setHumidityTarget).empty());
  rig.device.publish_number(NumberType::HUMIDITY_TARGET, 19);
  CHECK(build_neoclassic650s_command(&rig.device, CommandType::setHumidityTarget).empty());
  CHECK(build_neoclassic650s_command(&rig.device, CommandType::setDeviceFanLvl6).empty());
  CHECK(build_neoclassic650s_command(&rig.device, CommandType::setDisplayLockOn).empty());
}

static void test_neoclassic650s_status() {
  Rig rig("NEOCLASSIC650S");
  CHECK(rig.device.speed_count() == 5 && rig.device.has_auto() && !rig.device.has_air_quality());
  rig.feed(hex(NEO_STATUS_AUTO), 1000);
  // Answered with the MCU's sequence, protocol 02, no error
  CHECK(rig.platform.tx.size() == 1);
  CHECK(rig.platform.tx.back() == neo(0x12, 0x07, 0x30, 0x55, ""));
  // Auto at running level 3; the fan keeps the Manual level, 2
  CHECK(rig.host.fan_power == 1 && rig.host.fan_speed == 2 && rig.host.fan_mode == 2);
  CHECK(rig.host.sensors[SensorType::MIST_LEVEL] == 3);
  CHECK(rig.host.texts[TextSensorType::MCU_VERSION] == "1.0.09");
  CHECK(rig.host.binaries[BinarySensorType::TANK_REMOVED] == false);
  CHECK(rig.host.binaries[BinarySensorType::WATER_TANK_EMPTY] == false);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == true);
  CHECK(rig.host.switches[SwitchType::DISPLAY] == true);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 55);
  CHECK(rig.host.sensors[SensorType::HUMIDITY] == 41);
  CHECK(std::fabs(rig.host.sensors[SensorType::TEMPERATURE] - 21.7f) < 0.01f);  // 71.1 F
  CHECK(rig.host.selects[SelectType::AUTO_MODE] == 2);                          // 6, Moderate
  CHECK(rig.host.white_on && rig.host.white_brightness == 80 && rig.host.white_kelvin == 4000);
  CHECK(rig.host.binaries[BinarySensorType::CLEAN_REMINDER] == true);
  CHECK(rig.host.sensors[SensorType::CLEAN_PROGRESS] == 35);
  CHECK(rig.host.binaries[BinarySensorType::MCU_FAULT] == false);
  CHECK(rig.host.texts[TextSensorType::ERROR_MESSAGE] == "Ok");

  // Tank off and empty: both error bits (09) have sensors and are no fault.
  // Target 10 and preference 9 are out of range and ignored, as in stock.
  rig.feed(hex(NEO_STATUS_REFILL), 2000);
  CHECK(rig.host.binaries[BinarySensorType::TANK_REMOVED] == true);
  CHECK(rig.host.binaries[BinarySensorType::WATER_TANK_EMPTY] == true);
  CHECK(rig.host.binaries[BinarySensorType::HUMIDIFYING] == false);
  CHECK(rig.host.binaries[BinarySensorType::MCU_FAULT] == false);
  CHECK(rig.host.texts[TextSensorType::ERROR_MESSAGE] == "Ok");
  CHECK(rig.host.sensors[SensorType::MIST_LEVEL] == 0);
  CHECK(rig.host.fan_mode == 0 && rig.host.fan_speed == 5);
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 55);
  CHECK(rig.host.selects[SelectType::AUTO_MODE] == 2);
  CHECK(!rig.host.white_on && rig.host.white_brightness == 40 && rig.host.white_kelvin == 3000);

  // Target reached: on, in Auto or Sleep, tank and water there, not misting
  const struct {
    const char *tlv;
    bool reached;
  } stops[] = {{"02 01 01 03 01 00 04 01 00 07 01 00 0B 04 04 00 00 00", true},
               {"02 01 01 03 01 00 04 01 00 07 01 01 0B 04 04 00 00 00", false},
               {"02 01 01 03 01 00 04 01 00 07 01 00 0B 04 02 00 00 00", true},
               {"02 01 01 03 01 00 04 01 00 07 01 00 0B 04 01 00 00 00", false},
               {"02 01 01 03 01 01 04 01 00 07 01 00 0B 04 04 00 00 00", false},
               {"02 01 01 03 01 00 04 01 01 07 01 00 0B 04 04 00 00 00", false},
               {"02 01 00 03 01 00 04 01 00 07 01 00 0B 04 04 00 00 00", false}};
  for (const auto &row : stops) {
    Rig stop("NEOCLASSIC650S");
    stop.feed(neo(0x22, 1, 0x30, 0x55, row.tlv), 1000);
    CHECK(stop.host.binaries[BinarySensorType::TARGET_REACHED] == row.reached);
  }

  // Real faults
  rig.feed(neo(0x22, 8, 0x30, 0x55, "02 01 01 2B 01 03"), 3000);
  CHECK(rig.host.binaries[BinarySensorType::MCU_FAULT] == true);
  CHECK(rig.host.texts[TextSensorType::ERROR_MESSAGE] == "Dry burning");
  rig.feed(neo(0x22, 9, 0x30, 0x55, "02 01 01 2B 01 04 11 01 05"), 4000);
  CHECK(rig.host.texts[TextSensorType::ERROR_MESSAGE] == "Fault (bits 04, code 5)");
  // A report with neither field leaves the fault alone
  rig.feed(neo(0x22, 10, 0x30, 0x55, "02 01 01 09 01 2A"), 5000);
  CHECK(rig.host.binaries[BinarySensorType::MCU_FAULT] == true);
  CHECK(rig.host.sensors[SensorType::HUMIDITY] == 42);

  // Fields that do not add up: nothing is taken from the report
  rig.feed(neo(0x22, 11, 0x30, 0x55, "02 01 00 09 05 2B"), 6000);
  CHECK(rig.host.fan_power == 1 && rig.host.sensors[SensorType::HUMIDITY] == 42);
  rig.feed(neo(0x22, 12, 0x30, 0x55, "02"), 7000);
  rig.feed(neo(0x22, 13, 0x30, 0x55, ""), 8000);
  CHECK(rig.host.fan_power == 1);
  // The power button, and the 15 s reset hold, which changes nothing here
  rig.feed(neo(0x22, 14, 0x42, 0x51, "01 01 02"), 9000);
  CHECK(rig.host.binaries[BinarySensorType::POWER_BUTTON_HELD] == true);
  rig.feed(neo(0x22, 15, 0x42, 0x51, "01 01 03"), 9500);
  CHECK(rig.host.binaries[BinarySensorType::POWER_BUTTON_HELD] == false);
  const size_t before = rig.platform.tx.size();
  rig.feed(neo(0x22, 16, 0x43, 0x51, ""), 9900);
  CHECK(rig.platform.tx.size() == before + 1);  // the ACK only
}

// The frames of a real MCU (1.0.05) from devices/levoit-neoclassic-650s/uart/,
// in order, with the state the entities should show after some of them
static void test_neoclassic650s_capture() {
  std::ifstream input("devices/levoit-neoclassic-650s/uart/esphome-capture.txt");
  CHECK(input.is_open());
  Rig rig("NEOCLASSIC650S");
  auto &h = rig.host;
  using B = BinarySensorType;
  unsigned sent = 0, received = 0, checked = 0;
  std::string line;
  while (std::getline(input, line)) {
    std::istringstream row(line);
    std::string stamp, direction, rest;
    if (line[0] == '#' || !(row >> stamp >> direction) || (direction != "MCU->ESP" && direction != "ESP->MCU"))
      continue;
    std::getline(row, rest);
    const auto packet = hex(rest.c_str());
    CHECK(packet.size() >= 10 && levoit_checksum(packet.data(), packet.size()) == packet[5]);
    if (direction == "ESP->MCU") {
      sent++;
      continue;
    }
    received++;
    const size_t acks = rig.platform.tx.size();
    rig.feed(packet, static_cast<uint32_t>(std::stod(stamp) * 1000) + 1000);
    // Every message is answered, an ACK is not. At 88.67 the high step is the
    // 50 % the host had asked for. This rig did not ask, so it sets 100 % again.
    const bool restores = stamp == "88.67";
    CHECK(rig.platform.tx.size() == acks + (packet[1] == 0x22 ? 1 : 0) + (restores ? 1 : 0));
    if (restores)
      CHECK(rig.platform.tx.back()[7] == 0x0B && rig.platform.tx.back()[21] == 100);

    const auto at = [&](const char *time) {
      if (stamp != time)
        return false;
      checked++;
      return true;
    };
    if (at("0.00")) {  // off
      CHECK(h.fan_power == 0 && h.fan_mode == 2 && h.fan_speed == 5);
      CHECK(h.texts[TextSensorType::MCU_VERSION] == "1.0.05");
      CHECK(h.numbers[NumberType::HUMIDITY_TARGET] == 55 && h.sensors[SensorType::HUMIDITY] == 38);
      CHECK(std::fabs(h.sensors[SensorType::TEMPERATURE] - 21.3f) < 0.01f);
      CHECK(h.selects[SelectType::AUTO_MODE] == 0 && h.switches[SwitchType::DISPLAY] == true);
      CHECK(h.binaries[B::HUMIDIFYING] == false && h.binaries[B::TARGET_REACHED] == false);
    }
    if (at("17.94"))  // Manual 3
      CHECK(h.fan_power == 1 && h.fan_mode == 0 && h.fan_speed == 3 && h.sensors[SensorType::MIST_LEVEL] == 3);
    if (at("26.87"))  // Sleep: runs at 1, Manual 5 is kept
      CHECK(h.fan_mode == 1 && h.fan_speed == 5 && h.sensors[SensorType::MIST_LEVEL] == 1);
    if (at("88.67"))  // night light high 50 % at 2200 K
      CHECK(h.white_on && h.white_brightness == 50 && h.white_kelvin == 2200);
    if (at("114.81"))  // target 20 % reached
      CHECK(h.binaries[B::HUMIDIFYING] == false && h.binaries[B::TARGET_REACHED] == true);
    if (at("284.62"))  // Sleep, panel dark by itself: the setting stays on
      CHECK(h.fan_mode == 1 && h.switches[SwitchType::DISPLAY] == true);
    if (at("311.11")) {  // tank lifted: not misting, not "target reached", no fault
      CHECK(h.binaries[B::TANK_REMOVED] == true && h.binaries[B::WATER_TANK_EMPTY] == false);
      CHECK(h.binaries[B::HUMIDIFYING] == false && h.binaries[B::TARGET_REACHED] == false);
      CHECK(h.binaries[B::MCU_FAULT] == false);
    }
    if (at("317.34"))
      CHECK(h.binaries[B::TANK_REMOVED] == false && h.binaries[B::HUMIDIFYING] == true);
    if (at("336.71") || at("409.73"))
      CHECK(h.binaries[B::POWER_BUTTON_HELD] == true);
    if (at("340.63") || at("419.75"))  // 5142 03; after a 15 s hold only 5143
      CHECK(h.binaries[B::POWER_BUTTON_HELD] == false);
  }
  CHECK(sent == 41 && received == 279 && checked == 12);
}

// One command at a time, the next after the ACK; 2 s, three repeats
static void test_neoclassic650s_queue() {
  Rig rig("NEOCLASSIC650S");
  rig.device.begin();
  rig.platform.network = NetworkState::CONNECTING;
  CHECK(rig.platform.fire("neoclassic650s_boot_status"));
  auto &tx = rig.platform.tx;
  // A timer left on the panel is cleared first, then the status is asked for;
  // the timer entities read 0, not unknown
  CHECK(rig.host.numbers.count(NumberType::TIMER) == 1 && rig.host.numbers[NumberType::TIMER] == 0);
  CHECK(rig.host.sensors.count(SensorType::TIMER_CURRENT) == 1 && rig.host.sensors[SensorType::TIMER_CURRENT] == 0);
  CHECK(tx.size() == 1 && tx[0][7] == 0x19 && tx[0].back() == 0);
  rig.feed(neo(0x12, tx[0][2], 0x19, 0x50, ""), 50);
  CHECK(tx.size() == 2 && tx[1][7] == 0x31);
  tx.erase(tx.begin());
  rig.device.sendCommand(CommandType::setDisplayOff);
  rig.device.sendCommand(CommandType::setDeviceON);
  CHECK(tx.size() == 1);  // both wait
  // An ACK for another sequence number does not release the queue
  rig.feed(neo(0x12, tx[0][2] + 1, 0x31, 0x55, ""), 100);
  CHECK(tx.size() == 1);
  // The status comes back in the ACK and is not itself acknowledged
  rig.feed(neo(0x12, tx[0][2], 0x31, 0x55, "02 01 01 09 01 30"), 200);
  CHECK(rig.host.fan_power == 1 && rig.host.sensors[SensorType::HUMIDITY] == 48);
  CHECK(rig.platform.acks() == 0);
  CHECK(tx.size() == 2 && tx[1][7] == 0x0F);
  // No answer: the same frame again at 2 s steps, then the next command
  const Bytes display = tx[1];
  auto count = [&](const Bytes &f) { return std::count(tx.begin(), tx.end(), f); };
  for (uint32_t t = 300; t <= 8100; t += 100) {
    rig.platform.now = t;
    rig.device.tick(t);
  }
  CHECK(count(display) == 4);
  CHECK(rig.platform.last_with(0x00, 0x50) == nullptr);
  rig.platform.now = 8300;
  rig.device.tick(8300);
  CHECK(rig.platform.last_with(0x00, 0x50) != nullptr);
  // Off passes what is waiting, and drops it
  {
    Rig off("NEOCLASSIC650S");
    off.device.sendCommand(CommandType::setDisplayOn);
    off.device.sendCommand(CommandType::setFanModeAuto);
    off.device.sendCommand(CommandType::setDeviceFanLvl5);
    off.device.sendCommand(CommandType::setDeviceOFF);
    neo_ack(off, 10);
    CHECK(off.platform.tx.size() == 2 && off.platform.tx.back()[7] == 0x00 && off.platform.tx.back().back() == 0);
    neo_ack(off, 20);
    CHECK(off.platform.tx.size() == 2);
  }
  // Off keeps what still means something when the unit is off: the end of a
  // scene, the cleaning reminder, the night light
  {
    const auto waiting = [](const std::function<void(Rig &)> &before, const std::function<void(Rig &)> &act) {
      Rig r("NEOCLASSIC650S");
      r.feed(hex(NEO_STATUS_AUTO), 1000);
      r.feed(neo(0x22, 8, 0x30, 0x55, "13 01 03"), 1100);
      auto &tx = r.platform.tx;
      const auto drain = [&] {
        for (size_t n = 0; n != tx.size();) {
          n = tx.size();
          neo_ack_any(r);
        }
      };
      drain();
      before(r);
      drain();
      tx.clear();
      r.device.sendCommand(CommandType::setDisplayOff);  // in flight
      act(r);
      r.device.on_fan_command(0, -1, -1);
      drain();
      std::string ops;
      char text[8];
      for (const auto &f : tx)
        if (f[1] == 0x22 && f[7] != 0x31) {
          std::snprintf(text, sizeof(text), "%02X:%02X ", f[7], f[12]);
          ops += text;
        }
      return ops;
    };
    const auto nothing = [](Rig &) {};
    const auto scene = [](Rig &r) { r.device.on_select_command(SelectType::SCENE, 1); };
    CHECK(waiting(scene, nothing) == "0F:00 66:01 00:00 ");
    CHECK(waiting(nothing, scene) == "0F:00 66:01 00:00 ");  // not started, so only the end
    CHECK(waiting(scene, [](Rig &r) { r.device.on_select_command(SelectType::SCENE, 0); }) == "0F:00 61:01 66:01 00:00 ");
    CHECK(waiting(nothing, [](Rig &r) { r.device.sendCommand(CommandType::resetCleanReminder); }) == "0F:00 65:00 00:00 ");
    CHECK(waiting(nothing, [](Rig &r) { r.device.send_white_light(false, 0, 3000); }).find("0D:00 00:00 ") != std::string::npos);
    CHECK(waiting(nothing, [](Rig &r) { r.device.send_white_light(true, 50, 3000); }) == "0F:00 0B:01 00:00 ");
    CHECK(waiting(nothing, [](Rig &r) {
            r.device.sendCommand(CommandType::setDeviceON);
            r.device.sendCommand(CommandType::setDisplayOn);
            r.device.on_fan_command(-1, 5, -1);
            r.device.on_number_command(NumberType::HUMIDITY_TARGET, 60);
            r.device.on_select_command(SelectType::AUTO_MODE, 1);
          }) == "0F:00 00:00 ");
    // A full queue does not refuse it
    CHECK(waiting(nothing, [](Rig &r) {
            for (int i = 0; i < 20; i++)
              r.device.sendCommand(CommandType::setFanModeAuto);
          }) == "0F:00 00:00 ");
  }
  // A refusal releases the queue too
  rig.device.sendCommand(CommandType::setDisplayOn);
  const Bytes on = *rig.platform.last_with(0x00, 0x50);
  rig.feed(neo(0x52, on[2], 0x00, 0x50, "", 0x16), 8400);
  // whatever else tick() queued (the Wi-Fi light) goes first; answer it all
  for (uint32_t t = 8500; t < 9000; t += 100)
    neo_ack(rig, t);
  CHECK(rig.platform.last_with(0x0F, 0x50)->back() == 0x01);
}

static void test_neoclassic650s_control() {
  Rig rig("NEOCLASSIC650S");
  auto &tx = rig.platform.tx;
  uint32_t now = 1000;
  // Answers everything in flight; returns the commands sent since `from`
  auto drain = [&](size_t from) {
    std::string ops;
    for (size_t i = from; i < tx.size(); i++) {
      if (tx[i][1] != 0x22)
        continue;
      char b[32];
      std::snprintf(b, sizeof(b), "%02X:%02X ", tx[i][7], tx[i].size() > 10 ? tx[i].back() : 0);
      ops += b;
      const Bytes sent = tx[i];
      rig.feed(neo(0x12, sent[2], sent[7], sent[8], ""), ++now);
    }
    return ops;
  };
  rig.feed(hex(NEO_STATUS_AUTO), ++now);
  size_t from = tx.size();
  // A level in Auto: Manual, then the level
  rig.device.on_fan_command(-1, 4, -1);
  CHECK(drain(from) == "32:01 33:04 ");
  // Already Manual: the level alone
  from = tx.size();
  rig.device.on_fan_command(-1, 1, -1);
  CHECK(drain(from) == "33:01 ");
  // Target: refused in Manual, the number goes back
  from = tx.size();
  rig.device.on_number_command(NumberType::HUMIDITY_TARGET, 60);
  CHECK(drain(from).empty());
  CHECK(rig.host.numbers[NumberType::HUMIDITY_TARGET] == 55);
  // While off, a mode switches the unit on first
  rig.feed(neo(0x22, 20, 0x30, 0x55, "02 01 00 0B 04 01 00 00 00"), ++now);
  from = tx.size();
  rig.device.on_fan_command(-1, -1, 1);
  CHECK(drain(from) == "00:01 32:02 ");
  // Off stays one command
  from = tx.size();
  rig.device.on_fan_command(0, -1, -1);
  CHECK(drain(from) == "00:00 ");
  // In Sleep and on, the target goes out and the status is asked for after it
  rig.feed(neo(0x22, 21, 0x30, 0x55, "02 01 01 0B 04 02 00 00 00"), ++now);
  from = tx.size();
  rig.device.on_number_command(NumberType::HUMIDITY_TARGET, 60);
  CHECK(rig.platform.fire("neoclassic650s_status"));
  CHECK(drain(from) == "36:3C 31:00 ");
  // Auto preference (Turbo, 5): on its own, the mode stays
  from = tx.size();
  rig.device.on_select_command(SelectType::AUTO_MODE, 1);
  CHECK(rig.platform.fire("neoclassic650s_status"));
  CHECK(drain(from) == "37:05 31:00 ");
  // and it never switches the unit on
  {
    Rig off("NEOCLASSIC650S");
    off.feed(neo(0x22, 1, 0x30, 0x55, "02 01 00 13 01 03"), 1000);
    off.device.on_select_command(SelectType::AUTO_MODE, 1);
    CHECK(off.platform.last_with(0x37, 0x55) == nullptr && off.platform.last_with(0x00, 0x50) == nullptr);
  }
  // Night light: the level in use (2, high) takes the brightness, low keeps 20
  rig.feed(neo(0x22, 22, 0x30, 0x55, "22 09 00 00 50 00 0F A0 02 14 50"), ++now);
  from = tx.size();
  messageUpCounter = 0x42;
  rig.device.send_white_light(true, 80, 4000);
  CHECK(tx.back() == hex("A5 22 42 17 00 F8 02 0B 55 00 01 01 01 05 01 02 06 01 14 07 01 50 02 01 50 03 02 A0 0F"));
  drain(from);
  from = tx.size();
  rig.device.send_white_light(true, 0, 9000);  // clamped to 1 % and 5500 K
  CHECK(tx.back() == neo(0x22, tx.back()[2], 0x0B, 0x55, "01 01 01 05 01 02 06 01 14 07 01 01 02 01 01 03 02 7C 15"));
  drain(from);
  from = tx.size();
  rig.device.send_white_light(false, 50, 3000);
  CHECK(drain(from) == "0D:00 ");
  CHECK(rig.platform.fire("neoclassic650s_status"));
  from = tx.size();
  rig.device.reset_clean_reminder();
  drain(tx.size() - 1);
  CHECK(rig.platform.last_with(0x65, 0x55) != nullptr);
}

// Scenes. The frames are what the stock firmware's own functions build in the
// emulator; no capture of a scene exists.
static void test_neoclassic650s_scenes() {
  // ACKs what waits until nothing new goes out; the opcodes (low byte) sent
  // since the last call, without the status requests
  const auto sent = [](Rig &rig) {
    auto &tx = rig.platform.tx;
    for (size_t n = 0; n != tx.size();) {
      n = tx.size();
      neo_ack_any(rig);
    }
    std::string ops;
    char text[4];
    for (const auto &f : tx)
      if (f[1] == 0x22 && f[7] != 0x31) {
        std::snprintf(text, sizeof(text), "%02X ", f[7]);
        ops += text;
      }
    return ops;
  };
  // NEO_STATUS_AUTO: Auto Smart 6, target 55, Manual level 2, light on 80 %, 4000 K
  const auto ready = [&](Rig &rig, const char *more) {
    rig.feed(hex(NEO_STATUS_AUTO), 1000);
    rig.feed(neo(0x22, 8, 0x30, 0x55, more), 1100);
    sent(rig);
    rig.platform.tx.clear();
  };
  const auto frame = [](Rig &rig, CommandType cmd) {
    messageUpCounter = 0x42;
    return build_neoclassic650s_command(&rig.device, cmd);
  };
  const Bytes start = hex("A5 22 42 07 00 30 02 66 55 00 01 01 00"), end = hex("A5 22 42 07 00 2F 02 66 55 00 01 01 01");
  const struct {
    const char *state;
    uint32_t scene;
    float minutes;
    const char *config;
  } scenes[] = {
      {"13 01 03", 2, 15, "A5 22 42 28 00 F3 02 60 55 00 01 01 01 02 01 04 04 01 03 05 01 37 06 01 01 07 01 02 0A 02 84 03 0B 01 64 0C 01 01 0E 02 48 0D 0F 02 34 08"},
      {"0B 04 01 00 00 00 15 01 04", 1, 30, "A5 22 42 17 00 EA 02 60 55 00 01 01 01 02 01 01 03 01 04 06 01 01 07 01 01 0D 02 08 07"},
      {"0B 04 02 00 00 00 08 01 32", 3, 15, "A5 22 42 13 00 D9 02 60 55 00 01 01 01 02 01 02 05 01 32 06 01 01 07 01 03"},
      {"02 01 00", 2, 15, "A5 22 42 1F 00 49 02 60 55 00 01 01 00 06 01 01 07 01 02 0A 02 84 03 0B 01 64 0C 01 01 0E 02 48 0D 0F 02 34 08"}};
  for (const auto &row : scenes) {
    Rig rig("NEOCLASSIC650S");
    ready(rig, row.state);
    rig.device.on_number_command(NumberType::SCENE_MINUTES, row.minutes);
    CHECK(rig.platform.prefs["levoit_scene_min"] == static_cast<uint32_t>(row.minutes));
    rig.device.on_select_command(SelectType::SCENE, row.scene);
    CHECK(sent(rig) == "60 66 ");
    CHECK(frame(rig, CommandType::setSceneConfig) == hex(row.config));
    CHECK(frame(rig, CommandType::setSceneStart) == start && frame(rig, CommandType::setSceneEnd) == end);
  }

  // The time is up: what ran before comes back, then the end
  Rig rig("NEOCLASSIC650S");
  ready(rig, "13 01 03");
  rig.device.on_select_command(SelectType::SCENE, 2);
  CHECK(sent(rig) == "60 66 ");
  // The MCU's fade changes the brightness; the button's steps are left alone
  rig.feed(neo(0x22, 9, 0x30, 0x55, "22 09 01 02 28 00 0B B8 01 28 50"), 3000);
  CHECK(sent(rig) == "60 66 ");
  // Another scene keeps what ran before the first one
  rig.device.on_select_command(SelectType::SCENE, 3);
  CHECK(sent(rig) == "60 66 60 66 ");
  rig.platform.tx.clear();
  CHECK(rig.platform.fire("neoclassic650s_scene"));
  CHECK(sent(rig) == "61 66 ");
  CHECK(rig.host.selects[SelectType::SCENE] == 0);
  CHECK(frame(rig, CommandType::setSceneRestore) ==
        hex("A5 22 42 1D 00 B3 02 61 55 00 01 01 01 02 01 04 03 01 02 04 01 03 05 01 37 06 01 01 08 01 50 07 02 A0 0F"));
  CHECK(!rig.platform.fire("neoclassic650s_scene"));
  rig.feed(neo(0x22, 10, 0x30, 0x55, "22 09 01 00 50 00 0F A0 02 14 50"), 4000);
  sent(rig);
  rig.platform.tx.clear();
  rig.device.on_select_command(SelectType::SCENE, 0);  // nothing runs
  CHECK(sent(rig).empty());

  const struct {
    const char *what;
    std::function<void(Rig &)> act;
    const char *ops;
  } ends[] = {
      {"off", [](Rig &r) { r.device.on_select_command(SelectType::SCENE, 0); }, "61 66 "},
      {"panel", [](Rig &r) { r.feed(neo(0x22, 9, 0x63, 0x55, ""), 2000); }, "61 66 "},
      {"panel changes the scene", [](Rig &r) { r.feed(neo(0x22, 9, 0x62, 0x55, "00 01 01 01 01 03"), 2000); }, ""},
      {"tank lifted", [](Rig &r) { r.feed(neo(0x22, 9, 0x30, 0x55, "03 01 01"), 2000); }, "61 66 "},
      {"empty", [](Rig &r) { r.feed(neo(0x22, 9, 0x30, 0x55, "04 01 01"), 2000); }, "61 66 "},
      {"switched off", [](Rig &r) { r.feed(neo(0x22, 9, 0x30, 0x55, "02 01 00"), 2000); }, "66 "},
      {"host: power off", [](Rig &r) { r.device.on_fan_command(0, -1, -1); }, "66 00 "},
      {"host: level", [](Rig &r) { r.device.on_fan_command(-1, 5, -1); }, "61 66 "},
      {"host: light off", [](Rig &r) { r.device.send_white_light(false, 0, 3000); }, "61 66 "},
      {"host: target", [](Rig &r) { r.device.on_number_command(NumberType::HUMIDITY_TARGET, 60); }, "61 66 36 "}};
  for (const auto &row : ends) {
    Rig run("NEOCLASSIC650S");
    ready(run, "13 01 03");
    run.device.on_select_command(SelectType::SCENE, 1);
    sent(run);
    run.platform.tx.clear();
    row.act(run);
    const std::string ops = sent(run);
    if (ops.compare(0, std::strlen(row.ops), row.ops) != 0 || (*row.ops == 0 && !ops.empty()))
      std::fprintf(stderr, "scene, %s: %s\n", row.what, ops.c_str());
    CHECK(ops.compare(0, std::strlen(row.ops), row.ops) == 0 && (*row.ops != 0 || ops.empty()));
    CHECK(run.device.get_scene().type == (*row.ops == 0 ? 1 : 0));
    CHECK(*row.ops == 0 || run.host.selects[SelectType::SCENE] == 0);
    if (std::strcmp(row.what, "panel") == 0)  // power and light off, as the stock ESP
      CHECK(frame(run, CommandType::setSceneRestore) ==
            hex("A5 22 42 1D 00 B5 02 61 55 00 01 01 00 02 01 04 03 01 02 04 01 03 05 01 37 06 01 00 08 01 50 07 02 A0 0F"));
  }

  // Refused, and the select goes back
  for (const char *field : {"03 01 01", "04 01 01", "2B 01 02"}) {
    Rig no("NEOCLASSIC650S");
    ready(no, field);
    no.device.on_select_command(SelectType::SCENE, 2);
    CHECK(sent(no).empty() && no.host.selects[SelectType::SCENE] == 0);
  }
  // A scene left over from before a restart of the ESP: Off ends it
  Rig left("NEOCLASSIC650S");
  ready(left, "22 09 01 02 28 00 0B B8 01 28 50");
  left.device.on_select_command(SelectType::SCENE, 0);
  CHECK(sent(left) == "66 ");
}

// What the stock ESP refuses: 11605000, 11606000, 11018000, 11005000
static void test_neoclassic650s_protections() {
  const char *const blocked[] = {"03 01 01", "04 01 01", "2B 01 02", "11 01 05"};
  for (const char *field : blocked) {
    Rig rig("NEOCLASSIC650S");
    rig.feed(hex(NEO_STATUS_AUTO), 1000);
    rig.feed(neo(0x22, 8, 0x30, 0x55, field), 2000);
    const size_t before = rig.platform.tx.size();
    rig.host.fan_reports = 0;
    rig.device.on_fan_command(-1, 5, -1);
    rig.device.on_fan_command(-1, -1, 0);
    CHECK(rig.platform.tx.size() == before);
    // Auto is refused too, except for an empty tank
    rig.device.on_fan_command(-1, -1, 2);
    const bool empty_only = std::strcmp(field, "04 01 01") == 0;
    CHECK((rig.platform.last_with(0x32, 0x55) != nullptr) == empty_only);
    for (int i = 0; i < 2; i++)
      neo_ack_any(rig);
    rig.platform.tx.clear();
    CHECK(rig.platform.last_with(0x32, 0x55) == nullptr && rig.platform.last_with(0x33, 0x55) == nullptr);
    CHECK(rig.host.fan_mode == 2 && rig.host.fan_speed == 2);  // the entity goes back
    // Off always works, and so does on
    rig.device.on_fan_command(0, -1, -1);
    CHECK(rig.platform.last_with(0x00, 0x50) != nullptr && rig.platform.last_with(0x00, 0x50)->back() == 0);
    // Off together with a level: the off goes out, the level does not
    rig.device.on_fan_command(0, 3, -1);
    CHECK(rig.platform.last_with(0x33, 0x55) == nullptr);
    // Water back: commands go out again
    rig.platform.tx.clear();
    neo_ack_any(rig);
    rig.feed(neo(0x22, 9, 0x30, 0x55, "02 01 01 03 01 00 04 01 00 2B 01 00 11 01 00"), 3000);
    for (int i = 0; i < 6; i++)
      neo_ack_any(rig);
    rig.device.on_fan_command(-1, 5, -1);
    for (int i = 0; i < 6; i++)
      neo_ack_any(rig);
    CHECK(rig.platform.last_with(0x33, 0x55) != nullptr);
  }
  // No target without water
  Rig rig("NEOCLASSIC650S");
  rig.feed(hex(NEO_STATUS_AUTO), 1000);
  rig.feed(neo(0x22, 8, 0x30, 0x55, "04 01 01"), 2000);
  rig.device.on_number_command(NumberType::HUMIDITY_TARGET, 70);
  CHECK(rig.platform.last_with(0x36, 0x55) == nullptr && rig.host.numbers[NumberType::HUMIDITY_TARGET] == 55);
  // Display: with the unit on, not in Sleep
  rig.device.on_switch_command(SwitchType::DISPLAY, false);
  CHECK(rig.platform.last_with(0x0F, 0x50) != nullptr);
  for (const char *state : {"02 01 01 0B 04 02 00 00 00", "02 01 00 0B 04 01 00 00 00"}) {
    Rig dark("NEOCLASSIC650S");
    dark.feed(neo(0x22, 8, 0x30, 0x55, state), 1000);
    dark.feed(neo(0x22, 9, 0x30, 0x55, "05 02 01 00"), 1100);
    dark.device.on_switch_command(SwitchType::DISPLAY, false);
    CHECK(dark.platform.last_with(0x0F, 0x50) == nullptr && dark.host.switches[SwitchType::DISPLAY] == true);
  }
  // Nothing the MCU reports makes the ESP send anything but the ACK
  for (const char *field : {"03 01 01", "04 01 01", "2B 01 0F", "11 01 05", "02 01 00", "0B 04 02 00 00 00", "05 02 00 00"}) {
    Rig quiet("NEOCLASSIC650S");
    quiet.feed(hex(NEO_STATUS_AUTO), 1000);
    quiet.feed(neo(0x22, 8, 0x30, 0x55, field), 2000);
    CHECK(quiet.platform.tx.size() == 2 && quiet.platform.acks() == 2);
  }
}

// The button's two steps survive a brightness set from the host
static void test_neoclassic650s_light_steps() {
  Rig rig("NEOCLASSIC650S");
  auto &tx = rig.platform.tx;
  uint32_t now = 1000;
  uint8_t seq = 40;
  auto report = [&](const char *light) { rig.feed(neo(0x22, seq++, 0x30, 0x55, light), now += 100); };
  // ACK what is in flight until nothing new is sent; the 02 0B 55 frames' values
  auto drain = [&] {
    for (size_t n = 0; n != tx.size();) {
      n = tx.size();
      const Bytes *last = nullptr;
      for (const auto &f : tx)
        if (f[1] == 0x22) last = &f;
      if (last != nullptr) {
        const Bytes sent = *last;
        rig.feed(neo(0x12, sent[2], sent[7], sent[8], ""), now += 10);
      }
    }
  };
  // {on, level, low, high, brightness} of a 02 0B 55 frame
  auto values = [](const Bytes &f) { return Bytes{f[12], f[15], f[18], f[21], f[24]}; };
  // First report: taken over and saved, nothing sent
  report("22 09 00 00 14 00 15 7C 01 14 64");  // off, low 20, high 100
  CHECK(rig.host.numbers[NumberType::NIGHTLIGHT_LOW] == 20 && rig.host.numbers[NumberType::NIGHTLIGHT_HIGH] == 100);
  CHECK(rig.platform.prefs[LevoitDevice::PREF_NIGHTLIGHT_LOW] == 20);
  CHECK(rig.platform.last_with(0x0B, 0x55) == nullptr);
  // The slider at 70 % overwrites low for now and is left alone
  rig.device.send_white_light(true, 70, 4000);
  CHECK(values(*rig.platform.last_with(0x0B, 0x55)) == (Bytes{1, 1, 70, 100, 70}));
  drain();
  size_t sent = tx.size();
  report("22 09 01 00 46 00 0F A0 01 46 64");
  CHECK(tx.size() == sent + 1);  // the ACK only
  CHECK(rig.host.numbers[NumberType::NIGHTLIGHT_LOW] == 20);
  // Off from the host: the steps go back first, then off
  rig.device.send_white_light(false, 70, 4000);
  CHECK(values(*rig.platform.last_with(0x0B, 0x55)) == (Bytes{0, 1, 20, 100, 20}));
  drain();
  CHECK(rig.platform.last_with(0x0D, 0x55) != nullptr);
  report("22 09 00 00 14 00 0F A0 01 14 64");
  // Off from the panel after the slider: the report triggers it
  rig.device.send_white_light(true, 70, 4000);
  drain();
  report("22 09 01 00 46 00 0F A0 01 46 64");
  tx.clear();
  report("22 09 00 00 46 00 0F A0 01 46 64");
  drain();
  CHECK(values(*rig.platform.last_with(0x0B, 0x55)) == (Bytes{0, 1, 20, 100, 20}));
  // The MCU ignored that: nothing is repeated on the same report, and the next
  // tap is corrected
  tx.clear();
  report("22 09 00 00 46 00 0F A0 01 46 64");
  CHECK(rig.platform.last_with(0x0B, 0x55) == nullptr);
  report("22 09 01 00 46 00 0F A0 01 46 64");
  drain();
  CHECK(values(*rig.platform.last_with(0x0B, 0x55)) == (Bytes{1, 1, 20, 100, 20}));
  report("22 09 01 00 14 00 0F A0 01 14 64");
  // A brightness equal to a step picks that step, and overwrites nothing
  rig.device.send_white_light(true, 100, 4000);
  CHECK(values(*rig.platform.last_with(0x0B, 0x55)) == (Bytes{1, 2, 20, 100, 100}));
  drain();
  report("22 09 01 00 64 00 0F A0 02 14 64");
  // Changing a step: saved, sent, and it shows at once when in use
  rig.device.on_number_command(NumberType::NIGHTLIGHT_HIGH, 80);
  CHECK(values(*rig.platform.last_with(0x0B, 0x55)) == (Bytes{1, 2, 20, 80, 80}));
  CHECK(rig.platform.prefs[LevoitDevice::PREF_NIGHTLIGHT_HIGH] == 80);
  // An MCU with 20 % for both: the high step starts at 100 % and is sent
  Rig equal("NEOCLASSIC650S");
  equal.device.begin();
  equal.feed(neo(0x22, 1, 0x30, 0x55, "22 09 00 00 14 00 15 7C 01 14 14"), 1000);
  CHECK(equal.host.numbers[NumberType::NIGHTLIGHT_LOW] == 20 && equal.host.numbers[NumberType::NIGHTLIGHT_HIGH] == 100);
  CHECK(equal.platform.prefs[LevoitDevice::PREF_NIGHTLIGHT_HIGH] == 100);
  CHECK(values(*equal.platform.last_with(0x0B, 0x55)) == (Bytes{0, 1, 20, 100, 20}));
  // After a restart the saved steps win over what the MCU has
  Rig again("NEOCLASSIC650S");
  again.platform.prefs = rig.platform.prefs;
  again.device.begin();
  again.feed(neo(0x22, 1, 0x30, 0x55, "22 09 00 00 64 00 0F A0 01 64 64"), 1000);
  CHECK(again.host.numbers[NumberType::NIGHTLIGHT_LOW] == 20 && again.host.numbers[NumberType::NIGHTLIGHT_HIGH] == 80);
  CHECK(values(*again.platform.last_with(0x0B, 0x55)) == (Bytes{0, 1, 20, 80, 20}));
  // but a light that is on keeps its brightness over the restart, until it goes off
  Rig lit("NEOCLASSIC650S");
  lit.platform.prefs = rig.platform.prefs;
  lit.device.begin();
  lit.feed(neo(0x22, 1, 0x30, 0x55, "22 09 01 00 3C 00 0F A0 01 3C 50"), 1000);
  CHECK(lit.host.white_brightness == 60 && lit.platform.last_with(0x0B, 0x55) == nullptr);
  lit.feed(neo(0x22, 2, 0x30, 0x55, "22 09 00 00 3C 00 0F A0 01 3C 50"), 2000);
  CHECK(values(*lit.platform.last_with(0x0B, 0x55)) == (Bytes{0, 1, 20, 80, 20}));
}

static void test_neoclassic650s_timer() {
  Rig rig("NEOCLASSIC650S");
  auto &tx = rig.platform.tx;
  rig.platform.network = NetworkState::CONNECTING;
  rig.feed(hex(NEO_STATUS_AUTO), 1000);
  messageUpCounter = 0x42;
  rig.platform.now = 1000;
  rig.device.on_number_command(NumberType::TIMER, 60);
  CHECK(tx.back() == hex("A5 22 42 0A 00 5E 02 19 50 00 01 04 10 0E 00 00"));
  neo_ack(rig, 1001);
  // Replacing it: 0 first, then the new one
  rig.device.on_number_command(NumberType::TIMER, 30);
  CHECK(tx.back()[7] == 0x19 && tx.back()[12] == 0x00 && tx.back()[13] == 0x00);
  neo_ack(rig, 1002);
  CHECK(tx.back()[12] == 0x08 && tx.back()[13] == 0x07);  // 1800
  neo_ack(rig, 1003);
  // Counts down here, sends nothing meanwhile, then power off and 0
  auto timers = [&] { size_t n = 0; for (auto &f : tx) n += f[7] == 0x19 && f[1] == 0x22; return n; };
  const size_t sent = timers();
  auto run = [&](uint32_t t) {
    rig.platform.now = t;
    rig.device.tick(t);
    for (int i = 0; i < 6; i++)
      neo_ack(rig, t);
  };
  for (uint32_t t = 62000; t < 1800000; t += 60000)
    run(t);
  CHECK(timers() == sent);
  CHECK(rig.platform.last_with(0x00, 0x50) == nullptr);
  CHECK(rig.host.sensors[SensorType::TIMER_CURRENT] == 1);
  run(1802000);
  CHECK(rig.platform.last_with(0x00, 0x50) != nullptr && rig.platform.last_with(0x00, 0x50)->back() == 0);
  CHECK(timers() == sent + 1);
  CHECK(rig.host.numbers[NumberType::TIMER] == 0);
  // Set by the MCU: taken over, not sent back. 0 clears it.
  const size_t now_sent = timers();
  rig.feed(neo(0x22, 30, 0x1B, 0x50, "01 04 10 0E 00 00 02 04 10 0E 00 00"), 1900000);
  CHECK(rig.host.numbers[NumberType::TIMER] == 60);
  rig.feed(neo(0x22, 31, 0x1B, 0x50, "01 04 00 00 00 00 02 04 00 00 00 00"), 1900500);
  CHECK(rig.host.numbers[NumberType::TIMER] == 0);
  CHECK(timers() == now_sent);
}

// Vital 200S custom sleep mode: each change in the VeSync app, made through our
// entities, gives the stock ESP's bulk write byte for byte. Frames from
// devices/levoit-vital200s/uart/listener/cmd_from_app_2.txt.
static Bytes vital200s_frame(const char *time) {
  std::ifstream input("devices/levoit-vital200s/uart/listener/cmd_from_app_2.txt");
  std::string line;
  while (std::getline(input, line)) {
    std::istringstream row(line);
    std::string stamp, direction;
    if (!(row >> stamp >> direction) || stamp != time)
      continue;
    std::string rest;
    std::getline(row, rest);
    return hex(rest.c_str());
  }
  std::fprintf(stderr, "frame %s not found\n", time);
  failures++;
  return {};
}

static void test_vital200s_custom_sleep() {
  using Act = std::function<void(LevoitDevice &)>;
  const auto select = [](SelectType t, uint32_t v) { return [t, v](LevoitDevice &d) { d.on_select_command(t, v); }; };
  const struct {
    const char *status;   // the MCU's state before the change
    Act act;
    const char *command;  // what the stock ESP sent for it
  } rows[] = {
      // White noise 44 min, speed 2: two entities here, one write in the app
      {"97.6346", [](LevoitDevice &d) {
         d.on_number_command(NumberType::WHITE_NOISE_MIN, 44);
         d.on_select_command(SelectType::WHITE_NOISE_FAN_SPEED, 2);
       }, "102.1319"},
      {"107.6054", [](LevoitDevice &d) { d.on_number_command(NumberType::SLEEP_MODE_MIN, 481); }, "110.0189"},
      {"541.3895", select(SelectType::QUICK_CLEAN_FAN_SPEED, 0), "543.6096"},
      {"546.3751", select(SelectType::WHITE_NOISE_FAN_SPEED, 0), "547.9830"},
      {"551.3611", select(SelectType::SLEEP_FAN_SPEED, 0), "553.7208"},
      {"566.3185", select(SelectType::SLEEP_FAN_SPEED, 1), "569.8928"},
      {"576.2898", select(SelectType::DAYTIME_WORK_MODE, 5), "578.7045"},
      {"581.2753", select(SelectType::DAYTIME_WORK_MODE, 4), "584.1344"},
  };
  for (const auto &row : rows) {
    Rig rig("VITAL200S");
    rig.feed(vital200s_frame(row.status), 1000);
    const Bytes want = vital200s_frame(row.command);
    rig.platform.tx.clear();
    row.act(rig.device);
    const Bytes *got = rig.platform.last_with(0x02, 0x55);
    CHECK(got != nullptr && got->size() == want.size());
    if (got == nullptr || got->size() != want.size())
      continue;
    // All but the sequence number and the checksum over it
    const bool same = std::equal(got->begin() + 6, got->end(), want.begin() + 6);
    if (!same)
      std::fprintf(stderr, "  command %s differs\n", row.command);
    CHECK(same);
  }

  // What the MCU reports: white noise 44 min at speed 2, sleep Auto, daytime Auto
  Rig rig("VITAL200S");
  rig.feed(vital200s_frame("541.3895"), 1000);
  CHECK(rig.host.switches[SwitchType::WHITE_NOISE]);
  CHECK(rig.host.numbers[NumberType::WHITE_NOISE_MIN] == 44);
  CHECK(rig.host.selects[SelectType::WHITE_NOISE_FAN_SPEED] == 2);
  CHECK(rig.host.selects[SelectType::QUICK_CLEAN_FAN_SPEED] == 4);
  CHECK(rig.host.selects[SelectType::SLEEP_FAN_SPEED] == 5);
  CHECK(rig.host.selects[SelectType::DAYTIME_WORK_MODE] == 0);
  rig.feed(vital200s_frame("581.2753"), 2000);
  CHECK(rig.host.selects[SelectType::WHITE_NOISE_FAN_SPEED] == 0);
  CHECK(rig.host.selects[SelectType::QUICK_CLEAN_FAN_SPEED] == 0);
  CHECK(rig.host.selects[SelectType::SLEEP_FAN_SPEED] == 1);
  CHECK(rig.host.selects[SelectType::DAYTIME_WORK_MODE] == 5);
  rig.feed(vital200s_frame("586.2600"), 3000);
  CHECK(rig.host.selects[SelectType::DAYTIME_WORK_MODE] == 4);

  // White noise off: byte 08 alone changes, not the Sprout's 02 07 55
  rig.platform.tx.clear();
  rig.device.on_switch_command(SwitchType::WHITE_NOISE, false);
  const Bytes *off = rig.platform.last_with(0x02, 0x55);
  CHECK(off != nullptr);
  CHECK(rig.platform.last_with(0x07, 0x55) == nullptr);
  if (off != nullptr) {
    const Bytes tlv = hex("08 01 00");
    CHECK(std::search(off->begin() + 10, off->end(), tlv.begin(), tlv.end()) != off->end());
  }

  // A config with the earlier entities still works: the new slots do not
  // override what the old number and mode select ask for
  rig.platform.tx.clear();
  rig.device.on_number_command(NumberType::QUICK_CLEAN_FAN_LEVEL, 3);
  const Bytes *old_entity = rig.platform.last_with(0x02, 0x55);
  CHECK(old_entity != nullptr);
  if (old_entity != nullptr) {
    const Bytes tlv = hex("07 01 03");
    CHECK(std::search(old_entity->begin() + 10, old_entity->end(), tlv.begin(), tlv.end()) != old_entity->end());
  }
}

int main() {
  test_superior_capture();
  test_superior_dry_controls_capture();
  test_superior_power_and_commands();
  test_superior_humidity_selects_timer();
  test_superior_mcu_filter();
  test_superior_timer_expiry();
  test_superior_sheet_status();
  test_superior_sheet_commands();
  test_superior_mcu_2_0_11_capture();
  test_core300s_capture();
  test_command();
  test_dedup();
  test_refused_command();
  test_core200s_query_reply();
  test_vital_display_and_pm25();
  test_vital_air_quality_percent();
  test_mcu_timer_end();
  test_filter_stock_calc();
  test_capabilities();
  test_set_filter_percent();
  test_begin_and_tracking();
  test_filter_accounting();
  test_wifi_led();
  test_filter_led();
  test_acks();
  test_version_guard();
  test_parser();
  test_lv600s_captures();
  test_lv600s_status_guard();
  test_lv600s_shared_commands();
  test_lv600s_deferred_fan_cancelled();
  test_oasismist_status();
  test_oasismist_commands();
  test_oasismist_timer();
  test_classic300s_status();
  test_classic300s_commands();
  test_classic300s_timer();
  test_neoclassic650s_commands();
  test_neoclassic650s_status();
  test_neoclassic650s_capture();
  test_neoclassic650s_queue();
  test_neoclassic650s_control();
  test_neoclassic650s_scenes();
  test_neoclassic650s_protections();
  test_neoclassic650s_light_steps();
  test_neoclassic650s_timer();
  test_vital200s_custom_sleep();
  test_vitalpetpro_status();
  test_vitalpetpro_commands();
  test_vitalpetpro_filter();
  test_vital200s_panel_filter_reset();
  test_vitalpetpro_timer();
  test_vitalpetpro_auto_clean();
  if (failures == 0)
    std::printf("levoit device core: all checks passed\n");
  return failures == 0 ? 0 : 1;
}
