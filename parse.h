#include <string>
#include <vector>
#pragma once
std::wstring getFirstLineW(const std::wstring& s);
std::vector<std::pair<std::wstring, std::wstring>> parseMappingW(const std::wstring& text, wchar_t delim=L'|');
