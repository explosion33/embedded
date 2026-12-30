#pragma once
#include <functional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "fw/log/failure_stream.h"
#include "fw/testing/test_suite.h"

namespace fw::testing {

// Defines a base text fixture for a test.
class Fixture {
 public:
  virtual ~Fixture() = default;
  virtual void TestBody() {}
  virtual void Setup() {}
  virtual void Teardown() {}
};

namespace internal {

// Gets the Test Suite for this run.
TestSuite& GetTestSuite();

// Defines the data needed to run a test.
struct Test {
  std::string name;
  std::function<void()> fn;
};

// Gets a vector of all registered tests.
std::vector<Test*>& GetTests();

// Helper struct to register a test. Done at construction so we can statically
// register.
struct TestRegisterer {
  TestRegisterer(Test* test) { GetTests().push_back(test); }
};

// Pairs every TEST_P of a fixture with every REGISTER_TEST_SUITE_P of that
// fixture. Whichever side registers second creates the `Test`, so the relative
// order of the two macros does not matter.
template <typename F>
class ParamRegistry {
 public:
  using Args = typename F::Args;
  using Runner = void (*)(const Args&);

  // Gets the static copy of this regsitry.
  static ParamRegistry& Get() {
    static ParamRegistry registry;
    return registry;
  }

  // Adds a test to this registy.
  bool AddTest(std::string name, Runner runner) {
    tests_.push_back({std::move(name), runner});
    for (size_t i = 0; i < args_.size(); i++) {
      Install(tests_.back(), i);
    }
    return true;
  }

  // Adds a set of args to run the fixture under.
  bool AddArgs(Args args) {
    args_.push_back(std::move(args));
    for (const ParamTest& test : tests_) {
      Install(test, args_.size() - 1);
    }
    return true;
  }

 private:
  // Storage for one paramatied test.
  struct ParamTest {
    std::string name;
    Runner runner;
  };

  // Helper function to install a test in the global test registry.
  void Install(const ParamTest& test, size_t i) {
    GetTests().push_back(
        new Test{test.name + "/" + std::to_string(i),
                 [runner = test.runner, args = args_[i]]() { runner(args); }});
  }

  std::vector<ParamTest> tests_;
  std::vector<Args> args_;
};

// Constructs `T` in place from a tuple of arguments and runs its body.
template <typename T>
void RunParamTest(const typename T::Args& args) {
  std::apply(
      [](const auto&... unpacked) {
        T instance(unpacked...);
        instance.Setup();
        instance.TestBody();
        instance.Teardown();
      },
      args);
}

// Helper to both log a failure and then return. = binds more loosly than << so
// the entire stream is joined and passed.
struct ReturnFailure {
  void operator=(const fw::log::FailureStream& stream) {
    TestSuite::Log(stream.Text());
    return;
  }
};

}  // namespace internal

#define TEST(name)                                              \
  void name();                                                  \
  static fw::testing::internal::TestRegisterer register_##name( \
      new fw::testing::internal::Test{#name, name});            \
  void name()

#define TEST_P(fixture, name)                                       \
  class fixture##_##name : public fixture {                         \
   public:                                                          \
    using fixture::fixture;                                         \
    void TestBody() override;                                       \
  };                                                                \
  [[maybe_unused]] static const bool register_##fixture##_##name =  \
      fw::testing::internal::ParamRegistry<fixture>::Get().AddTest( \
          #fixture "." #name,                                       \
          &fw::testing::internal::RunParamTest<fixture##_##name>);  \
  void fixture##_##name::TestBody()

#define FW_TEST_CONCAT_IMPL(a, b) a##b
#define FW_TEST_CONCAT(a, b) FW_TEST_CONCAT_IMPL(a, b)

#define REGISTER_TEST_SUITE_P(fixture, ...)                          \
  [[maybe_unused]] static const bool FW_TEST_CONCAT(register_suite_, \
                                                    __COUNTER__) =   \
      fw::testing::internal::ParamRegistry<fixture>::Get().AddArgs(  \
          fixture::Args{__VA_ARGS__})

#define LOG() fw::testing::internal::GetTestSuite().Log()

#define ASSERT_TRUE(cond)                                      \
  switch (0)                                                   \
  case 0:                                                      \
  default:                                                     \
    if (cond) {                                                \
    } else                                                     \
      return fw::testing::internal::GetTestSuite().FailTest(), \
             fw::testing::internal::ReturnFailure() =          \
                 fw::log::FailureStream(__FILE__, __LINE__, #cond)

#define ASSERT_FALSE(cond) ASSERT_TRUE(!cond)
#define ASSERT_EQ(first, second) ASSERT_TRUE(first == second)
#define ASSERT_NE(first, second) ASSERT_TRUE(first != second)
#define ASSERT_LT(first, second) ASSERT_TRUE(first < second)
#define ASSERT_LE(first, second) ASSERT_TRUE(first <= second)
#define ASSERT_GT(first, second) ASSERT_TRUE(first > second)
#define ASSERT_GE(first, second) ASSERT_TRUE(first >= second)

#define EXPECT_TRUE(cond)                               \
  switch (0)                                            \
  case 0:                                               \
  default:                                              \
    if (cond) {                                         \
    } else                                              \
      fw::testing::internal::GetTestSuite().FailTest(), \
          fw::testing::internal::GetTestSuite().Log()   \
              << fw::log::FailureStream(__FILE__, __LINE__, #cond).Text()

#define EXPECT_FALSE(cond) EXPECT_TRUE(!cond)
#define EXPECT_EQ(first, second) EXPECT_TRUE(first == second)
#define EXPECT_NE(first, second) EXPECT_TRUE(first != second)
#define EXPECT_LT(first, second) EXPECT_TRUE(first < second)
#define EXPECT_LE(first, second) EXPECT_TRUE(first <= second)
#define EXPECT_GT(first, second) EXPECT_TRUE(first > second)
#define EXPECT_GE(first, second) EXPECT_TRUE(first >= second)

}  // namespace fw::testing