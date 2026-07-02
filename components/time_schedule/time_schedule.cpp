#include "time_schedule.h"

#include "esphome/core/log.h"
#include "esphome/components/json/json_util.h"

#include <cstdio>

namespace esphome {
namespace time_schedule {

static const char *const TAG = "time_schedule";
static const char *const DAY_KEYS[7] = {"mon", "tue", "wed", "thu", "fri", "sat", "sun"};

static bool parse_hhmm(const char *s, uint16_t *out) {
  if (s == nullptr)
    return false;
  int h = -1, m = -1;
  if (sscanf(s, "%d:%d", &h, &m) != 2)
    return false;
  if (h < 0 || h > 24 || m < 0 || m > 59)
    return false;
  *out = static_cast<uint16_t>(h * 60 + m);
  return true;
}

void TimeScheduleBinarySensor::setup() {
  // Dokud nedorazí rozvrh, publikujeme výchozí stav, ať entita není "unknown".
  this->last_state_ = this->default_state_;
  this->publish_state(this->default_state_);
}

void TimeScheduleBinarySensor::set_schedule(const std::string &json_data) {
  std::array<std::vector<Interval>, 7> new_days;

  bool ok = json::parse_json(json_data, [&new_days](JsonObject root) -> bool {
    for (uint8_t d = 0; d < 7; d++) {
      JsonVariant day_var = root[DAY_KEYS[d]];
      if (day_var.isNull() || !day_var.is<JsonArray>())
        continue;
      for (JsonVariant item : day_var.as<JsonArray>()) {
        if (!item.is<JsonArray>())
          continue;
        JsonArray iv = item.as<JsonArray>();
        if (iv.size() < 2)
          continue;
        // Třetí prvek je enable intervalu – zakázané intervaly rovnou přeskočíme
        if (iv.size() >= 3 && iv[2].as<int>() == 0)
          continue;
        Interval intr{};
        if (!parse_hhmm(iv[0].as<const char *>(), &intr.start))
          continue;
        if (!parse_hhmm(iv[1].as<const char *>(), &intr.end))
          continue;
        new_days[d].push_back(intr);
      }
    }
    return true;
  });

  if (!ok) {
    ESP_LOGW(TAG, "Neplatný JSON rozvrhu, ponechávám předchozí: %s", json_data.c_str());
    return;
  }

  this->days_ = std::move(new_days);
  this->has_schedule_ = true;

  size_t total = 0;
  for (const auto &day : this->days_)
    total += day.size();
  ESP_LOGI(TAG, "Rozvrh aktualizován, %u intervalů celkem", (unsigned) total);

  this->update();  // okamžité přehodnocení, nečekáme na další tick
}

bool TimeScheduleBinarySensor::evaluate_(uint8_t day_mon0, uint16_t minutes) const {
  // 1) Intervaly dnešního dne
  for (const auto &iv : this->days_[day_mon0]) {
    if (iv.start <= iv.end) {
      if (minutes >= iv.start && minutes < iv.end)
        return true;
    } else {
      // Přes půlnoc – večerní část (např. sobota 22:00 -> ...)
      if (minutes >= iv.start)
        return true;
    }
  }
  // 2) Intervaly včerejšího dne přesahující půlnoc – ranní část (např. ... -> neděle 06:00)
  uint8_t prev = (day_mon0 + 6) % 7;
  for (const auto &iv : this->days_[prev]) {
    if (iv.start > iv.end && minutes < iv.end)
      return true;
  }
  return this->default_state_;
}

void TimeScheduleBinarySensor::update() {
  if (!this->has_schedule_ || this->rtc_ == nullptr)
    return;

  ESPTime now = this->rtc_->now();
  if (!now.is_valid()) {
    ESP_LOGD(TAG, "Čas ještě není synchronizovaný, rozvrh nevyhodnocuji");
    return;
  }

  // ESPTime: day_of_week 1 = neděle ... 7 = sobota -> převod na 0 = pondělí
  uint8_t day_mon0 = (now.day_of_week + 5) % 7;
  uint16_t minutes = static_cast<uint16_t>(now.hour * 60 + now.minute);

  bool state = this->evaluate_(day_mon0, minutes);

  if (!this->last_state_.has_value() || *this->last_state_ != state) {
    this->last_state_ = state;
    ESP_LOGD(TAG, "Stav rozvrhu -> %s (%s %02u:%02u)", ONOFF(state), DAY_KEYS[day_mon0], now.hour, now.minute);
    this->publish_state(state);
  }
}

void TimeScheduleBinarySensor::dump_config() {
  LOG_BINARY_SENSOR("", "Time Schedule Binary Sensor", this);
  ESP_LOGCONFIG(TAG, "  Výchozí stav: %s", ONOFF(this->default_state_));
  ESP_LOGCONFIG(TAG, "  Rozvrh načten: %s", YESNO(this->has_schedule_));
  LOG_UPDATE_INTERVAL(this);
}

}  // namespace time_schedule
}  // namespace esphome
