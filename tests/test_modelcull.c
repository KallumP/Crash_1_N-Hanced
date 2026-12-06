#include "utest.h"
#include "pc/gfx/modelcull.h"

/* how a polygon's corners go round on screen: its sign against cull_face's says which side is seen */
#define FRONT   100
#define BEHIND  (-100)
#define EDGE_ON 0
#define CULL_FACE 1

#define GAMES_CAMERA    0
#define THROUGH_THE_EYE 1

UTEST(modelcull, a_polygon_seen_from_the_front_isnt_seen_from_behind) {
  ASSERT_FALSE(ModelPolygonSeenFromBehind(FRONT, CULL_FACE));
}

UTEST(modelcull, a_polygon_going_round_the_other_way_is_seen_from_behind) {
  ASSERT_TRUE(ModelPolygonSeenFromBehind(BEHIND, CULL_FACE));
}

UTEST(modelcull, a_polygon_seen_edge_on_is_seen_from_behind) {
  ASSERT_TRUE(ModelPolygonSeenFromBehind(EDGE_ON, CULL_FACE));
}

UTEST(modelcull, the_games_camera_doesnt_draw_a_polygon_from_behind) {
  ASSERT_FALSE(ModelPolygonDrawnFromBehind(BEHIND, GAMES_CAMERA));
}

UTEST(modelcull, the_eye_draws_a_polygon_from_behind) {
  ASSERT_TRUE(ModelPolygonDrawnFromBehind(BEHIND, THROUGH_THE_EYE));
}

UTEST(modelcull, the_eye_doesnt_draw_a_polygon_seen_edge_on) {
  ASSERT_FALSE(ModelPolygonDrawnFromBehind(EDGE_ON, THROUGH_THE_EYE));
}
