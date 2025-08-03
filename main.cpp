#include <iostream>

#include "pdf.hh"
#include "schedule.hh"
#include "calendar.hh"

int main(int argc, char** argv) {
  if (argc < 2 || argc > 3) {
    std::cerr << "Usage: " << argv[0] << " <file.pdf> [output.ics]" << std::endl;
    return 1;
  }

  std::cout << "Reading: " << argv[1] << std::endl;
  auto data = parse_pdf(argv[1]);

  auto schedule = marshal_schedule(data);
  schedule.print();
  std::cout << std::endl;

  auto calendar = gen_vcalendar(schedule);
  if (argc > 2) {
    std::cout << "Writing: " << argv[2] << std::endl;
    calendar.save(argv[2]);
  }

  return 0;
}
