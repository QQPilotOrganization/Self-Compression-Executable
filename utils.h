#pragma once
#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

// 宽字符串 / UTF-8 互转（Windows 下 wchar_t 为 UTF-16）
std::string wideToUtf8(std::wstring_view s);
std::wstring utf8ToWide(std::string_view s);

// 路径转 UTF-8 字符串
std::string pathToUtf8(const std::filesystem::path& p);

// 用分隔符连接字符串
std::string join(const std::vector<std::string>& src, const char* delim = ",");

// 截断过长的 UTF-8 文本（按码点计数，保留首尾，中间以 "..." 代替）
std::string shortenUtf8(const std::string& s, std::size_t maxChars);

// 转义 C 字符串中的反斜杠
std::string escapeBackslashes(const std::string& input);
