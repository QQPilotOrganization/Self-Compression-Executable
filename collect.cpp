#include "collect.h"

#include <iostream>

#include "utils.h"

namespace fs = std::filesystem;

std::string toArchivePath(const fs::path& path)
{
    std::string s = pathToUtf8(path);
    for (char& c : s)
    {
        if (c == '\\')
        {
            c = '/';
        }
    }
    while (s.rfind("./", 0) == 0)
    {
        s.erase(0, 2);
    }
    return s;
}

namespace
{
void collectDirectory(const fs::path& directory, const fs::path& archiveDirectory,
                      std::vector<Entry>& out,
                      const std::function<void(const fs::path&)>& onFile)
{
    std::error_code ec;
    fs::directory_iterator it(directory, ec), end;
    if (ec)
    {
        std::cerr << "cannot read directory: " << pathToUtf8(directory)
                  << " (0x" << std::hex << ec.value() << std::dec << ")\n";
        return;
    }
    for (; it != end; it.increment(ec))
    {
        if (ec)
        {
            std::cerr << "directory iteration interrupted (0x" << std::hex << ec.value()
                      << std::dec << ")\n";
            break;
        }
        const fs::path p = it->path();
        const fs::path arc = archiveDirectory / p.filename();

        std::error_code isDirEc;
        if (it->is_directory(isDirEc) && !isDirEc)
        {
            collectDirectory(p, arc, out, onFile);
        }
        else
        {
            std::error_code isFileEc;
            if (it->is_regular_file(isFileEc) && !isFileEc)
            {
                try
                {
                    out.emplace_back(pathToUtf8(p), toArchivePath(arc));
                    if (onFile)
                    {
                        onFile(p);
                    }
                }
                catch (const std::exception&)
                {
                    // 忽略无法转换的路径
                }
            }
        }
    }
}

std::size_t countFiles(const fs::path& source)
{
    std::error_code ec;
    if (fs::is_directory(source, ec) && !ec)
    {
        std::size_t count = 0;
        fs::recursive_directory_iterator it(source, fs::directory_options::skip_permission_denied, ec), end;
        if (ec)
        {
            return 0;
        }
        for (; it != end; it.increment(ec))
        {
            if (ec)
            {
                break;
            }
            std::error_code fileEc;
            if (it->is_regular_file(fileEc) && !fileEc)
            {
                ++count;
            }
        }
        return count;
    }
    if (fs::is_regular_file(source, ec) && !ec)
    {
        return 1;
    }
    return 0;
}

// value 为空时回退：目录用目录名，文件用文件名（相对路径保留原形式）
fs::path fallbackArchiveName(const fs::path& source, bool isDirectory)
{
    if (isDirectory)
    {
        fs::path trimmed = source;
        while (trimmed.filename().empty() && trimmed.has_parent_path())
        {
            trimmed = trimmed.parent_path();
        }
        return trimmed.filename();
    }
    if (source.is_absolute())
    {
        return source.filename();
    }
    return source;
}
} // namespace

std::vector<Entry> collectFiles(const std::vector<FileMapping>& mappings,
                                const CollectProgressFn& onProgress)
{
    std::vector<Entry> entries;
    if (mappings.empty())
    {
        if (onProgress)
        {
            onProgress({0, 0, {}});
        }
        return entries;
    }

    std::size_t total = 0;
    for (const auto& mapping : mappings)
    {
        total += countFiles(fs::path(mapping.first));
    }

    std::size_t done = 0;
    auto reportFile = [&](const fs::path& p) {
        ++done;
        if (onProgress)
        {
            onProgress({done, total, pathToUtf8(p)});
        }
    };

    if (onProgress)
    {
        onProgress({0, total, {}});
    }

    for (const auto& [sourceW, targetW] : mappings)
    {
        std::error_code ec;
        const fs::path source(sourceW);
        if (fs::is_directory(source, ec) && !ec)
        {
            const fs::path archiveRoot = targetW.empty()
                ? fallbackArchiveName(source, true)
                : fs::path(targetW);
            collectDirectory(source, archiveRoot, entries, reportFile);
        }
        else if (fs::is_regular_file(source, ec) && !ec)
        {
            // fileNamesInZip：优先使用映射中的目标名称
            const fs::path archiveName = targetW.empty()
                ? fallbackArchiveName(source, false)
                : fs::path(targetW);
            entries.emplace_back(pathToUtf8(source), toArchivePath(archiveName));
            reportFile(source);
        }
    }

    if (onProgress)
    {
        onProgress({done, total, {}});
    }
    return entries;
}
