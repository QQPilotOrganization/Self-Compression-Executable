#include <stddef.h>
const size_t FILE_COUNT=38;
const char *src[] = {".gitmodules","utfcpp\\.git","utfcpp\\.github\\workflows\\ci-linux-clang.yml","utfcpp\\.github\\workflows\\ci-linux-gcc.yml","utfcpp\\.github\\workflows\\ci-windows-msvc.yml","utfcpp\\.gitignore","utfcpp\\API_REFERENCE.md","utfcpp\\bench\\benchmark.cpp","utfcpp\\bench\\CMakeLists.txt","utfcpp\\bench\\compare_commits.py","utfcpp\\CMakeLists.txt","utfcpp\\LICENSE","utfcpp\\README.md","utfcpp\\source\\utf8\\checked.h","utfcpp\\source\\utf8\\core.h","utfcpp\\source\\utf8\\cpp11.h","utfcpp\\source\\utf8\\cpp17.h","utfcpp\\source\\utf8\\cpp20.h","utfcpp\\source\\utf8\\unchecked.h","utfcpp\\source\\utf8.h","utfcpp\\tests\\apitests.cpp","utfcpp\\tests\\CMakeLists.txt","utfcpp\\tests\\docker\\Dockerfile","utfcpp\\tests\\ftest.h","utfcpp\\tests\\negative.cpp","utfcpp\\tests\\noexceptionstests.cpp","utfcpp\\tests\\test_checked_api.h","utfcpp\\tests\\test_checked_iterator.h","utfcpp\\tests\\test_cpp11.cpp","utfcpp\\tests\\test_cpp17.cpp","utfcpp\\tests\\test_cpp20.cpp","utfcpp\\tests\\test_data\\utf8_invalid.txt","utfcpp\\tests\\test_unchecked_api.h","utfcpp\\tests\\test_unchecked_iterator.h","utfcpp\\utf8cppConfig.cmake.in","SCX.vcxproj.user","utfcpp\\API_REFERENCE.md","utfcpp\\README.md"};
const char *target[] = {".gitmodules","utfcpp/.git","utfcpp/.github/workflows/ci-linux-clang.yml","utfcpp/.github/workflows/ci-linux-gcc.yml","utfcpp/.github/workflows/ci-windows-msvc.yml","utfcpp/.gitignore","utfcpp/API_REFERENCE.md","utfcpp/bench/benchmark.cpp","utfcpp/bench/CMakeLists.txt","utfcpp/bench/compare_commits.py","utfcpp/CMakeLists.txt","utfcpp/LICENSE","utfcpp/README.md","utfcpp/source/utf8/checked.h","utfcpp/source/utf8/core.h","utfcpp/source/utf8/cpp11.h","utfcpp/source/utf8/cpp17.h","utfcpp/source/utf8/cpp20.h","utfcpp/source/utf8/unchecked.h","utfcpp/source/utf8.h","utfcpp/tests/apitests.cpp","utfcpp/tests/CMakeLists.txt","utfcpp/tests/docker/Dockerfile","utfcpp/tests/ftest.h","utfcpp/tests/negative.cpp","utfcpp/tests/noexceptionstests.cpp","utfcpp/tests/test_checked_api.h","utfcpp/tests/test_checked_iterator.h","utfcpp/tests/test_cpp11.cpp","utfcpp/tests/test_cpp17.cpp","utfcpp/tests/test_cpp20.cpp","utfcpp/tests/test_data/utf8_invalid.txt","utfcpp/tests/test_unchecked_api.h","utfcpp/tests/test_unchecked_iterator.h","utfcpp/utf8cppConfig.cmake.in","g.user","API_REFERENCE.md","readme.md"};
const char *fileName = "g.zip";
#include "miniz.h"
#include <iso646.h>
#include <memory.h>
#include <stdio.h>
#include <string.h>
#include <Windows.h>
void print2(const wchar_t* message)
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE); // 获取标准输出句柄
    //const wchar_t* message = L"你好\n";
    DWORD charsWritten;

    // 使用 WriteConsole 输出字符串
    WriteConsole(hConsole, message, wcslen(message), &charsWritten, NULL);

}
int main() {
  SetConsoleOutputCP(CP_UTF8);
  mz_zip_archive zip;
  memset(&zip, 0, sizeof(zip));
//   printf("1");
  if (not mz_zip_writer_init_file(&zip, fileName, 0)) {
    print2(L"创建压缩包失败");
    wprintf(L": %hs\n", fileName);
    return 1;
  }

  for (size_t i = 0; i < FILE_COUNT; ++i) {
    printf("%s -> %s\n",src[i],target[i]);
    if (!mz_zip_writer_add_file(&zip, target[i], src[i], NULL, 0,
                                MZ_BEST_COMPRESSION)) {
      print2(L"写入失败");
      wprintf(L": %hs\n", fileName);
    //   mz_zip_writer_end(&zip);
    //   return 1;
    }
  }
  if (not mz_zip_writer_finalize_archive(&zip)) {
    print2(L"结束压缩包失败\n");
    mz_zip_writer_end(&zip);
    return 1;
  }
    print2(L"完成\n");
}
