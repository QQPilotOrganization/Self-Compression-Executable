#include "zipgen.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "minizfiles.h"
#include "utils.h"

namespace fs = std::filesystem;

namespace
{
bool writeTextFile(const char* fileName, const char* content)
{
    std::ofstream out(fileName, std::ios::binary | std::ios::trunc);
    if (!out)
    {
        return false;
    }
    out.write(content, static_cast<std::streamsize>(std::char_traits<char>::length(content)));
    return static_cast<bool>(out);
}

bool writeTextFile(const char* fileName, const std::string& content)
{
    std::ofstream out(fileName, std::ios::binary | std::ios::trunc);
    if (!out)
    {
        return false;
    }
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    return static_cast<bool>(out);
}

// 转义为 C 字符串字面量（处理反斜杠与双引号）
std::string quoteCString(const std::string& s)
{
    std::string result;
    result.reserve(s.size() + 2);
    result += '"';
    for (char c : s)
    {
        if (c == '\\' || c == '"')
        {
            result += '\\';
        }
        result += c;
    }
    result += '"';
    return result;
}

std::string generateCArray(const char* name, const std::vector<std::string>& values)
{
    std::ostringstream os;
    os << "const char *" << name << "[] = {";
    if (values.empty())
    {
        os << "0";
    }
    else
    {
        std::vector<std::string> quoted;
        quoted.reserve(values.size());
        for (const auto& value : values)
        {
            quoted.push_back(quoteCString(value));
        }
        os << join(quoted);
    }
    os << "};\n";
    return os.str();
}

std::string generateProgramSource(const std::wstring& archiveName, const std::vector<Entry>& entries)
{
    std::vector<std::string> sources;
    std::vector<std::string> targets;
    sources.reserve(entries.size());
    targets.reserve(entries.size());
    for (const auto& [source, target] : entries)
    {
        sources.push_back(source);
        targets.push_back(target);
    }

    std::ostringstream mainWriter;
    mainWriter << "#include <stddef.h>\n";
    mainWriter << "const size_t FILE_COUNT=" << entries.size() << ";\n";
    mainWriter << generateCArray("src", sources);
    mainWriter << generateCArray("target", targets);
    mainWriter << "const char *fileName = " << quoteCString(wideToUtf8(archiveName)) << ";\n";
    mainWriter << defaultProgramFile << "\n";
    return mainWriter.str();
}
} // namespace

BuildResult buildZipExecutable(const std::wstring& archiveName, const std::vector<Entry>& entries)
{
    BuildResult result;

    if (!writeTextFile("miniz.h", MiniZH) ||
        !writeTextFile("miniz.c", MiniZC) ||
        !writeTextFile("ZipCompress.c", generateProgramSource(archiveName, entries)))
    {
        result.message = "failed to write generated source files";
        return result;
    }

    result.exePath = wideToUtf8(fs::path(archiveName).stem().wstring()) + ".exe";
    const std::string command = "tcc.exe ZipCompress.c miniz.c -o \"" + result.exePath + "\"";
    const int rc = std::system(command.c_str());
    if (rc != 0)
    {
        result.message = "tcc failed (exit code " + std::to_string(rc) + "): " + command;
        return result;
    }

    result.ok = true;
    return result;
}
