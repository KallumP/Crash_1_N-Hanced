/*
 * the third person view. see thirdperson.h
 */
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

static vec PartWayOut(const vec *head, const vec *wanted, int step, int steps) {
  vec out;

  out.x = head->x + (int32_t)((int64_t)(wanted->x - head->x) * step / steps);
  out.y = head->y + (int32_t)((int64_t)(wanted->y - head->y) * step / steps);
  out.z = head->z + (int32_t)((int64_t)(wanted->z - head->z) * step / steps);
  return out;
}

vec ThirdPersonCameraClearOfSolid(
  const vec *head,
  const vec *wanted,
  const third_person_solid *solid) {
  vec tried;
  int step, steps;

  steps = THIRD_PERSON_DISTANCE / THIRD_PERSON_SOLID_STEP;
  for (step=1;step<=steps;step++) {
    tried = PartWayOut(head, wanted, step, steps);
    if (!solid->solid_at(&tried, solid->context)) { continue; }
    return PartWayOut(head, wanted, max(step - THIRD_PERSON_WALL_GAP_STEPS, 0), steps);
  }
  return *wanted;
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
  vec head, wanted;

  head = TweenedHead(head_before, head_now, alpha);
  wanted = ThirdPersonCameraBehindHead(&head, view_rotation);
  return ThirdPersonCameraClearOfSolid(&head, &wanted, solid);
}

int ThirdPersonLeafIsSolid(uint16_t leaf) {
  int type, subtype;

  type = leaf & 7;
  subtype = (leaf >> 3) & 0x3F;
  if (type == THIRD_PERSON_LEAF_EVENT || type == THIRD_PERSON_LEAF_EVENT_TOO) { return 0; }
  if (type == THIRD_PERSON_LEAF_FLOOR) { return 1; }
  return subtype == 0 || subtype > THIRD_PERSON_LAST_EVENT_SUBTYPE;
}

/* the part of the line, from 0 at its start to 1 at its end, between one axis's two sides of a bound */
typedef struct {
  double enter;
  double leave;
} line_part;

static int NarrowToSides(line_part *part, int32_t low, int32_t high, int32_t from, int32_t to) {
  double along, at_low, at_high;

  along = (double)to - from;
  if (along == 0) { return low <= from && from <= high; }
  at_low = (low - (double)from) / along;
  at_high = (high - (double)from) / along;
  part->enter = max(part->enter, min(at_low, at_high));
  part->leave = min(part->leave, max(at_low, at_high));
  return part->enter <= part->leave;
}

int ThirdPersonBoundCrossesLine(const bound *b, const vec *from, const vec *to) {
  line_part part;

  part.enter = 0;
  part.leave = 1;
  return NarrowToSides(&part, b->p1.x, b->p2.x, from->x, to->x)
    && NarrowToSides(&part, b->p1.y, b->p2.y, from->y, to->y)
    && NarrowToSides(&part, b->p1.z, b->p2.z, from->z, to->z);
}
