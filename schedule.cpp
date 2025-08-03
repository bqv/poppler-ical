#include <iostream>
#include <format>
#include <ranges>
#include <numeric>
#include <algorithm>

#include "pdf.hh"
#include "schedule.hh"

using namespace std::literals;

std::chrono::hh_mm_ss<std::chrono::minutes> shift::duration() const {
  auto duration = std::chrono::duration_cast<std::chrono::minutes>(end - start);
  return std::chrono::hh_mm_ss<std::chrono::minutes>(duration);
}

std::chrono::local_seconds parse_hh_mm(const std::string& date, std::chrono::year_month_day& ymd) {
  std::chrono::minutes time_of_day;
  std::istringstream in(date);
  std::chrono::from_stream(in, "%H:%M", time_of_day);

  if (in.fail()) throw std::runtime_error("Date format error: " + date);

  return std::chrono::local_days(ymd) + time_of_day;
}

std::chrono::month_day& parse_d_m(const std::string& date, std::chrono::month_day& result) {
  std::istringstream in(date);
  in >> std::chrono::parse("%d.%m.", result);

  if (!result.ok()) throw std::runtime_error("Date format error: " + date);

  return result;
}

std::chrono::year_month_day& parse_d_m_y(const std::string& date, std::chrono::year_month_day& result) {
  std::istringstream in(date);
  in >> std::chrono::parse("%d.%m.%Y", result);

  if (!result.ok()) throw std::runtime_error("Date format error: " + date);

  return result;
}

std::optional<std::chrono::local_seconds> workday::earliest() const {
  if (shifts.size() == 0) return std::nullopt;
  return std::ranges::min_element(this->shifts, {}, [](const shift& s) { return s.start.time_since_epoch(); })->start;
}

std::optional<std::chrono::local_seconds> workday::latest() const {
  if (shifts.size() == 0) return std::nullopt;
  return std::ranges::max_element(this->shifts, {}, [](const shift& s) { return s.end.time_since_epoch(); })->end;
}

schedule marshal_schedule(const table& data) {
  auto timeperiod_line = data.find_metadata("Aikaväli");
  std::string timeperiod[] = {timeperiod_line[1], timeperiod_line[3]};

  schedule result(timeperiod[0], timeperiod[1]);

  for (auto& row : data.rows) {
    std::chrono::year_month_day date;
    std::chrono::month_day unresolved_date;
    auto date_cell = row[0];
    parse_d_m(date_cell[0], unresolved_date);
    date = std::chrono::year_month_day(result.begin.year(), unresolved_date.month(), unresolved_date.day());
    if (date < result.begin) date += std::chrono::years(1);
    workday& day = result.days[date];
    day.date = std::chrono::local_days(date);

    if (row[1][0] == "VP" || row[1][0] == "Vapaapäivä") {
      day.rest_reason = {row[1][0]};
    } else {
      shift shift;
      for (auto& spec : row[1]) shift.spec += " " + spec;
      shift.spec = shift.spec.substr(1);
      shift.start = parse_hh_mm(row[2][0], date);
      shift.end = parse_hh_mm(row[2][2], date);
      day.shifts.push_back(shift);
    }
  }

  return result;
}

schedule::schedule(const std::string& begin_date, const std::string& end_date) {
  parse_d_m_y(begin_date, this->begin);
  parse_d_m_y(end_date, this->end);
}

void schedule::print() const {
  std::cout << "Schedule " << this->begin << " - " << this->end << ':' << std::endl;

  for (auto &[date, day] : this->days) {
    std::string weekday = std::format("{:%A}", std::chrono::sys_days{date});
    std::cout << std::format("  {:%d.%m.} (", date) << weekday << ' ' << day.date << "): ";
    if (day.shifts.size() != 0) {
      std::cout << day.earliest().value() << " to " << day.latest().value() << std::endl;
    } else {
      std::cout << std::endl;
    }
    for (auto& shift : day.shifts) {
      std::cout << "    [" << shift.start << "] - [" << shift.end << "] (" << shift.duration() << "): " << shift.spec << std::endl;
    }
    if (day.shifts.size() == 0) {
      std::cout << "    (no shifts: " << day.rest_reason.text << ")" << std::endl;
    } else {
      auto total = std::chrono::hh_mm_ss(
        std::chrono::seconds(
          std::accumulate(day.shifts.begin(), day.shifts.end(), 0,
            [](int sum, const shift& s) {
              return sum + s.duration()
                .to_duration() // seconds
                .count();
            })));
      std::cout << "    (Total: " << total << ")" << std::endl;
    }
  }
  if (this->days.size() == 0) {
    std::cout << "  (no days)" << std::endl;
  }
}
