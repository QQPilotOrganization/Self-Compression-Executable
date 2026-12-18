#include "zipgen.h"

#include <filesystem>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "libtcc/libtcc.h"
#include "minizfiles.h"
#include "utils.h"

namespace fs = std::filesystem;

namespace
{
#ifdef _WIN32
bool looksLikeTccDir(const fs::path& dir)
{
    std::error_code ec;
    return fs::is_directory(dir / "include", ec) && fs::is_directory(dir / "lib", ec);
}

std::string dirOfModule(HMODULE module)
{
    wchar_t buffer[MAX_PATH];
    const DWORD length = GetModuleFileNameW(module, buffer, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
    {
        return {};
    }
    return wideToUtf8(fs::path(std::wstring(buffer, length)).parent_path().wstring());
}
#endif

// tcc 运行时目录（包含 include/ 与 lib/）：优先 libtcc.dll 所在目录，其次 cwd / exe 目录及上级
std::string findTccLibPath()
{
#ifdef _WIN32
    if (HMODULE dll = GetModuleHandleW(L"libtcc.dll"))
    {
        const std::string dir = dirOfModule(dll);
        if (!dir.empty() && looksLikeTccDir(fs::path(utf8ToWide(dir))))
        {
            return dir;
        }
    }

    std::error_code ec;
    const fs::path cwd = fs::current_path(ec);
    if (!ec && looksLikeTccDir(cwd))
    {
        return wideToUtf8(cwd.wstring());
    }

    const std::string exeDir = dirOfModule(nullptr);
    if (!exeDir.empty())
    {
        fs::path dir = fs::path(utf8ToWide(exeDir));
        for (int depth = 0; depth < 4 && !dir.empty(); ++depth)
        {
            if (looksLikeTccDir(dir))
            {
                return wideToUtf8(dir.wstring());
            }
            const fs::path parent = dir.parent_path();
            if (parent == dir)
            {
                break;
            }
            dir = parent;
        }
    }
#endif
    return ".";
}

void onTccError(void* opaque, const char* message)
{
    if (opaque != nullptr && message != nullptr)
    {
        static_cast<std::string*>(opaque)->append(message);
    }
}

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
const char* MainFile = "ZipCompress.c";
const char* MiniZcFile = "miniz.c";
const char* MiniZhFile = "miniz.h";

BuildResult buildZipExecutable(const std::wstring& archiveName, const std::vector<Entry>& entries)
{
    BuildResult result;

    if (!writeTextFile(MiniZhFile, MiniZH) ||
        !writeTextFile(MiniZcFile, MiniZC) ||
        !writeTextFile(MainFile, generateProgramSource(archiveName, entries)))
    {
        result.message = "failed to write generated source files";
        return result;
    }

    result.exePath = wideToUtf8(fs::path(archiveName).stem().wstring()) + ".exe";

    TCCState* state = tcc_new();
    if (state == nullptr)
    {
        result.message = "tcc_new failed";
        return result;
    }

    std::string tccErrors;
    const std::string libPath = findTccLibPath();
    tcc_set_lib_path(state, libPath.c_str());
    tcc_set_error_func(state, &tccErrors, onTccError);

    int rc = tcc_set_output_type(state, TCC_OUTPUT_EXE);
    if (rc == 0)
    {
        rc = tcc_add_file(state, MainFile);
    }
    if (rc == 0)
    {
        rc = tcc_add_file(state, MiniZcFile);
    }
    if (rc == 0)
    {
        rc = tcc_output_file(state, result.exePath.c_str());
    }
    tcc_delete(state);

    if (rc != 0)
    {
        result.message = "tcc failed (code " + std::to_string(rc) + "): " +
            (tccErrors.empty() ? "unknown error" : tccErrors);
        return result;
    }

    result.ok = true;
    std::error_code ec;
    std::filesystem::remove(std::filesystem::path(MainFile), ec);
    std::filesystem::remove(std::filesystem::path(MiniZcFile), ec);
    std::filesystem::remove(std::filesystem::path(MiniZhFile),ec);
    return result;
}
