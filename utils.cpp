#include "utils.h"

#include <iterator>
#include <sstream>

#include "utfcpp/source/utf8.h"

std::string wideToUtf8(std::wstring_view s)
{
    std::string result;
    utf8::utf16to8(s.begin(), s.end(), std::back_inserter(result));
    return result;
}

std::wstring utf8ToWide(std::string_view s)
{
    std::wstring result;
    utf8::utf8to16(s.begin(), s.end(), std::back_inserter(result));
    return result;
}

std::string pathToUtf8(const std::filesystem::path& p)
{
    const std::u8string u8 = p.u8string();
    return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
}

std::string join(const std::vector<std::string>& src, const char* delim)
{
    if (src.empty())
    {
        return "";
    }
    std::ostringstream result;
    for (auto it = src.begin(); it < src.end() - 1; ++it)
    {
        result << *it;
        result << delim;
    }
    result << src.back();
    return result.str();
}

std::string shortenUtf8(const std::string& s, std::size_t maxChars)
{
    if (s.size() <= maxChars)
    {
        return s;
    }

    const std::string ellipsis = "...";
    try
    {
        // 用 checked 接口统计码点数
        const std::size_t len = static_cast<std::size_t>(utf8::distance(s.begin(), s.end()));
        if (len <= maxChars)
        {
            return s;
        }

        auto advanceBy = [&](std::size_t count) {
            auto it = s.begin();
            utf8::advance(it, static_cast<std::ptrdiff_t>(count), s.end());
            return it;
        };

        if (maxChars <= ellipsis.size())
        {
            return std::string(s.begin(), advanceBy(maxChars));
        }

        const std::size_t head = maxChars / 2;
        const std::size_t tail = maxChars - ellipsis.size() - head;
        return std::string(s.begin(), advanceBy(head)) + ellipsis + std::string(advanceBy(len - tail), s.end());
    }
    catch (...)
    {
        // 非法 UTF-8 时退化为按字节截断
        const std::size_t half = maxChars / 2;
        return s.substr(0, half) + ellipsis + s.substr(s.size() - half);
    }
}

std::string escapeBackslashes(const std::string& input)
{
    std::string result;
    result.reserve(input.size() * 2);
    for (char c : input)
    {
        if (c == '\\')
        {
            result += "\\\\";
        }
        else
        {
            result += c;
        }
    }
    return result;
}
