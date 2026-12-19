#include "doublejump.h"

int DoubleJumpTakeAirJump(double_jump *jump, int on_floor, int32_t velocity_y, int jump_tapped) {
  if (on_floor) {
    jump->air_jump_used = 0;
    return 0;
  }
  if (!jump_tapped || jump->air_jump_used) { return 0; }
  jump->air_jump_used = 1;
  return 1;
}
