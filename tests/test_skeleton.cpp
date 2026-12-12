#include "mini_test.h"

#include <mini_graph/config.hpp>

TEST(Skeleton, VersionDefined) {
  EXPECT_EQ(MINI_GRAPH_VERSION_MAJOR, 0);
  EXPECT_EQ(MINI_GRAPH_VERSION_MINOR, 1);
}
