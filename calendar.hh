#pragma once

#include <libical/ical.h>

#include "schedule.hh"

struct icalcomponent_deleter {
  void operator()(icalcomponent* comp) const {
    if (comp) icalcomponent_free(comp);
  }
};

using icalcomponent_ptr = std::unique_ptr<icalcomponent, icalcomponent_deleter>;

class vcalendar {
private:
  icalcomponent_ptr vcal;

  void event(const workday& day);

  friend vcalendar gen_vcalendar(const schedule& schedule);

public:
  vcalendar();

  inline icalcomponent* get() const { return vcal.get(); }
  void print() const;
  void save(const std::string& filename) const;
};

extern vcalendar gen_vcalendar(const schedule& schedule);
