#include "dark_object_light.h"
#include "pc/math.h"

/* the light is this far above its holder; aimed at the holder himself, a platform he stood on was
   lit only side-on, and looked dark */
static const int32_t light_height = 800;
static const int32_t light_reach = 6000;

static int32_t DistanceToLight(vec object, vec light_holder) {
  int32_t x = (object.x - light_holder.x) >> 8;
  int32_t y = ((object.y - light_holder.y) >> 8) - light_height;
  int32_t z = (object.z - light_holder.z) >> 8;
  return max(msqrt((x * x) + (y * y) + (z * z)), 1);
}

static vec DirectionToLight(vec object, vec light_holder, int32_t distance) {
  vec direction;
  direction.x = ((light_holder.x - object.x) << 8) / distance;
  direction.y = ((light_holder.y + (light_height << 8) - object.y) << 8) / distance;
  direction.z = ((light_holder.z - object.z) << 8) / distance;
  return direction;
}

static int32_t LightTowards(int32_t direction, int32_t nearness, int32_t dark_dist) {
  return limit(((direction * nearness) >> 8) / dark_dist, -light_reach, light_reach);
}

vec DarkObjectLight(vec object, vec light_holder, int32_t dark_dist) {
  int32_t distance = DistanceToLight(object, light_holder);
  vec direction = DirectionToLight(object, light_holder, distance);
  int32_t nearness = light_reach - distance;
  if (nearness < 0) {
    direction.x = 0;
    direction.z = 0;
  }
  vec light;
  light.x = LightTowards(direction.x, nearness, dark_dist);
  light.y = LightTowards(direction.y, nearness, dark_dist);
  light.z = LightTowards(direction.z, nearness, dark_dist);
  return light;
}
