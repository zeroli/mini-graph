#include "mini_test.h"

#include <exception>

namespace mini_test {

// 用法: minisqlite_tests [子串过滤]
int run_all(int argc, char** argv) {
  const char* filter = argc > 1 ? argv[1] : nullptr;
  int ran = 0, failed_tests = 0;
  for (auto& t : registry()) {
    std::string full = t.suite + "." + t.name;
    if (filter && full.find(filter) == std::string::npos) continue;
    ++ran;
    int before = failure_count();
    std::cout << "[ RUN      ] " << full << std::endl;
    try {
      t.fn();
    } catch (const AssertionAbort&) {
    } catch (const std::exception& e) {
      report(__FILE__, __LINE__, std::string("Unexpected exception: ") + e.what());
    } catch (...) {
      report(__FILE__, __LINE__, "Unknown exception");
    }
    bool ok = failure_count() == before;
    if (!ok) ++failed_tests;
    std::cout << (ok ? "[       OK ] " : "[  FAILED  ] ") << full << std::endl;
  }
  std::cout << "[==========] " << ran << " tests ran, " << failed_tests << " failed\n";
  return failed_tests == 0 ? 0 : 1;
}

}  // namespace mini_test

int main(int argc, char** argv) { return mini_test::run_all(argc, argv); }
