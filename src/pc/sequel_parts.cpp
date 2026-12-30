/*
 * the crash 2 and 3 models not drawn as they're stored. see sequel_parts.h
 */
#include "sequel_parts.h"
#include <string.h>
#include <SDL2/SDL.h>
#include "entry_name.h"

#define FACING_MIDDLE 128 /* a facing's three numbers are this far above -1 to 1's -128 to 127 */
#define TOWARDS_LENGTH 8  /* SequelLitColour's direction's, about */
#define LIT_LEAST     90  /* of 255: how lit a face the light isn't on is */

static const sequel_change changes[] = {
  { "Cb1tG", 400, { 0, 0, 0 } }, /* polar, from under crash: his last vertex */
  { "Cry1G", SEQUEL_WHOLE, { 255, 70, 215 } }, /* the crystal, the colour its glow (Cry2G) is, and paler */
};

const sequel_change *SequelChange(eid_t model) {
  size_t i;

  for (i=0;i<sizeof(changes)/sizeof(changes[0]);i++) {
    if (EntryNameToEid(changes[i].model) == model) { return &changes[i]; }
  }
  return 0;
}

#define POLAR_STANDS       "Cb9tV" /* he gets up and walks before he stands still */
#define POLAR_STANDS_STILL 48

/* the frame an animation is centred by: its first, unless it only stands where it's shown later on */
int SequelCentredFrame(eid_t anim) {
  return anim == EntryNameToEid(POLAR_STANDS) ? POLAR_STANDS_STILL : 0;
}

/* crash spins as a whirlwind; 0 for any other */
eid_t SequelSpinModel(eid_t model) {
  return model == EntryNameToEid("Cr10G") ? EntryNameToEid("WiBlG") : 0;
}

static int IsBroken(const sequel_triangle *tri) {
  int k;

  for (k=0;k<3;k++) {
    if (tri->vertices[k] >= SEQUEL_FRAME_VERTICES_MAX) { return 1; }
  }
  return 0;
}

static int IsJoined(const sequel_triangle *tri, const uint8_t *in_part) {
  if (IsBroken(tri)) { return 0; }
  return in_part[tri->vertices[0]] || in_part[tri->vertices[1]] || in_part[tri->vertices[2]];
}

/* only the triangles joined to the vertex, through the vertices they share; returns how many are left */
int SequelKeepPart(sequel_triangle *tris, int count, int vertex) {
  static uint8_t in_part[SEQUEL_FRAME_VERTICES_MAX];
  int i, k, kept, grew;

  memset(in_part, 0, sizeof(in_part));
  in_part[vertex] = 1;
  do {
    for (i=0, grew=0;i<count;i++) {
      if (!IsJoined(&tris[i], in_part)) { continue; }
      for (k=0;k<3;k++) {
        grew |= !in_part[tris[i].vertices[k]];
        in_part[tris[i].vertices[k]] = 1;
      }
    }
  } while (grew);
  for (i=0, kept=0;i<count;i++) {
    if (IsJoined(&tris[i], in_part)) { tris[kept++] = tris[i]; }
  }
  return kept;
}

/* the colour of a face lit from above, in front and to one side */
void SequelLitColour(const uint8_t facing[3], const uint8_t light[3], uint8_t colour[3]) {
  static const int towards[3] = { 3, 5, 6 };
  int k, lit;

  for (k=0, lit=0;k<3;k++)
    lit += (facing[k] - FACING_MIDDLE) * towards[k];
  lit = LIT_LEAST + SDL_max(lit, 0) * (255 - LIT_LEAST) / (TOWARDS_LENGTH * FACING_MIDDLE);
  for (k=0;k<3;k++)
    colour[k] = light[k] * SDL_min(lit, 255) / 255;
}
