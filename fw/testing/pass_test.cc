#include <cstdio>

#include "fw/log/stream.h"
#include "fw/testing/test.h"

namespace {

TEST(test) { LOG() << "This test should pass"; }

TEST(pass_test_test_2) {
  LOG() << "log 1";
  LOG() << "log 2";
  LOG() << "streamed " << "log " << 3;

  []() { LOG() << "inside lambda"; }();
}

class Test : public fw::testing::Fixture {
 public:
  using Args = std::tuple<int, int>;
  Test(int a, int b) : a_(a), b_(b) {}

 protected:
  int a_;
  int b_;
};

TEST_P(Test, Test1) { EXPECT_NE(a_, b_); };

REGISTER_TEST_SUITE_P(Test, 1, 2);

TEST_P(Test, Test2) {
  EXPECT_GT(b_, 0);
  []() { LOG() << "inside lambda"; }();
}

REGISTER_TEST_SUITE_P(Test, 2, 3);

class TestSetupTeardown : public fw::testing::Fixture {
 public:
  using Args = std::tuple<bool>;
  TestSetupTeardown(bool a) : a_(a) {}

  void Setup() override {
    EXPECT_TRUE(a_);
    a_ = false;
  }
  void Teardown() override { LOG() << "Teardown"; }

 protected:
  bool a_;
};

TEST_P(TestSetupTeardown, Test1) { EXPECT_FALSE(a_); }

REGISTER_TEST_SUITE_P(TestSetupTeardown, true);

}  // namespace
