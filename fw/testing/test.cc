#include "fw/testing/test.h"

#include <optional>

#include "fw/os/main.h"
#include "fw/testing/test_suite.h"

namespace fw::testing {
namespace internal {
std::optional<TestSuite>& GetTestSuiteWrapper() {
  static std::optional<TestSuite> suite = {};
  return suite;
}

TestSuite& GetTestSuite() {
  std::optional<TestSuite>& maybe_suite = GetTestSuiteWrapper();
  if (!maybe_suite.has_value()) {
    maybe_suite.emplace();
  }

  return *maybe_suite;
}

std::vector<Test*>& GetTests() {
  static std::vector<Test*> tests;
  return tests;
}

}  // namespace internal
}  // namespace fw::testing

void fw::os::AppMain() {
  fw::testing::TestSuite& suite = fw::testing::internal::GetTestSuite();
  for (fw::testing::internal::Test* test : fw::testing::internal::GetTests()) {
    suite.RunTest(test->name, test->fn);
  }
  testing::internal::GetTestSuiteWrapper().reset();
}