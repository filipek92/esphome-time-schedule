#pragma once

#include "esphome/core/component.h"
#include "esphome/core/optional.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/time/real_time_clock.h"

#include <array>
#include <string>
#include <vector>

namespace esphome {
namespace time_schedule {

struct Interval {
  uint16_t start;  // minuty od půlnoci
  uint16_t end;    // minuty od půlnoci; end < start = přes půlnoc
};

class TimeScheduleBinarySensor : public binary_sensor::BinarySensor, public PollingComponent {
 public:
  void set_time(time::RealTimeClock *rtc) { this->rtc_ = rtc; }
  void set_default_state(bool state) { this->default_state_ = state; }

  /// Přijme JSON ve tvaru {"mon":[["11:30","14:00",1]], ...} a nahradí aktuální rozvrh.
  void set_schedule(const std::string &json_data);

  void setup() override;
  void update() override;
  void dump_config() override;

 protected:
  bool evaluate_(uint8_t day_mon0, uint16_t minutes) const;

  time::RealTimeClock *rtc_{nullptr};
  bool default_state_{false};
  bool has_schedule_{false};
  optional<bool> last_state_{};
  std::array<std::vector<Interval>, 7> days_;  // 0 = pondělí ... 6 = neděle
};

}  // namespace time_schedule
}  // namespace esphome
