#include "shapes/svg_helpers.hpp"
#include <cmath>
#include <locale>
#include <sstream>

namespace {
    const char *const kSpace = " \t\r\n";

    bool isSpace(char ch) { return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'; }
    bool isDigit(char ch) { return ch >= '0' && ch <= '9'; }

    std::string trim(const std::string &text) {
        const size_t begin = text.find_first_not_of(kSpace);
        if (begin == std::string::npos) return "";
        return text.substr(begin, text.find_last_not_of(kSpace) - begin + 1);
    }

    // Reads one number at `pos` and advances past it. The extent is scanned by hand
    // and converted with the classic locale: std::stod throws on bad input and
    // expects a decimal comma under some system locales.
    bool scanNumber(const std::string &text, size_t &pos, double &value) {
        const auto skipDigits = [&text](size_t i) {
            while (i < text.size() && isDigit(text[i])) ++i;
            return i;
        };
        size_t end = pos;
        if (end < text.size() && (text[end] == '+' || text[end] == '-')) ++end;
        const size_t int_start = end;
        end = skipDigits(end);
        size_t digits = end - int_start;
        if (end < text.size() && text[end] == '.') {
            const size_t fraction_start = end + 1;
            end = skipDigits(fraction_start);
            digits += end - fraction_start;
        }
        if (digits == 0) return false;
        if (end < text.size() && (text[end] == 'e' || text[end] == 'E')) {
            size_t exponent = end + 1;
            if (exponent < text.size() && (text[exponent] == '+' || text[exponent] == '-')) ++exponent;
            const size_t exponent_end = skipDigits(exponent);
            if (exponent_end > exponent) end = exponent_end;
        }
        std::istringstream stream(text.substr(pos, end - pos));
        stream.imbue(std::locale::classic());
        if (!(stream >> value)) return false;
        pos = end;
        return true;
    }

    std::string encodeUtf8(unsigned long code) {
        std::string out;
        if (code < 0x80) {
            out += static_cast<char>(code);
        } else if (code < 0x800) {
            out += static_cast<char>(0xC0 | (code >> 6));
            out += static_cast<char>(0x80 | (code & 0x3F));
        } else if (code < 0x10000) {
            out += static_cast<char>(0xE0 | (code >> 12));
            out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (code & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (code >> 18));
            out += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (code & 0x3F));
        }
        return out;
    }

    // Returns "" for anything that is not a known entity.
    std::string decodeEntity(const std::string &name) {
        if (name == "amp") return "&";
        if (name == "lt") return "<";
        if (name == "gt") return ">";
        if (name == "quot") return "\"";
        if (name == "apos") return "'";
        if (name.size() < 2 || name[0] != '#') return "";

        const bool hex = name[1] == 'x';
        const std::string digits = name.substr(hex ? 2 : 1);
        const char *allowed = hex ? "0123456789abcdefABCDEF" : "0123456789";
        if (digits.empty() || digits.size() > 7 || digits.find_first_not_of(allowed) != std::string::npos) return "";
        const unsigned long code = std::stoul(digits, nullptr, hex ? 16 : 10);
        if (code == 0 || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF)) return "";
        return encodeUtf8(code);
    }
}

SvgHelpers::Attributes::Attributes(const std::string &start_tag) {
    const std::string separators = std::string(kSpace) + "/>";
    size_t pos = start_tag.find_first_of(separators);  // After the name of the tag
    while ((pos = start_tag.find_first_not_of(separators, pos)) != std::string::npos) {
        const size_t name_end = start_tag.find_first_of("=" + separators, pos);
        const std::string name = start_tag.substr(pos, name_end - pos);
        pos = start_tag.find_first_not_of(kSpace, name_end);
        if (pos == std::string::npos) break;
        if (start_tag[pos] != '=') continue;  // Has no value
        pos = start_tag.find_first_not_of(kSpace, pos + 1);
        if (pos == std::string::npos) break;
        const char quote = start_tag[pos];
        if (quote != '"' && quote != '\'') continue;
        const size_t end = start_tag.find(quote, pos + 1);
        if (end == std::string::npos) break;
        values_.emplace(name, unescapeXml(start_tag.substr(pos + 1, end - pos - 1)));
        pos = end + 1;
    }

    std::istringstream declarations(get("style"));
    std::string declaration;
    while (std::getline(declarations, declaration, ';')) {
        const size_t colon = declaration.find(':');
        if (colon != std::string::npos) style_[trim(declaration.substr(0, colon))] = trim(declaration.substr(colon + 1));
    }
}

std::string SvgHelpers::Attributes::find(const Map &map, const std::string &name) {
    const auto it = map.find(name);
    return it == map.end() ? "" : it->second;
}

std::string SvgHelpers::Attributes::style(const std::string &name) const {
    const std::string value = find(style_, name);
    return value.empty() ? trim(get(name)) : value;
}

double SvgHelpers::parseLength(const std::string &value, double percent_base, double fallback) {
    size_t pos = value.find_first_not_of(kSpace);
    double number = 0.0;
    if (pos == std::string::npos || !scanNumber(value, pos, number)) return fallback;
    return value.compare(pos, 1, "%") == 0 ? number / 100.0 * percent_base : number;
}

SvgHelpers::Point SvgHelpers::rotated(const Point &point, double degrees, const Point &center) {
    const double angle = degrees * std::acos(-1.0) / 180.0;
    const double dx = point.x - center.x;
    const double dy = point.y - center.y;
    return {center.x + dx * std::cos(angle) - dy * std::sin(angle), center.y + dx * std::sin(angle) + dy * std::cos(angle)};
}

bool SvgHelpers::parseRotation(const std::string &transform, double &degrees, Point &center) {
    const std::string text = trim(transform);
    const size_t open = text.find('(');
    if (open == std::string::npos || trim(text.substr(0, open)) != "rotate" || text.back() != ')') return false;
    const std::string values = text.substr(open + 1, text.size() - open - 2);
    // Not a unit, or the end of this transform and the start of another one.
    if (values.find_first_not_of("0123456789+-.eE, \t\r\n") != std::string::npos) return false;
    const std::vector<double> numbers = parseNumberList(values);
    if (numbers.size() != 1 && numbers.size() != 3) return false;
    degrees = numbers[0];
    center = numbers.size() == 3 ? Point{numbers[1], numbers[2]} : Point{0.0, 0.0};
    return true;
}

std::vector<double> SvgHelpers::parseNumberList(const std::string &value) {
    std::vector<double> numbers;
    size_t pos = 0;
    double number = 0.0;
    while ((pos = value.find_first_not_of(", \t\r\n", pos)) != std::string::npos && scanNumber(value, pos, number)) {
        numbers.push_back(number);
    }
    return numbers;
}

std::vector<SvgHelpers::Point> SvgHelpers::parsePoints(const std::string &points) {
    const std::vector<double> numbers = parseNumberList(points);
    std::vector<Point> result;
    for (size_t i = 0; i + 1 < numbers.size(); i += 2) result.push_back({numbers[i], numbers[i + 1]});
    return result;
}

std::string SvgHelpers::escapeXml(const std::string &text) {
    std::string out;
    out.reserve(text.size());
    for (const char ch : text) {
        switch (ch) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            default: out += ch;
        }
    }
    return out;
}

std::string SvgHelpers::unescapeXml(const std::string &text) {
    std::string out;
    out.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '&') {
            const size_t end = text.find(';', i);
            const std::string decoded = end == std::string::npos ? "" : decodeEntity(text.substr(i + 1, end - i - 1));
            if (!decoded.empty()) {
                out += decoded;
                i = end;
                continue;
            }
        }
        out += text[i];
    }
    return out;
}

std::string SvgHelpers::collapseWhitespace(const std::string &text) {
    std::string out;
    for (const char ch : text) {
        if (!isSpace(ch)) out += ch;
        else if (!out.empty() && out.back() != ' ') out += ' ';
    }
    if (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}
