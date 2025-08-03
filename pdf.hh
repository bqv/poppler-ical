#pragma once

#include <string>
#include <vector>
#include <regex>

class header {
public:
  header(const std::string& text, int left, int right) : text(text), left(left), right(right) {}
  std::string text;
  float left, right;
};

class table {
public:
  std::vector<std::string> headers;
  std::vector<std::vector<std::vector<std::string>>> rows;
  std::vector<std::vector<std::string>> metadata;

  std::vector<std::string> find_metadata(const std::string& key) const;
  std::vector<std::string> match_metadata(const std::regex& re) const;
};

extern table parse_pdf(const std::string& file_path);
