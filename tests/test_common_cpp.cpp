#include <algorithm>
#include "utest.h"
#include "geom.h"

UTEST(common_cpp, std_sort_orders_a_game_struct) {
  vec v[3];
  v[0].x = 3; v[1].x = 1; v[2].x = 2;
  std::sort(v, v + 3, [](const vec &a, const vec &b) { return a.x < b.x; });
  ASSERT_EQ(1, v[0].x);
  ASSERT_EQ(2, v[1].x);
  ASSERT_EQ(3, v[2].x);
}
