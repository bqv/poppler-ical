#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <map>
#include <optional>

#include "pdf.hh"

class shift {
public:
  std::string spec;
  std::chrono::local_seconds start;
  std::chrono::local_seconds end;

  std::chrono::hh_mm_ss<std::chrono::minutes> duration() const;
};

struct rest {
  /* unit type */
  std::string text;
};

class workday {
public:
  std::chrono::local_days date;
  std::vector<shift> shifts;
  rest rest_reason;

  std::optional<std::chrono::local_seconds> earliest() const;
  std::optional<std::chrono::local_seconds> latest() const;
};

class schedule {
public:
  schedule(const std::string& begin, const std::string& end);
  std::chrono::year_month_day begin, end;
  std::map<std::chrono::year_month_day, workday> days;

  void print() const;
};

extern schedule marshal_schedule(const table& data);
