// Harness-proof test for Milestone M0: confirms GoogleTest is wired up
// end-to-end (vcpkg -> CMake -> ctest) before any real algorithm exists.
// Safe to delete once test_graph.cpp etc. carry real assertions (M1+).

#include <gtest/gtest.h>

TEST(Scaffold, BuildHarnessWorks) {
    EXPECT_TRUE(true);
}
