#pragma once
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <utility>
#include <vector>

// first: 磁盘上的源文件路径；second: 压缩包内的目标路径（均为 UTF-8）
using Entry = std::pair<std::string, std::string>;

// first: 输入文本文件中的源路径；second: 压缩包内目标名称（来自 fileNamesInZip 映射）
using FileMapping = std::pair<std::wstring, std::wstring>;

struct CollectProgress
{
    std::size_t done = 0;
    std::size_t total = 0;
    std::string current; // 当前访问的路径（UTF-8），为空表示阶段状态变化
};

using CollectProgressFn = std::function<void(const CollectProgress&)>;

// 转换为 zip 内路径：统一使用 '/'，并去掉开头的 "./"
std::string toArchivePath(const std::filesystem::path& path);

// 按映射收集文件：
// - 目录映射的 value 作为压缩包内的根目录名，目录下文件保持相对结构
// - 文件映射的 value 作为压缩包内的目标文件名
// - value 为空时回退为源文件名（目录取目录名）
std::vector<Entry> collectFiles(const std::vector<FileMapping>& mappings,
                                const CollectProgressFn& onProgress = {});
