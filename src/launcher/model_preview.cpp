/*
 * the model picker's preview. see model_preview.h
 */
#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "model_preview.h"
#include "paths.h"
#include "pc/borrow.h"
#include "pc/preview.h"
#include "pc/sequel_convert.h"
#include "pc/gfx/texcopy.h"

#define PREVIEW_MODELS_MAX   4   /* a character's idle can play animations of its other models */
#define PREVIEW_TEXTURES_MAX 32  /* texture pages, each in a colour mode and palette */
#define PREVIEW_FRAME_MS     33  /* a game frame */
#define PREVIEW_TURN_MS      8000 /* a full turn */
#define PREVIEW_PAGE_HEIGHT  128
#define PREVIEW_FULL_TURN    0x1000
/* imgui.h's ImDrawCallback_ResetRenderState: cimgui.h hasn't it */
#define RESET_RENDER_STATE   (reinterpret_cast<ImDrawCallback>(-1))

static const char name_letters[] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_!";

typedef struct {
  preview_page key;
  GLuint texture;
  int width;
} page_texture;

static struct {
  player_model read_for;
  int tried;
  uint8_t *pages;
  size_t size;
  entry *anim;           /* the picked animation */
  entry *code;           /* a sprite's object code */
  gool_sprite_anim *sprite; /* the sprite, in code */
  entry *idle[STANDIN_RUN_MAX];
  standin_run run;       /* the idle's, 0 long for a model that stands still */
  char model[STANDIN_NAME_LENGTH+1];
  entry *models[PREVIEW_MODELS_MAX];
  int model_count;
  page_texture textures[PREVIEW_TEXTURES_MAX];
  int texture_count;
  preview_tri *tris;
  int tri_room, tri_count;
  preview_view view;
  ImVec2 at, extent;     /* where it's drawn, and how big, on screen */
} preview;

/* the game's own entry name encoding (NSStringToEID, NSEIDToString in ns.cpp, which the launcher doesn't link) */
static eid_t NameToEid(const char *name) {
  const char *letter;
  uint32_t eid;
  int i;

  eid = 0;
  for (i=0;i<STANDIN_NAME_LENGTH && name[i];i++) {
    letter = SDL_strchr(name_letters, name[i]);
    eid = (eid << 6) | (uint32_t)(letter ? letter - name_letters : 0);
  }
  return (eid << 1) | 1;
}

static void EidToName(eid_t eid, char name[STANDIN_NAME_LENGTH+1]) {
  int i;

  eid >>= 1;
  for (i=STANDIN_NAME_LENGTH-1;i>=0;i--) {
    name[i] = name_letters[eid & 63];
    eid >>= 6;
  }
  name[STANDIN_NAME_LENGTH] = 0;
}

static entry *Borrowed(eid_t eid) {
  entry *en;

  en = BorrowEntry(preview.pages, preview.size, eid);
  if (en) { BorrowItemsToPointers(en); }
  return en;
}

static svtx_frame *FrameOf(entry *anim, int idx) {
  return reinterpret_cast<svtx_frame*>(anim->items[idx]);
}

void ForgetModelPreview(void) {
  int i;

  for (i=0;i<preview.texture_count;i++)
    glDeleteTextures(1, &preview.textures[i].texture);
  for (i=0;i<preview.run.length;i++)
    free(preview.idle[i]);
  for (i=0;i<preview.model_count;i++)
    free(preview.models[i]);
  free(preview.anim);
  free(preview.code);
  free(preview.pages);
  free(preview.tris);
  memset(&preview, 0, sizeof(preview));
}

static void ForgetIdle(void) {
  int i;

  for (i=0;i<preview.run.length;i++)
    free(preview.idle[i]);
  preview.run.length = 0;
}

/* its idle's animations (StandInCharacterAnim), each with its frames; none if its level hasn't them all, as the game
   plays none then */
static void ReadIdle(void) {
  const char *anim;
  char name[STANDIN_NAME_LENGTH+1];
  entry *en;
  int i;

  for (i=0;i<STANDIN_RUN_MAX && (anim = StandInCharacterAnim(preview.model, STANDIN_MOVE_IDLE, i));i++) {
    StandInAnimName(anim, name);
    if (!(en = Borrowed(NameToEid(name))) || !StandInIsAnim(en)) {
      free(en);
      ForgetIdle();
      return;
    }
    preview.run.counts[i] = StandInAnimFrames(anim, en->item_count, &preview.run.firsts[i], &preview.run.steps[i]);
    preview.idle[i] = en;
    preview.run.length = i + 1;
  }
}

/* a sprite: one of its object's animations */
static int ReadSprite(const player_model *model) {
  entry *code;

  if (!(code = Borrowed(NameToEid(model->anim)))) { return 0; }
  preview.code = code;
  preview.sprite = StandInCodeSprite(code, model->sprite);
  return preview.sprite && preview.sprite->length;
}

/* a crash 1 level's pages, or a crash 2 or 3 one's converted (as the game converts them) */
static uint8_t *ReadPages(const char *repo, const player_model *model) {
  char nsd[PATH_MAX_LEN], nsf[PATH_MAX_LEN], name[32];

  if (StandInIsSequel(model)) {
    StandInSequelLevelPath(model, name, sizeof(name));
    JoinPath(nsf, sizeof(nsf), repo, name);
    return SequelReadConverted(nsf, model->game, NameToEid(model->anim), &preview.size);
  }
  SDL_snprintf(name, sizeof(name), "streams/s%07x.nsd", model->lid);
  JoinPath(nsd, sizeof(nsd), repo, name);
  SDL_snprintf(name, sizeof(name), "streams/s%07x.nsf", model->lid);
  JoinPath(nsf, sizeof(nsf), repo, name);
  return BorrowReadLevelPages(nsd, nsf, &preview.size);
}

static int Read(const char *repo, const player_model *model) {
  if (StandInIsCrash(model)) { return 0; }
  if (!(preview.pages = ReadPages(repo, model))) { return 0; }
  if (model->sprite != STANDIN_NO_SPRITE) { return ReadSprite(model); }
  if (!(preview.anim = Borrowed(NameToEid(model->anim)))) { return 0; }
  if (!StandInIsAnim(preview.anim)) { return 0; }
  EidToName(FrameOf(preview.anim, 0)->tgeo, preview.model);
  ReadIdle();
  return 1;
}

/* frame's model, read once, closed as the game closes it (StandInClosedModel: a crate has no back) */
static entry *ModelOf(const svtx_frame *frame) {
  entry *model, *closed;
  int i;

  for (i=0;i<preview.model_count;i++) {
    if (preview.models[i]->eid == frame->tgeo) { return preview.models[i]; }
  }
  if (preview.model_count == PREVIEW_MODELS_MAX) { return 0; }
  if (!(model = BorrowEntry(preview.pages, preview.size, frame->tgeo))) { return 0; }
  if ((closed = StandInClosedModel(model, frame))) {
    free(model);
    model = closed;
  }
  BorrowItemsToPointers(model);
  preview.models[preview.model_count++] = model;
  return model;
}

/* the frame shown now, and its animation: its idle's, played at its pace as the game plays an idle; else the picked
   one's first */
static svtx_frame *ShownFrame(entry **anim) {
  uint32_t frames;
  int item, step;

  if (!preview.run.length) {
    *anim = preview.anim;
    return FrameOf(preview.anim, 0);
  }
  frames = SDL_GetTicks() / PREVIEW_FRAME_MS / StandInModelPace(preview.model);
  item = StandInShownItem(STANDIN_MOVE_IDLE, 0, 1, &preview.run, frames, &step);
  *anim = preview.idle[step];
  return FrameOf(preview.idle[step], item);
}

/* a sprite's frame, a frame each game frame, as the game plays it */
static int SpriteTriangles(void) {
  int frame;

  if (preview.tri_room < 2) {
    free(preview.tris);
    preview.tris = static_cast<preview_tri*>(malloc(2 * sizeof(preview_tri)));
    preview.tri_room = preview.tris ? 2 : 0;
  }
  if (!preview.tri_room) { return 0; }
  frame = (int)(SDL_GetTicks() / PREVIEW_FRAME_MS % preview.sprite->length);
  preview.tri_count = PreviewSprite(&preview.sprite->texinfos[frame], preview.sprite->tpage, preview.tris);
  return 1;
}

static int Triangulate(void) {
  entry *model, *anim;
  tgeo_header *header;
  svtx_frame *frame;

  if (preview.sprite) { return SpriteTriangles(); }
  frame = ShownFrame(&anim);
  if (!(model = ModelOf(frame))) { return 0; }
  header = reinterpret_cast<tgeo_header*>(model->items[0]);
  if ((int)header->poly_count > preview.tri_room) {
    free(preview.tris);
    preview.tris = static_cast<preview_tri*>(malloc(header->poly_count * sizeof(preview_tri)));
    preview.tri_room = preview.tris ? (int)header->poly_count : 0;
  }
  preview.tri_count = PreviewTriangles(header, reinterpret_cast<tgeo_polygon*>(model->items[1]), frame,
    anim->type == STANDIN_COLOURED_ANIM_TYPE, preview.tris,
    preview.tri_room);
  return preview.tri_count > 0;
}

static int SamePage(const preview_page *a, const preview_page *b) {
  return a->tpage == b->tpage && a->color_mode == b->color_mode && a->clut_x == b->clut_x
    && a->clut_y == b->clut_y && a->semi_trans == b->semi_trans;
}

/* a texture page's pixels in a colour mode and palette, as a gl texture; 0 if the level hasn't the page */
static page_texture *TextureOf(const preview_page *key) {
  page_texture *texture;
  tpage *page;
  uint32_t *pixels;
  pnt2 clut;
  int i;

  for (i=0;i<preview.texture_count;i++) {
    if (SamePage(&preview.textures[i].key, key)) { return &preview.textures[i]; }
  }
  if (preview.texture_count == PREVIEW_TEXTURES_MAX) { return 0; }
  if (!(page = BorrowFindTexturePage(preview.pages, preview.size, key->tpage))) { return 0; }
  texture = &preview.textures[preview.texture_count];
  texture->key = *key;
  texture->width = 1024 >> key->color_mode;
  pixels = static_cast<uint32_t*>(malloc(texture->width * PREVIEW_PAGE_HEIGHT * sizeof(uint32_t)));
  if (!pixels) { return 0; }
  clut.x = key->clut_x;
  clut.y = key->clut_y;
  TextureCopy(reinterpret_cast<uint8_t*>(page), reinterpret_cast<uint8_t*>(pixels), 0, 0, 0, 0,
    &clut, 1, key->color_mode, key->semi_trans);
  glGenTextures(1, &texture->texture);
  glBindTexture(GL_TEXTURE_2D, texture->texture);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, texture->width, PREVIEW_PAGE_HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  free(pixels);
  preview.texture_count++;
  return texture;
}

/* textures, as the game's: 128 a texture's own colour (GL_RGB_SCALE 2), black see-through; an untextured
   polygon its colour as it is */
static void BeginDrawing(void) {
  ImGuiIO *io;
  float sx, sy, aspect;
  GLint x, y, w, h;

  io = igGetIO();
  sx = io->DisplayFramebufferScale.x;
  sy = io->DisplayFramebufferScale.y;
  x = (GLint)(preview.at.x * sx);
  y = (GLint)((io->DisplaySize.y - preview.at.y - preview.extent.y) * sy);
  w = (GLint)(preview.extent.x * sx);
  h = (GLint)(preview.extent.y * sy);
  glViewport(x, y, w, h);
  glScissor(x, y, w, h);
  glEnable(GL_SCISSOR_TEST);
  glClear(GL_DEPTH_BUFFER_BIT);
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);
  glEnable(GL_ALPHA_TEST);
  glAlphaFunc(GL_GREATER, 0);
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  aspect = preview.extent.y > 0 ? preview.extent.x / preview.extent.y : 1;
  glOrtho(-aspect, aspect, -1, 1, -2, 2);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
  glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
  glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, 2.0f);
}

static void EndDrawing(void) {
  glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, 1.0f);
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
  glDisable(GL_ALPHA_TEST);
  glDisable(GL_DEPTH_TEST);
}

static void DrawTriangle(const preview_tri *tri, uint32_t turn, uint32_t lean) {
  page_texture *texture;
  float at[3];
  int k;

  texture = tri->textured ? TextureOf(&tri->page) : 0;
  if (texture) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture->texture);
  } else {
    glDisable(GL_TEXTURE_2D);
  }
  glBegin(GL_TRIANGLES);
  for (k=0;k<3;k++) {
    if (texture)
      glTexCoord2f(tri->uv[k][0] / texture->width, tri->uv[k][1] / PREVIEW_PAGE_HEIGHT);
    glColor4ub(tri->rgb[k][0], tri->rgb[k][1], tri->rgb[k][2], 255);
    PreviewViewPoint(&preview.view, tri->pos[k], turn, lean, at);
    glVertex3f(at[0], at[1], at[2]);
  }
  glEnd();
}

static void DrawCallback(const ImDrawList *list, const ImDrawCmd *cmd) {
  uint32_t turn, lean;
  int i;

  turn = (uint32_t)((uint64_t)SDL_GetTicks() * PREVIEW_FULL_TURN / PREVIEW_TURN_MS) + StandInModelTurn(preview.model);
  lean = PREVIEW_LEAN;
  if (preview.sprite) { turn = lean = 0; } /* a sprite faces the camera */
  BeginDrawing();
  for (i=0;i<preview.tri_count;i++)
    DrawTriangle(&preview.tris[i], turn, lean);
  EndDrawing();
}

/* tried once for each model picked: one that can't be read is left blank until the popup opens again */
static void ReadPreview(const char *repo, const player_model *model) {
  ForgetModelPreview();
  if (!Read(repo, model))
    ForgetModelPreview();
  else if (Triangulate())
    preview.view = PreviewFit(preview.tris, preview.tri_count);
  preview.tried = 1;
  preview.read_for = *model;
}

/* the picked model, height tall and as wide as there's room for, read again when it changes */
static void AddDrawCallbacks(void) {
  ImDrawList *list;

  if ((!preview.anim && !preview.sprite) || !Triangulate()) { return; }
  list = igGetWindowDrawList();
  ImDrawList_AddCallback(list, DrawCallback, 0);
  ImDrawList_AddCallback(list, RESET_RENDER_STATE, 0);
}

/*
 * in a child window of its own: a popup's draw list ending on these callbacks (anything below them clipped, as the
 * popup grows to fit the preview) fails imgui's check as it dims the screen behind the popup
 */
void DrawModelPreview(const char *repo, const player_model *model, float height) {
  ImVec2 room;

  if (!preview.tried || !StandInModelsEqual(&preview.read_for, model))
    ReadPreview(repo, model);
  igBeginChild_Str("##model_preview", (ImVec2){0, height}, false,
    ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
  igGetContentRegionAvail(&room);
  igGetCursorScreenPos(&preview.at);
  preview.extent.x = room.x;
  preview.extent.y = height;
  igDummy(preview.extent);
  AddDrawCallbacks();
  igEndChild();
}
