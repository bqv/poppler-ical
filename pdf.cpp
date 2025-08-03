#include <iostream>
#include <algorithm>
#include <regex>

#include <poppler-document.h>
#include <poppler-page.h>

#include <unicode/unistr.h>
#include <unicode/normalizer2.h>

#include "pdf.hh"

std::string utf8_text(const poppler::ustring& text) {
  auto bytes = text.to_utf8();
  return std::string(bytes.begin(), bytes.end());
}

std::size_t ustring_content_size(const poppler::ustring& text)
{
  std::string s = utf8_text(text);
  return std::count_if(s.begin(), s.end(),
    [] (unsigned char ch) {
      return !std::iscntrl(ch);
    });
}

std::string lowercase(const std::string& text) {
  std::string result = text;
  std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return std::tolower(c); });
  return result;
}

bool match_header_row(const std::string& text) {
  std::string comparand = lowercase(text);
  return comparand == "päivä" || comparand == "työvuoro"
    || comparand == "suunnitelma" || comparand == "toteutunut"
    || comparand == "tunnit" || comparand == "erotus";
}

table parse_pdf(poppler::document& pdf) {
  poppler::rectf header_rect(0, 0, 0, 0);
  std::vector<header> headers;
  table data;

  std::cout << "Pages: " << pdf.pages() << std::endl;
  for (int i = 0; i < pdf.pages(); i++) {
    poppler::page* page = pdf.create_page(i);
    auto text_boxes = page->text_list();
    //std::cout << "Page " << i << ": " << text_boxes.size() << " text boxes" << std::endl;
    std::sort(text_boxes.begin(), text_boxes.end(), [](poppler::text_box& a, poppler::text_box& b) {
      int ax = (int)a.bbox().x();
      int ay = (int)a.bbox().y();
      int bx = (int)b.bbox().x();
      int by = (int)b.bbox().y();
      return ay < by || (ay == by && ax < bx);
    });

    std::map<int, std::vector<poppler::text_box*>> lines;
    for (auto& text_box : text_boxes) {
      int row = (int)text_box.bbox().y();
      lines[row].push_back(&text_box);
    }

    if (headers.size() == 0) {
      for (auto& line : lines) {
        for (auto& text_box : line.second) {
          auto text = utf8_text(text_box->text());
          if (match_header_row(text)) {
            // Naive rect
            header_rect.set_left(line.second[0]->bbox().x());
            header_rect.set_top(text_box->bbox().y());
            header_rect.set_right(line.second[line.second.size() - 1]->bbox().right());
            header_rect.set_bottom(text_box->bbox().bottom());

            // Greedy upwards walk
            for (int h = header_rect.height(); ustring_content_size(page->text(poppler::rectf(header_rect.x(), header_rect.y() - h, header_rect.width(), h))) != 0;) {
              header_rect.set_top(header_rect.top() - h);
            };
            //std::cout << page->text(header_rect).to_latin1() << std::endl;

            // Float fuzz?
            header_rect.set_left(header_rect.left() - 2);
            header_rect.set_top(header_rect.top() - 2);
            header_rect.set_right(header_rect.right() + 2);
            header_rect.set_bottom(header_rect.bottom() + 2);

            break;
          }
        }
        if (header_rect.y() != 0) break;
      }

      std::string header_text = utf8_text(page->text(header_rect));
      std::vector<poppler::text_box*> header_boxes;
      for (auto& text_box : text_boxes) {
        if (text_box.bbox().bottom() > header_rect.bottom()) continue;
        if (text_box.bbox().left() < header_rect.left()) continue;
        if (text_box.bbox().right() > header_rect.right()) continue;
        if (text_box.bbox().top() < header_rect.top()) continue;
        header_boxes.push_back(&text_box);
      }

      float header_last_y = 0;
      for (auto& text_box : header_boxes) {
        if (text_box->bbox().y() < header_last_y) continue;
        header_last_y = text_box->bbox().y();
      }

      std::vector<float> header_cols;
      for (auto& text_box : header_boxes) {
        if ((int)text_box->bbox().y() != (int)header_last_y) continue;
        if (!std::isupper(text_box->text().to_utf8()[0])) continue;
        header_cols.push_back(text_box->bbox().x());
      }

      for (int i = 0; i < header_cols.size(); i++) {
        float left = header_cols[i];
        float right = i == header_cols.size() - 1 ? header_rect.right() : header_cols[i + 1];
        std::string content = utf8_text(page->text(poppler::rectf(left, header_rect.top(), right - left, header_rect.height())));
        content.erase(std::remove(content.begin(), content.end(), '\r'), content.end());
        for (char& c : content) if (c == '\n') c = ' ';
        content.erase(content.begin(), std::find_if(content.begin(), content.end(),
          [](unsigned char ch) { return !std::isspace(ch); }));
        content.erase(std::find_if(content.rbegin(), content.rend(),
          [](unsigned char ch) { return !std::isspace(ch); }).base(), content.end());
        headers.emplace_back(content, left, right);
      }
    }

    for (auto& line : lines) {
      std::regex date("\\d{1,2}\\.\\d{1,2}");
      bool match = false;
      for (auto& text_box : line.second) {
        if (std::regex_match(text_box->text().to_latin1(), date)) {
          match = true;
        }
      }
      if (match) {
        auto row_boxes = line.second;
        std::vector<std::vector<std::string>> row;
        for (auto& column : headers) {
          std::vector<std::string> cell;
          while (row_boxes.size() > 0 && row_boxes[0]->bbox().left() < column.left) row_boxes.erase(row_boxes.begin());
          while (row_boxes.size() > 0 && row_boxes[0]->bbox().right() < column.right) {
            cell.push_back(utf8_text(row_boxes[0]->text()));
            row_boxes.erase(row_boxes.begin());
          }
          row.push_back(cell);
          for (auto& celltext : cell) std::cout << celltext << std::endl;
        }
        data.rows.push_back(row);
        std::cout << std::endl;
      } else if (line.second[0]->bbox().y() > header_rect.top() && line.second[0]->bbox().y() < header_rect.bottom()) {
        continue;
      } else {
        std::vector<std::string> row;
        for (auto& text_box : line.second) {
          row.push_back(utf8_text(text_box->text()));
        }
        data.metadata.push_back(row);
      }
    }

    delete page;
  }

  for (auto& header : headers) {
    data.headers.push_back(header.text);
  }

  return data;
}

table parse_pdf(const std::string& file_path) {
  std::unique_ptr<poppler::document> pdf(poppler::document::load_from_file(file_path));
  if (pdf == nullptr) throw std::runtime_error("Failed to load PDF");
  return parse_pdf(*pdf);
}

UErrorCode uerror = U_ZERO_ERROR;
const icu::Normalizer2* normalizer = icu::Normalizer2::getNFCInstance(uerror);

std::string normalize(const std::string& text) {
  auto ustr = icu::UnicodeString::fromUTF8(lowercase(text));
  ustr = normalizer->normalize(ustr, uerror);
  std::string str;
  ustr.toUTF8String(str);
  return str;
}

std::vector<std::string> table::find_metadata(const std::string& key) const {
  for (auto& line : metadata) {
    auto initial = normalize(lowercase(line[0]));
    auto needle = normalize(lowercase(key));

    if (auto pos = initial.find(':'); pos != std::string::npos) initial.erase(pos);
    if (initial == needle) return line;
    /*else std::cerr << "failed to find '" << needle << "' in: '" << initial << "'" << std::endl;

    for (auto& segment : line) {
      std::cout << segment << ' ';
    }
    std::cout << std::endl;
    */
  }
  return {};
}

std::vector<std::string> table::match_metadata(const std::regex& re) const {
  for (auto& line : metadata) {
    std::string full_line;
    for (auto& segment : line) {
      if (full_line.size() != 0) full_line += ' ';
      full_line += segment;
    }

    std::smatch sm;
    if (std::regex_search(full_line, sm, re)) {
      std::vector<std::string> matches;
      for (int i = 0; i < sm.size(); i++) {
        matches.push_back(sm.str(i));
      }
      return matches;
    }
  }
  return {};
}
