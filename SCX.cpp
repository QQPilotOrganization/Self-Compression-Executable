// SCX.cpp : 程序入口，读取输入文本 -> 收集文件 -> 生成并编译自解压 zip 程序
//

#pragma comment(lib, "libtcc.lib")
#include <algorithm>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "collect.h"
#include "indicators/single_include/indicators/indicators.hpp"
#include "parse.h"
#include "utils.h"
#include "zipgen.h"

namespace fs = std::filesystem;
using namespace indicators;

namespace
{
struct InputJob
{
    std::string txtPath;
    std::wstring archiveName = L"ZIP.zip";
    std::vector<FileMapping> mappings;
};

bool loadJob(const std::string& txtPath, InputJob& job)
{
    std::ifstream ifs(txtPath, std::ios::binary);
    if (!ifs)
    {
        std::cerr << "failed to open input file: " << txtPath << "\n";
        return false;
    }
    std::ostringstream oss;
    oss << ifs.rdbuf();

    std::wstring text;
    try
    {
        text = utf8ToWide(oss.str());
    }
    catch (const std::exception& e)
    {
        std::cerr << "invalid UTF-8 in input file: " << txtPath << " (" << e.what() << ")\n";
        return false;
    }

    job.txtPath = txtPath;
    job.mappings = parseMappingW(text);

    // 第一行 "target:g.zip" 指定输出的压缩包名
    const auto header = parseMappingW(getFirstLineW(text), L':');
    if (!header.empty() && !header.front().second.empty())
    {
        job.archiveName = header.front().second;
    }
    return true;
}

} // namespace

int main(int argc, char** argv)
{
    SetConsoleOutputCP(CP_UTF8);
    if (argc <= 1)
    {
       
        std::cout << "使用方法: " << argv[0] << " [txt文件] [txt文件...]" << " \n";
        return 1;
    }
    
    std::vector<InputJob> jobs;
    int exitCode = 0;
    for (int i = 1; i < argc; ++i)
    {
        InputJob job;
        if (loadJob(argv[i], job))
        {
            jobs.push_back(std::move(job));
        }
        else if (std::strcmp(argv[i],"-h"))
        {
            std::cout << "使用方法: " << argv[0] << " [txt文件] [txt文件...]" << " \n";


            return 1;
        }
        {
            ++exitCode;
        }
    }

    //for (const auto& job : jobs)
    //{
    //    for (const auto& [source, target] : job.mappings)
    //    {
    //        std::wcout << source << L"-" << target << std::endl;
    //    }
    //}

    show_console_cursor(false);

    // 每个输入的文本文件对应一条独立的进度条
    DynamicProgress<ProgressBar> bars;
    // ProgressBar 不可拷贝/移动，使用 deque 就地构造并保持引用稳定
    std::deque<ProgressBar> barStorage;
    auto addBar = [&](const std::string& prefix) -> ProgressBar& {
        barStorage.emplace_back(
            option::BarWidth{ 30 },
            option::MaxProgress{ 1 },
            option::ForegroundColor{ Color::green },
            option::ShowElapsedTime{ true },
            option::ShowRemainingTime{ true },
            option::PrefixText{ prefix },
            //option::PostfixText{ "准备中" },
            option::Start{ "[ " },
            option::Fill{ "=" },
            option::Lead{ ">" },
            option::End{ " ]" },
            option::Remainder{ "-" },
            option::FontStyles{ std::vector<FontStyle>{ FontStyle::bold } });
        return barStorage.back();
    };

    for (const auto& job : jobs)
    {
        const std::string prefix = shortenUtf8(job.txtPath, 24) + " ";
        ProgressBar& bar = addBar(prefix);
        bars.push_back(bar);

        auto entries = collectFiles(job.mappings, [&](const CollectProgress& progress) {
            const std::size_t maxProgress = progress.total == 0 ? 1 : progress.total;
            std::string postfix;
            if (progress.current.empty())
            {
                //if (progress.total == 0)
                //{
                //    postfix = "无文件";
                //}
                //else if (progress.done >= progress.total)
                //{
                //    postfix = "完成";
                //}
                //else
                //{
                //    postfix = "扫描中";
                //}
            }
            else
            {
                postfix = shortenUtf8(progress.current, 28);
            }

            bar.set_option(option::MaxProgress{ maxProgress });
            bar.set_option(option::PostfixText{ postfix });
            bar.set_progress(progress.total == 0 ? 1 : std::min(progress.done, progress.total));
            bars.print_progress();
        });

        const BuildResult result = buildZipExecutable(job.archiveName, entries);
        if (!result.ok)
        {
            ++exitCode;
            std::cerr << result.message << "\n";
        }
    }
    return exitCode;
}
