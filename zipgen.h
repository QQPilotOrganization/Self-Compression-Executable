#pragma once
#include <string>
#include <vector>

#include "collect.h"

struct BuildResult
{
    bool ok = false;
    std::string exePath;
    std::string message;
};

// 生成 miniz.h / miniz.c / ZipCompress.c，并调用 tcc.exe 编译为 <archiveName 去扩展名>.exe
BuildResult buildZipExecutable(const std::wstring& archiveName, const std::vector<Entry>& entries);
