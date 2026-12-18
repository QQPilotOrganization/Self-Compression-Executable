#include <string>
#include <string_view>
#include <vector>
#include <sstream>
#include <utility>
#include "parse.h"

// 去除首尾空白（宽字符版）
static std::wstring trim(std::wstring_view sv) {
    const wchar_t* ws = L" \t\r\n";
    size_t b = sv.find_first_not_of(ws);
    if (b == std::wstring_view::npos) return {};
    size_t e = sv.find_last_not_of(ws);
    return std::wstring(sv.substr(b, e - b + 1));
}
std::wstring getFirstLineW(const std::wstring& s) {
    // 找到第一个 \n 或 \r
    size_t pos = s.find_first_of(L"\r\n");
    if (pos == std::wstring::npos) {
        return s;                       // 只有一行
    }
    return s.substr(0, pos);
}

// 返回 vector<pair<key, value>>，键值均为 std::wstring
std::vector<std::pair<std::wstring, std::wstring>>
parseMappingW(const std::wstring& text, wchar_t delim)
{
    std::vector<std::pair<std::wstring, std::wstring>> result;
    std::wistringstream iss(text);
    std::wstring line;

    while (std::getline(iss, line)) {
        // 去掉行尾残留的 \r（CRLF）
        if (!line.empty() && line.back() == L'\r') line.pop_back();

        std::wstring trimmed = trim(line);
        if (trimmed.empty()) continue;

        auto pos = trimmed.find(delim);
        if (pos == std::wstring::npos) {
            //result.emplace_back(trimmed, L"");
        }
        else {
            std::wstring key = trim(std::wstring_view(trimmed).substr(0, pos));
            std::wstring value = trim(std::wstring_view(trimmed).substr(pos + 1));
            result.emplace_back(std::move(key), std::move(value));
        }
    }
    return result;
}