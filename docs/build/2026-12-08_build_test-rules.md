---
category: build
date: 2026-12-08
author: claude
summary: Rules for writing C++ unit tests with GoogleTest.
status: approved
---

# C++ Unit Test Rules (GoogleTest)

Follow these rules when writing or reviewing C++ unit tests with GoogleTest (`gtest/gtest.h`).
They apply to new tests. Existing tests are adapted only when the developer asks for it.

## 1. Structure and Scope

* Structure every test as **Arrange-Act-Assert**, separating the three blocks with blank lines, not with comments.
* Keep each test body short (5 to 20 lines) and focused on **one logical behavior**.
* Every test is fully independent: no reliance on global state or execution order.

## 2. Naming

* Format: `TEST(SuiteName, MethodScenarioExpectedResult)`, for example `TEST(CalculatorTests, DivideByZeroThrows)`.
* Use CamelCase. No underscores in suite or test names ([GoogleTest FAQ](https://google.github.io/googletest/faq.html)); the only exception is the `DISABLED_` prefix.

## 3. Assertions

* Use `ASSERT_*` only when the test must abort to avoid a crash, such as before dereferencing a pointer (`ASSERT_NE(ptr, nullptr)`).
* Use `EXPECT_*` for every other check of the same behavior.
* For `float` and `double`, use `EXPECT_NEAR`, `EXPECT_FLOAT_EQ` or `EXPECT_DOUBLE_EQ`, never `EXPECT_EQ`.
* For exceptions, use `EXPECT_THROW(call, ExceptionType)` or `EXPECT_NO_THROW(call)`.

## 4. Fixtures and Parameterization

* Use `TEST_F` (deriving from `::testing::Test`) only when several tests share a complex setup through `SetUp()` and `TearDown()`.
* Use `TEST_P` with `INSTANTIATE_TEST_SUITE_P` to run exactly the same logic over several input sets.

## 5. Modern C++, Memory and Mocking

* No raw `new` or `delete`: create objects on the stack or use smart pointers, so an aborting `ASSERT_*` does not leak.
* Test only the public interface, never private methods.
* Isolate external dependencies (network, disk, databases) behind interfaces and mock them with GoogleMock (`gmock/gmock.h`), using `MOCK_METHOD` and `EXPECT_CALL`.
