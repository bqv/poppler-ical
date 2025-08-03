#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>

#include "calendar.hh"

uint64_t fnv1a_64(const std::string& text) {
  const uint64_t fnv_prime = 0x100000001b3;       // 1099511628211
  uint64_t hash = 0xcbf29ce484222325;             // 14695981039346656037

  for (char c : text) {
    hash ^= static_cast<uint8_t>(c);
    hash *= fnv_prime;
  }
  return hash;
}

uint32_t fnv1a_32(const std::string& text) {
  const uint32_t fnv_prime = 0x01000193; //   16777619
  uint32_t hash = 0x811C9DC5;            // 2166136261

  for (char c : text) {
    hash ^= static_cast<uint8_t>(c);
    hash *= fnv_prime;
  }
  return hash;
}

std::string uid_from_event(const std::string& spec,
    const std::string& dtstart,
    const std::string& dtend) {
  std::string stable_data = dtstart + "|" + dtend + "|" + spec;
  uint64_t hash = fnv1a_64(stable_data);

  std::ostringstream oss;
  oss << std::hex << std::setw(16) << std::setfill('0') << hash;
  return oss.str() + "@jwork.ucode.ltd";
}

vcalendar::vcalendar()
  : vcal(icalcomponent_vanew(
      ICAL_VCALENDAR_COMPONENT,
      icalproperty_new_version("2.0"),
      icalproperty_new_prodid("-//uCode Ltd.//JWork//EN"),
      nullptr)) {
}

void vcalendar::event(const workday& day) {
  if (day.shifts.size() == 0) return;

  std::string start = std::format("{:%Y%m%dT%H%M%S}", day.earliest().value());
  std::string end = std::format("{:%Y%m%dT%H%M%S}", day.latest().value());
  icalcomponent_ptr event(
    icalcomponent_vanew(
      ICAL_VEVENT_COMPONENT,
      icalproperty_new_dtstart(icaltime_from_string(start.data())),
      icalproperty_new_dtend(icaltime_from_string(end.data())),
      icalproperty_new_summary("JW"),
      icalproperty_new_uid(uid_from_event(
        day.shifts[0].spec, start, end).data()),
      nullptr));

  icalcomponent_add_component(get(), event.get());
}

void vcalendar::print() const {
  char* ical_str = icalcomponent_as_ical_string(vcal.get());
  std::cout << ical_str << std::endl;
  free(ical_str);
}

void vcalendar::save(const std::string& filename) const {
  char* ical_str = icalcomponent_as_ical_string(vcal.get());
  std::ofstream file(filename);
  file << ical_str;
  free(ical_str);
}

vcalendar gen_vcalendar(const schedule& schedule) {
  vcalendar vcal;

  for (const auto& [date, day] : schedule.days) {
    vcal.event(day);
  }

  vcal.print();

  return vcal;
}
