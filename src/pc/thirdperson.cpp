/*
 * the third person view. see thirdperson.h
 */
#include <cmath>
#include <cstdlib>
#include "thirdperson.h"

int ThirdPersonIsOn(const pc_settings *settings) {
  return settings->third_person && !settings->first_person;
}

static vec CameraOffsetBehindHead(const ang *view_rotation) {
  vec level_behind;

  level_behind.x = 0;
  level_behind.y = 0;
  level_behind.z = THIRD_PERSON_DISTANCE;
  return FirstPersonTurnedWithView(&level_behind, view_rotation);
}

vec ThirdPersonCameraBehindHead(const vec *head, const ang *view_rotation) {
  vec behind, camera;

  behind = CameraOffsetBehindHead(view_rotation);
  VecAdd(camera, (*head), behind);
  return camera;
}

static first_person_look LookAlong(const ang *camera_rot) {
  first_person_look look;

  look = FirstPersonFlatLookAlong(camera_rot);
  look.pitch = THIRD_PERSON_START_PITCH;
  return look;
}

void ThirdPersonLimitPitch(first_person_look *look) {
  look->pitch = limit(look->pitch, THIRD_PERSON_PITCH_LOWEST, THIRD_PERSON_PITCH_HIGHEST);
}

int ThirdPersonOrFirstPersonIsOn(const pc_settings *settings) {
  return settings->first_person || settings->third_person;
}

int ThirdPersonFirstPersonCameraOn(
  int manually_controlled_camera,
  const pc_settings *settings) {
  return manually_controlled_camera && !ThirdPersonIsOn(settings);
}

first_person_look ThirdPersonStartingLook(const pc_settings *settings, const ang *camera_rot) {
  if (ThirdPersonIsOn(settings)) { return LookAlong(camera_rot); }
  return FirstPersonFlatLookAlong(camera_rot);
}

void ThirdPersonKeepLookInRange(first_person_look *look, const pc_settings *settings) {
  if (!ThirdPersonIsOn(settings)) { return; }
  ThirdPersonLimitPitch(look);
}

vec ThirdPersonLeadPosition(const vec *now, const vec *before, int started_again) {
  vec moved, lead;

  if (started_again) { return *now; }
  VecSub(moved, (*now), (*before));
  VecAdd(lead, (*now), moved);
  return lead;
}

static vec StepOut(const vec *head, const vec *wanted, int step, int steps) {
  vec from, to, out;

  from = *head;
  to = *wanted;
  TweenLerpVec(&from, &to, step * TWEEN_ONE / steps, &out);
  return out;
}

/* at least one, so a camera wanted at his head stays there */
static int StepsOut(const vec *head, const vec *wanted) {
  double x, y, z, distance;

  x = (double)wanted->x - head->x;
  y = (double)wanted->y - head->y;
  z = (double)wanted->z - head->z;
  distance = sqrt(x*x + y*y + z*z);
  return max((int)ceil(distance / THIRD_PERSON_SOLID_STEP), 1);
}

vec ThirdPersonCameraClearOfSolid(
  const vec *head,
  const vec *wanted,
  const third_person_solid *solid) {
  vec point;
  int step, steps, stop;

  steps = StepsOut(head, wanted);
  for (step=1;step<=steps;step++) {
    point = StepOut(head, wanted, step, steps);
    if (solid->solid_at(&point, solid->context)) {
      stop = max(step - THIRD_PERSON_WALL_GAP_STEPS, 0);
      return StepOut(head, wanted, stop, steps);
    }
  }
  return *wanted;
}

/* along the line out from his head, so he stays in the middle of the view */
static vec AboveFeet(const vec *head, const vec *wanted) {
  int32_t lowest, alpha;
  vec from, to, out;

  lowest = head->y - FIRST_PERSON_EYE_HEIGHT + THIRD_PERSON_FEET_CLEARANCE;
  if (wanted->y >= lowest) { return *wanted; }
  alpha = (int32_t)((int64_t)(head->y - lowest) * TWEEN_ONE / ((int64_t)head->y - wanted->y));
  from = *head;
  to = *wanted;
  TweenLerpVec(&from, &to, alpha, &out);
  return out;
}

vec ThirdPersonPlacedCamera(
  const vec *head,
  const ang *view_rotation,
  const third_person_solid *solid) {
  vec behind, above_feet;

  behind = ThirdPersonCameraBehindHead(head, view_rotation);
  above_feet = AboveFeet(head, &behind);
  return ThirdPersonCameraClearOfSolid(head, &above_feet, solid);
}

static vec TweenedHead(const vec *before, const vec *now, int32_t alpha) {
  vec from, to, head;

  from = *before;
  to = *now;
  if (TweenJumpedFurther(&from, &to, TWEEN_JUMP)) { return to; }
  TweenLerpVec(&from, &to, alpha, &head);
  return head;
}

vec ThirdPersonTweenedCamera(
  const vec *head_before,
  const vec *head_now,
  const ang *view_rotation,
  int32_t alpha,
  const third_person_solid *solid) {
  vec head;

  head = TweenedHead(head_before, head_now, alpha);
  return ThirdPersonPlacedCamera(&head, view_rotation, solid);
}

int ThirdPersonCameraHidesPlayer(const vec *camera, const vec *head) {
  int64_t near, x, y, z;

  near = THIRD_PERSON_HIDES_PLAYER_WITHIN;
  x = (int64_t)camera->x - head->x;
  y = (int64_t)camera->y - head->y;
  z = (int64_t)camera->z - head->z;
  if (llabs(x) >= near || llabs(y) >= near || llabs(z) >= near) { return 0; }
  return x*x + y*y + z*z < near*near;
}

int ThirdPersonLeafIsSolid(uint16_t leaf) {
  int type, subtype;

  type = leaf & 7;
  subtype = (leaf >> 3) & 0x3F;
  if (type == THIRD_PERSON_LEAF_EVENT || type == THIRD_PERSON_LEAF_EVENT_TOO) { return 0; }
  if (type == THIRD_PERSON_LEAF_FLOOR) { return 1; }
  return subtype == 0 || subtype > THIRD_PERSON_LAST_EVENT_SUBTYPE;
}

int ThirdPersonMayLeaveOut(const third_person_object *object) {
  if (!object->view_on || object->is_player || object->on_screen_plane) { return 0; }
  if (object->model_missing) { return 0; }
  return object->category != THIRD_PERSON_ENEMY_CATEGORY;
}

/* how far along the line, 0 at its start and 1 at its end, it's inside the bound on the axes clipped so far */
typedef struct {
  double enter;
  double leave;
} line_part;

/* a slab: the space between the bound's two sides on one axis */
static int ClipToSlab(line_part *part, const bound *b, const vec *from, const vec *to, int axis) {
  double low, high, start, along, at_low, at_high;

  low = b->p1.c[axis];
  high = b->p2.c[axis];
  start = from->c[axis];
  along = (double)to->c[axis] - start;
  if (along == 0) { return low <= start && start <= high; }
  at_low = (low - start) / along;
  at_high = (high - start) / along;
  part->enter = max(part->enter, min(at_low, at_high));
  part->leave = min(part->leave, max(at_low, at_high));
  return part->enter <= part->leave;
}

int ThirdPersonBoundCrossesLine(const bound *b, const vec *from, const vec *to) {
  line_part part;
  int axis;

  part.enter = 0;
  part.leave = 1;
  for (axis=0;axis<3;axis++) {
    if (!ClipToSlab(&part, b, from, to, axis)) { return 0; }
  }
  return 1;
}
