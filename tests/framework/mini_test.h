#pragma once
// 一个极小的、类似 gtest 的单元测试框架，使项目不依赖任何第三方库。

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace mini_test {

struct TestCase {
  std::string suite;
  std::string name;
  std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
  static std::vector<TestCase> r;
  return r;
}

inline int& failure_count() {
  static int n = 0;
  return n;
}

// 静态对象的构造函数在 main 之前把测试函数登记到全局表中。
struct Registrar {
  Registrar(const char* suite, const char* name, std::function<void()> fn) {
    registry().push_back({suite, name, std::move(fn)});
  }
};

// ASSERT_* 失败时抛出，用来中止当前测试。
struct AssertionAbort {};

inline void report(const char* file, int line, const std::string& msg) {
  ++failure_count();
  std::cerr << file << ":" << line << ": Failure\n  " << msg << "\n";
}

template <typename A, typename B>
std::string format_eq(const char* ea, const char* eb, const A& a, const B& b) {
  std::ostringstream os;
  os << "Expected equality of " << ea << " and " << eb << "\n    actual: " << a
     << "\n  expected: " << b;
  return os.str();
}

int run_all(int argc, char** argv);

}  // namespace mini_test

#define MT_CONCAT2(a, b) a##b
#define MT_CONCAT(a, b) MT_CONCAT2(a, b)

#define TEST(suite, name)                                                   \
  static void MT_CONCAT(suite##_##name, _impl)();                           \
  static ::mini_test::Registrar MT_CONCAT(suite##_##name, _reg)(            \
      #suite, #name, &MT_CONCAT(suite##_##name, _impl));                    \
  static void MT_CONCAT(suite##_##name, _impl)()

#define MT_CHECK(cond, msg, fatal)                                          \
  do {                                                                      \
    if (!(cond)) {                                                          \
      ::mini_test::report(__FILE__, __LINE__, msg);                         \
      if (fatal) throw ::mini_test::AssertionAbort{};                       \
    }                                                                       \
  } while (0)

#define EXPECT_TRUE(c) MT_CHECK((c), "Expected true: " #c, false)
#define EXPECT_FALSE(c) MT_CHECK(!(c), "Expected false: " #c, false)
#define ASSERT_TRUE(c) MT_CHECK((c), "Expected true: " #c, true)
#define ASSERT_FALSE(c) MT_CHECK(!(c), "Expected false: " #c, true)

#define MT_EQ(a, b, fatal)                                                  \
  do {                                                                      \
    auto&& mt_a = (a);                                                      \
    auto&& mt_b = (b);                                                      \
    if (!(mt_a == mt_b)) {                                                  \
      ::mini_test::report(__FILE__, __LINE__,                               \
                          ::mini_test::format_eq(#a, #b, mt_a, mt_b));      \
      if (fatal) throw ::mini_test::AssertionAbort{};                       \
    }                                                                       \
  } while (0)

#define EXPECT_EQ(a, b) MT_EQ(a, b, false)
#define ASSERT_EQ(a, b) MT_EQ(a, b, true)
#define EXPECT_NE(a, b) MT_CHECK(!((a) == (b)), "Expected inequality: " #a " != " #b, false)

#define MT_CONTAINS(hay, needle, fatal)                                     \
  do {                                                                      \
    std::string mt_h = (hay);                                               \
    std::string mt_n = (needle);                                            \
    if (mt_h.find(mt_n) == std::string::npos) {                             \
      ::mini_test::report(__FILE__, __LINE__,                               \
                          "Expected to find \"" + mt_n + "\" in:\n" + mt_h); \
      if (fatal) throw ::mini_test::AssertionAbort{};                       \
    }                                                                       \
  } while (0)

#define EXPECT_CONTAINS(hay, needle) MT_CONTAINS(hay, needle, false)
#define ASSERT_CONTAINS(hay, needle) MT_CONTAINS(hay, needle, true)

#define EXPECT_NOT_CONTAINS(hay, needle)                                    \
  do {                                                                      \
    std::string mt_h = (hay);                                               \
    std::string mt_n = (needle);                                            \
    if (mt_h.find(mt_n) != std::string::npos)                               \
      ::mini_test::report(__FILE__, __LINE__,                               \
                          "Did not expect \"" + mt_n + "\" in:\n" + mt_h);  \
  } while (0)

#define EXPECT_THROW(stmt)                                                  \
  do {                                                                      \
    bool mt_thrown = false;                                                 \
    try {                                                                   \
      stmt;                                                                 \
    } catch (...) {                                                         \
      mt_thrown = true;                                                     \
    }                                                                       \
    MT_CHECK(mt_thrown, "Expected exception from: " #stmt, false);          \
  } while (0)

// 断言抛出 std::exception，且 what() 中包含指定子串。
#define EXPECT_THROW_MSG(stmt, needle)                                      \
  do {                                                                      \
    std::string mt_what;                                                    \
    bool mt_thrown = false;                                                 \
    try {                                                                   \
      stmt;                                                                 \
    } catch (const std::exception& mt_e) {                                  \
      mt_thrown = true;                                                     \
      mt_what = mt_e.what();                                                \
    }                                                                       \
    MT_CHECK(mt_thrown, "Expected exception from: " #stmt, false);          \
    if (mt_thrown) EXPECT_CONTAINS(mt_what, needle);                        \
  } while (0)
