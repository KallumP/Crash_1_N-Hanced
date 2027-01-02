#include "globals.h"
#include "ns.h"
#include "slst.h"
#include "pc/gem_object.h"
#include "pc/reach.h"
#include "pc/firstperson.h"
#include "level.h"

#include "formats/svtx.h"
#include "formats/cvtx.h"
#include "formats/tgeo.h"
#include "formats/wgeo.h"
#include "formats/slst.h"

static inline void GfxFillMatrix(mat16 *m, uint16_t val) {
  m->m[0][0]=val;m->m[0][1]=val;m->m[0][2]=val;
  m->m[1][0]=val;m->m[1][1]=val;m->m[1][2]=val;
  m->m[2][0]=val;m->m[2][1]=val;m->m[2][2]=val;
}

static inline void GfxCopyMatrix(mat16 *m_s, mat16 *m_d) {
  int i;
  for (i=0;i<9;i++)
    reinterpret_cast<uint16_t*>((m_d)->m)[i]=reinterpret_cast<uint16_t*>((m_s)->m)[i];
}

#include "pc/gfx/pcgfx.h"
#include "pc/gfx/soft.h"
#include "pc/gfx/tex.h"
#include "pc/gfx/gl.h"
#include "pc/gfx/ripple.h"
#include "pc/gfx/uvmap.h"
#include "pc/hud_characters.h"
#include "pc/shadow_depth.h"
#include "pc/coop.h"
#include "pc/titlestate.h"
#include "pc/dark_object_light.h"
/* last: <cmath>, which the headers above include, can't be read once sin and cos are its macros */
#include "math.h"
extern sw_transform_struct params;

static rgb Rgb8To32(rgb8 c) {
  rgb res;
  res.r = c.r*16843009;
  res.g = c.g*16843009;
  res.b = c.b*16843009;
  return res;
}

static rgba Rgb8ToA32(rgb8 c) {
  rgba res;
  res.r = c.r*16843009;
  res.g = c.g*16843009;
  res.b = c.b*16843009;
  res.a = ~0;
  return res;
}

/* .data */
vec v_zero = { 0, 0, 0 };

/* .bss */
mat16 mn_trans;        /* 8005726C */
mat16 mn_cam_rot;      /* 800577C4 */
mat16 ms_cam_rot;      /* 800577E4 */
mat16 ms_cam_rot2;     /* 80057804 */
mat16 mn_rot;          /* 80057824 */
mat16 ms_rot;          /* 80057844 */
cam_state cam;         /* 80057864 */
cam_state cam_prev;    /* 80057888 */
uint32_t unk_800578AC; /* 800578AC */
vec16 unk_800578B0;    /* 800578B0 */
vec unk_800578B8;      /* 800578B8 */
vec v_unk2;            /* 800578C4 */
uint32_t screen_proj;  /* 800578D0 */
mat16 mn_color;        /* 800578D4 */
mat16 mn_light;        /* 800578F4 */
int32_t tri_wave[16];  /* 800567B8 */

extern int32_t cam_rot_xz;
extern ang cam_rot_after;
extern vec cam_rot_xz_dir;

extern rgb far_color1;
extern int32_t far_t1;
extern rgb far_color2;
extern int32_t far_t2;
extern int dark_shamt_add;
extern int dark_shamt_sub;
extern int dark_amb_fx0;
extern int dark_amb_fx1;
extern int32_t dark_dist;
extern int32_t ripple_speed;
extern int32_t ripple_period;
extern vec dark_illum;

extern int frames_elapsed;
extern int draw_count;

extern int paused;
extern ns_struct ns;
extern gool_object *crash;
extern lid_t cur_lid;
extern entry *cur_zone;

//----- (8001767C) --------------------------------------------------------
int TgeoOnLoad(entry *tgeo) {
  tgeo_header *header;
  tgeo_texinfo *info;
  uint8_t *info_p;
  int i;

  header = reinterpret_cast<tgeo_header*>(tgeo->items[0]);
  info_p = reinterpret_cast<uint8_t*>(header->texinfos);
  if (cur_lid != LID_TITLE && cur_lid != LID_INTRO) {
    for (i=0;i<header->texinfo_count;i++) {
      info = reinterpret_cast<tgeo_texinfo*>(info_p);
      if (info->type == 1 && (info->tpage & 1))
        info->tpage = (uint32_t)NSProbe(info->tpage); /* TODO: union? */
      info_p += info->type == 1 ? sizeof(tgeo_texinfo) : sizeof(tgeo_colinfo);
    }
  }
  else {
    for (i=0;i<header->texinfo_count;i++) {
      info = reinterpret_cast<tgeo_texinfo*>(info_p);
      if (info->type == 1 && (info->tpage & 1))
        NSOpen(&info->tpage, 0, 1); /* TODO: union? */
      info_p += info->type == 1 ? sizeof(tgeo_texinfo) : sizeof(tgeo_colinfo);
    }
  }
  return SUCCESS;
}

inline static int GfxScreenProj(int fov) {
  switch (fov) {
  case 30: return 960;
  case 37: return 800;
  case 55: return 500;
  case 60: return 460;
  case 90: return 288;
  }
  return 0;
}

//----- (80017790) --------------------------------------------------------
void GfxInitMatrices() {
  GfxResetCam(&cam_trans);
  GfxFillMatrix(&mn_color, 512);
  GfxSetScreenProj(GfxScreenProj(ns.ldat->fov));
  params.screen.x = 0;
  params.screen.y = 0;
  params.far_color.r = 0;
  params.far_color.g = 0;
  params.far_color.b = 0;
  GfxCopyMatrix(&params.m_color, &mn_color);
  mn_trans.t.x = 0;
  mn_trans.t.y = 0;
  mn_trans.t.z = 0;
  unk_800578B0.x = 0;
  unk_800578B0.y = 0;
  unk_800578B0.z = 4096;
  v_unk2.x = 0;
  v_unk2.y = 0;
  v_unk2.z = 0;
  cam_trans.x = 0;
  cam_trans.y = 0;
  cam_trans.z = 128000;
  cam_rot.y = 0;
  cam_rot.x = 0;
  cam_rot.z = 0;
  cam_trans_prev.x = 0;
  cam_trans_prev.y = 921600;
  cam_trans_prev.z = 6144000;
  unk_800578AC = 0;
  screen_ro.x = 0;
  screen_ro.y = 0;
}

/* the projection distance everything is drawn with from now: a level starts with its own, by its fov */
void GfxSetScreenProj(uint32_t proj) {
  screen_proj = proj;
  params.screen_proj = proj;
}

uint32_t GfxGetScreenProj() {
  return screen_proj;
}

//----- (80017A14) --------------------------------------------------------
void GfxUpdateMatrices() {
  int16_t s, c;
  mat16 m1;
  vec trans;
  mat16_t m, mb;
  zone_header *header;
  rgb8 far_color;
  int32_t y_offs;

  s=sin(-cam_rot.z);
  c=cos(-cam_rot.z);
  m[0][0]=c;m[0][1]=-s;m[0][2]=     0;
  m[1][0]=s;m[1][1]= c;m[1][2]=     0;
  m[2][0]=0;m[2][1]= 0;m[2][2]=0x1000;
  GfxCopyMatrix(reinterpret_cast<mat16*>(m), &mn_cam_rot);
  s=sin(-cam_rot.y);
  c=cos(-cam_rot.y);
  m[0][0]=0x1000;m[0][1]=0;m[0][2]= 0;
  m[1][0]=     0;m[1][1]=c;m[1][2]=-s;
  m[2][0]=     0;m[2][1]=s;m[2][2]= c;
  GfxCopyMatrix(reinterpret_cast<mat16*>(m), &m1);
  SwMulMatrix(&mn_cam_rot, &m1);
  s = sin(-cam_rot.x);
  c = cos(-cam_rot.x);
  m[0][0]= c;m[0][1]=     0;m[0][2]=s;
  m[1][0]= 0;m[1][1]=0x1000;m[1][2]=0;
  m[2][0]=-s;m[2][1]=     0;m[2][2]=c;
  GfxCopyMatrix(reinterpret_cast<mat16*>(m), &m1);
  SwMulMatrix(&mn_cam_rot, &m1);
  header = reinterpret_cast<zone_header*>(cur_zone->items[0]);
  far_color = header->far_color;
  params.far_color = far_color;
  trans.x = cam_trans.x >> 8;
  trans.y = cam_trans.y >> 8;
  trans.z = cam_trans.z >> 8;
  mn_cam_rot.t = trans;
  /* 5/8 scaled y */
  GfxCopyMatrix(&mn_cam_rot, reinterpret_cast<mat16*>(m));
  mb[0][0]=        m[0][0];mb[0][1]=        m[0][1];mb[0][2]=        m[0][2];
  mb[1][0]=(-5*m[1][0])>>3;mb[1][1]=(-5*m[1][1])>>3;mb[1][2]=(-5*m[1][2])>>3;
  mb[2][0]=       -m[2][0];mb[2][1]=       -m[2][1];mb[2][2]=       -m[2][2];
  GfxCopyMatrix(reinterpret_cast<mat16*>(mb), &ms_cam_rot);
  GfxCopyMatrix(&ms_cam_rot, &ms_cam_rot2);
  if (header->flags & 0x1000) {
    /* linearly ramp cam up and down approx. every 4 seconds or 128 draws */
    y_offs = abs(frames_elapsed % 128 - 64)*800;
    cam_trans_prev.y = y_offs + 901600;
    s = sin(125);
    c = cos(125);
    m[0][0]=0x1000;m[0][1]=0;m[0][2]= 0;
    m[1][0]=     0;m[1][1]=c;m[1][2]=-s;
    m[2][0]=     0;m[2][1]=s;m[2][2]= c;
    GfxCopyMatrix(reinterpret_cast<mat16*>(m), &mn_rot);
    /*
    mb=&ms_rot.m;
    mb[0][0]=0x1000;mb[0][1]=              0;mb[0][2]=              0;
    mb[1][0]=     0;mb[1][1]=(-5*m[1][1])>>3;mb[1][2]=(-5*m[1][2])>>3;
    mb[2][0]=     0;mb[2][1]=             -s;                      -c;
    */
    m[0][0]=0x1000;m[0][1]=        0;m[0][2]=       0;
    m[1][0]=     0;m[1][1]=(-5*c)>>3;m[1][2]=(5*s)>>3;
    m[2][0]=     0;m[2][1]=       -s;m[2][2]=      -c;
    GfxCopyMatrix(reinterpret_cast<mat16*>(m), &ms_rot);
  }
  else {
    mn_rot = mn_cam_rot;
    ms_rot = ms_cam_rot;
  }
  params.screen.x = screen_ro.x;
  params.screen.y = screen_ro.y + (screen_shake >> 8);
  y_offs = screen_shake >> 8;
  screen_shake = (y_offs ? y_offs < 0 ? ~y_offs : 1-y_offs : 0) << 8;
  /* what the level's objects are told is the game's own camera, wherever the frame is drawn from */
  cam_trans_ro = FirstPersonGameOwnCamera()->trans; /* 80061920 */
  cam_rot_ro = FirstPersonGameOwnCamera()->rot;     /* 8006192C */
  if (header->flags & 0x1000)
    cam_rot_xz = 0;
  else {
    cam_trans_prev = cam_trans;
    cam_rot_xz = cam_rot_after.x & 0xFFF;
  }
  cam_rot_xz_ro = cam_rot_xz; /* 800618C8 */
  cam_rot_xz_dir.x = sin(cam_rot_xz) >> 4;
  cam_rot_xz_dir.y = 0;
  cam_rot_xz_dir.z = cos(cam_rot_xz) >> 4;
  GfxLoadWorlds(header);
}

//----- (800180A0) --------------------------------------------------------
void GfxResetCam(vec *trans) {
  ang *rot;
  vec *scale;

  rot=reinterpret_cast<ang*>(trans+1);
  scale=trans+2;
  trans->x=     0;trans->y=     0;trans->z=     0;
  rot->x=       0;rot->y=       0;rot->z=       0;
  scale->x=0x1000;scale->y=0x1000;scale->z=0x1000;
}

// not a separate func
static inline int GfxCalcObjectZoneMatrices(
  gool_object *obj,
  int flag,
  int *zdist,
  vec *r_trans) {
  zone_header *header;
  gool_colors *colors;
  int i,z,val,far;
  int cdist;
  vec trans,cdir;

  header=reinterpret_cast<zone_header*>(cur_zone->items[0]);
  far=header->visibility_depth>>8;
  colors=&obj->colors;
  switch (header->unknown_a) { /* TODO: rename 'unknown_a' to 'shader'? */
  case 2:
    z=max((r_trans->z-dword_800618B8)*8, 0);
    if (z > 0x7FFF) { return 0; }
    /* TODO: add calculated z value to 'ambient' zone colors (at 0x318) */
    for (i=0;i<12;i++) {
      val=header->object_colors.l[i];
      val=min(z+val, 0x7FFF);
      colors->l[i]=val;
    }
    for (i=0;i<12;i++) {
      val=header->object_colors.c[i];
      val=min(z+val, 0x1000);
      colors->c[i]=val;
    }
    break;
  case 3:
    if (flag) {
      z=max((r_trans->z-dword_800618B8)/4, 0);
      if (z > 28000) { return 0; }
      for (i=0;i<24;i++) {
        val=header->object_colors.a[i];
        val=max(val-z, 0);
        colors->a[i]=val;
      }
    }
    else {
      z=limit((r_trans->z-dword_800618B8)/200, 0, 8);
      *zdist=z;
    }
    break;
  case 4:
    if (pause_obj)
      trans=pause_obj->vectors.trans;
    else
      trans=players[0]->vectors.trans; /* TODO: player? or crash? */
    colors->color.r = 0;
    colors->color.g = 0;
    colors->color.b = 0;
    colors->light_mat.v[0].x = 0;
    colors->light_mat.v[0].y = 0;
    colors->light_mat.v[0].z = 0;
    colors->light_mat.v[1].x = 0;
    colors->light_mat.v[1].y = 0;
    colors->light_mat.v[1].z = 0;
    colors->light_mat.v[2].x = 0;
    colors->light_mat.v[2].y = 0;
    colors->light_mat.v[2].z = 0;
    dark_dist=max(dark_dist, 1);
    cdir=DarkObjectLight(obj->vectors.trans, trans, dark_dist);
    colors->l[0]=cdir.x;colors->l[1]=cdir.y;colors->l[2]=cdir.z;
    colors->l[3]=cdir.x;colors->l[4]=cdir.y;colors->l[5]=cdir.z;
    colors->l[6]=cdir.x;colors->l[7]=cdir.y;colors->l[8]=cdir.z;
    cdist=sqrt((cdir.x*cdir.x)+(cdir.y*cdir.y)+(cdir.z*cdir.z));
    val=cdist/32;
    colors->color.r=val;
    colors->color.g=val;
    colors->color.b=val;
    break;
  }
  return 1;
}

/* seen through the eye (firstperson.h), things are nearer than the game's own camera has them */
static int32_t GfxNearestObjectDepth() {
  if (FirstPersonGameManuallyControlledCamera()) { return params.near_clip; }
  return screen_proj;
}

/* whether obj, z deep in front of the camera, is drawn there: as GfxCalcObjectMatrices decides */
int GfxDrawsObjectAtDepth(gool_object *obj, int32_t z) {
  if (cur_display_flags & 0x10000) { return 1; }
  if (ReachHidesObject(ns.ldat->lid, terrain_reach, z)) { return 0; }
  if (obj->process.status_b & GOOL_FLAG_DRAWN_HOWEVER_NEAR) { return 1; }
  return GfxNearestObjectDepth() < z;
}

//----- (800180CC) --------------------------------------------------------
int GfxCalcObjectMatrices(svtx_frame *frame, tgeo_header *t_header,
  gool_object *obj, int flag, int32_t *zdist) {
  gool_vectors *vectors;
  gool_colors *colors;
  zone_header *header;
  mat16 m_trans;
  bound2 extents;
  vec u_trans, *r_trans, s_trans, *col;
  int far, code;
  uint32_t status_b;

  r_trans=&m_trans.t;
  vectors=&obj->vectors;
  colors=&obj->colors;
  if (zdist)
    *zdist = 0;
  u_trans.x = (vectors->trans.x - cam_trans_prev.x) >> 8;
  u_trans.y = (vectors->trans.y - cam_trans_prev.y) >> 8;
  u_trans.z = (vectors->trans.z - cam_trans_prev.z) >> 8;
  SwRotTrans(&u_trans, r_trans, &mn_trans.t, &ms_rot);
  if (!(cur_display_flags & 0x10000)) {
    header=reinterpret_cast<zone_header*>(cur_zone->items[0]);
    far=header->visibility_depth>>8;
    //if (r_trans->z > (far?far:12000)) { return 0; }
    if (ReachHidesObject(ns.ldat->lid, terrain_reach, r_trans->z)) { return 0; }
    status_b = obj->process.status_b;
    colors = &obj->colors;
    if ((status_b & GOOL_FLAG_DRAWN_HOWEVER_NEAR) == 0) {
      if (GfxNearestObjectDepth() >= r_trans->z) { return 0; }
      if ((status_b & 0x80000000) == 0) {
        if (r_trans->z == 0) { return 0; }
        s_trans.x=((int32_t)screen_proj*r_trans->x)/r_trans->z;
        s_trans.y=((int32_t)screen_proj*r_trans->y)/r_trans->z;
        //if (abs(s_trans.x)  > 316) { return 0; }
        //if ((s_trans.y+138) > 326) { return 0; }
      }
      else {
        /* weird code in original impl would set col to &frame->col
           for either branch of a check of a4 */
        col=reinterpret_cast<vec*>(&frame->col_x);
        SwProjectBound(&obj->collision_box, col, &vectors->trans, &cam_trans_prev, &extents);
        //if (extents.p1.x < -256 && extents.p2.x < -256) { return 0; }
        //if (extents.p1.x >  256 && extents.p2.x >  256) { return 0; }
        //if (extents.p1.y < -108 && extents.p2.y < -108) { return 0; }
        //if (extents.p1.y >  108 && extents.p2.y >  108) { return 0; }
      }
    }
    if (!CoopIsPlayer(obj) && !(status_b & GOOL_FLAG_KEEPS_COLORS)) {
      if (!GfxCalcObjectZoneMatrices(obj, flag, zdist, r_trans))
        return 0;
    }
  }
  if (flag)
    SwCalcObjectMatrices(&mn_rot, t_header, vectors, colors, &params);
  else
    SwCalcObjectRotMatrix(&mn_rot, t_header, vectors, &params);
  params.trans = m_trans.t;
  return 1;
}

static int GfxIsSunkShadow(gool_object *obj) {
  if (!obj->global) { return 0; }
  return ShadowIsSunk(NSEIDToString(obj->global->eid), ns.ldat->lid == LID_TEST && NSHasCustomLevel());
}

//----- (80018964) --------------------------------------------------------
void GfxTransformSvtx(svtx_frame *frame, void *ot, gool_object *obj) {
  GfxTransformSvtxInOutfit(frame, ot, obj, CoopPlayerOutfit(obj));
}

void GfxTransformSvtxInOutfit(svtx_frame *frame, void *ot, gool_object *obj, const crash_outfit *outfit) {
  entry *tgeo; // $s2
  tgeo_header *header; // $s3
  tgeo_polygon *polys;
  void **prims_tail;
  int res; // $v0

  tgeo = NSLookup(&frame->tgeo);
  header = reinterpret_cast<tgeo_header*>(tgeo->items[0]);
  polys = reinterpret_cast<tgeo_polygon*>(tgeo->items[1]);
  res = GfxCalcObjectMatrices(frame, header, obj, 1, 0);
  if (res) {
    prims_tail = GLGetPrimsTail();
    params.outfit = outfit;
    params.is_sunk_shadow = GfxIsSunkShadow(obj);
    params.camera_height = (cam_trans_prev.y - obj->trans.y) >> 8;
    SwTransformSvtx(
      frame,
      ot,
      polys,
      header,
      obj->scale.x,
      obj->size + 0x800-(screen_proj/2),
      prims_tail,
      reinterpret_cast<const rect28*>(uv_map),
      0, /* orig passes 0 (sort by sum of vert zs) */
      &params);
  }
}

//----- (80018A40) --------------------------------------------------------
void GfxTransformCvtx(cvtx_frame *frame, void *ot, gool_object *obj) {
  GfxTransformCvtxInOutfit(frame, ot, obj, 0);
}

/* a coloured model is only crash in an outfit if he's crash 2's */
void GfxTransformCvtxInOutfit(cvtx_frame *frame, void *ot, gool_object *obj, const crash_outfit *outfit) {
  entry *tgeo; // $s3
  zone_header *z_header;
  tgeo_header *header; // $s2
  tgeo_polygon *polys;
  void **prims_tail; // $v0
  int res, z_dist; // $v0

  tgeo = NSLookup(&frame->tgeo);
  header = reinterpret_cast<tgeo_header*>(tgeo->items[0]);
  polys = reinterpret_cast<tgeo_polygon*>(tgeo->items[1]);
  z_dist = 0;
  if (obj->status_b & 0x200) {
    z_header = reinterpret_cast<zone_header*>(cur_zone->items[0]);
    res = SwCalcSpriteRotMatrix(
      &obj->vectors,
      reinterpret_cast<gool_vectors*>(&cam_trans_prev),
      1,
      0,
      &ms_rot,
      screen_proj,
      z_header->visibility_depth >> 8,
      &params);
  }
  else
    res = GfxCalcObjectMatrices(reinterpret_cast<svtx_frame*>(frame), header, obj, 0, &z_dist);
  if (res) {
    prims_tail = GLGetPrimsTail();
    params.outfit = outfit;
    params.cvtx_is_gem = ExecIsGems(reinterpret_cast<gool_header*>(obj->global->items[0]));
    SwTransformCvtx(
      frame,
      ot,
      polys,
      header,
      obj->scale.x,
      obj->size + 0x800 - (screen_proj/2),
      prims_tail,
      reinterpret_cast<const rect28*>(uv_map),
      z_dist,
      &params);
    params.cvtx_is_gem = 0;
  }
}


//----- (80018B98) --------------------------------------------------------
void GfxTransformFragment(gool_frag *frag, int32_t z, eid_t tpag,
  bound2 *bound, void *ot) {
  /* transform ll, lr, and ul rect verts */
  poly4i *prim, *next;
  vec verts[4], r_verts[4];
  fvec uvs[4]; /* corners */
  texinfo info;
  uint32_t z_sum, z_dist;
  void **prims_tail;
  int i, tinf_idx, z_idx, texid;

  verts[2].x=bound->p1.x;verts[2].y=bound->p1.y;
  verts[3].x=bound->p2.x;verts[3].y=bound->p1.y;
  verts[0].x=bound->p1.x;verts[0].y=bound->p2.y;
  verts[1].x=bound->p2.x;verts[1].y=bound->p2.y;
  for (i=0;i<4;i++) {
    verts[i].z = 0;
#ifdef CFLAGS_GFX_SW_PERSP
    SwRotTransPers(&verts[i], &r_verts[i], &params.trans, &params.m_rot,
      &params.screen, screen_proj);
#else
    SwRotTrans(&verts[i], &r_verts[i], &params.trans, &params.m_rot);
#endif
  }
  // if (_$A2 < 0) { return 0; } /* return on fail */ // TODO!
  prims_tail=GLGetPrimsTail();
  prim=static_cast<poly4i*>(*prims_tail);
  TexinfoSetColinfo(&info, &frag->texinfo);
  TexinfoSetRgninfo(&info, &frag->texinfo.rgninfos[0]);
  info.tpage = tpag;
  texid=TextureLoad(&info, &uvs);
  for (i=0;i<4;i++) {
    prim->verts[i]=r_verts[i];
    /*prim->colors[i]=info->rgb;*/
    prim->colors[i]=Rgb8ToA32(info.rgb);
    prim->uvs[i]=uvs[i];
  }
  prim->texid=texid;
  prim->flags=info.semi_trans;
  z_sum=prim->verts[0].z+prim->verts[1].z+prim->verts[2].z;
  z_dist=z+(0x800-screen_proj/2); /* far??? */
  z_idx=z_dist-(z_sum/32);
  z_idx=limit(z_idx, 0, 0x7FF);
  next=static_cast<poly4i**>(ot)[z_idx];
  prim->next=next;
  prim->type=2;
  static_cast<poly4i**>(ot)[z_idx]=prim;
  *prims_tail+=sizeof(poly4i);
}

/* a font char's corners on screen, from its bound (split out of GfxTransformFontChar) */
static void GfxFontCharVerts(bound2 *bound, vec *r_verts) {
  vec verts[4];
  int i;

  verts[2].x=bound->p1.x;verts[2].y=bound->p1.y;
  verts[3].x=bound->p2.x;verts[3].y=bound->p1.y;
  verts[0].x=bound->p1.x;verts[0].y=bound->p2.y;
  verts[1].x=bound->p2.x;verts[1].y=bound->p2.y;
  for (i=0;i<4;i++) {
    verts[i].z = 0;
#ifdef CFLAGS_GFX_SW_PERSP
    SwRotTransPers(&verts[i], &r_verts[i], &params.trans, &params.m_rot,
      &params.screen, screen_proj);
#else
    SwRotTrans(&verts[i], &r_verts[i], &params.trans, &params.m_rot);
#endif
  }
  // if (_$T0 < 0) { return 0; } /* return on fail */ // TODO!
}

/* add a font char's quad to the ot (split out of GfxTransformFontChar) */
static void GfxAddFontCharPrim(gool_object *obj, texinfo *info, vec *r_verts,
  fvec *uvs, int texid, int32_t z, void *ot, int gouraud) {
  poly4i *prim, *next;
  rgb8 rgb;
  int32_t z_sum, z_dist;
  void **prims_tail;
  int i, z_idx;

  prims_tail=GLGetPrimsTail();
  prim=static_cast<poly4i*>(*prims_tail);
  for (i=0;i<4;i++) {
    prim->verts[i]=r_verts[i];
    if (gouraud) {
      rgb.r = (info->r*obj->vert_colors[i].r)>>8;
      rgb.g = (info->g*obj->vert_colors[i].g)>>8;
      rgb.b = (info->b*obj->vert_colors[i].b)>>8;
      prim->colors[i]=Rgb8ToA32(rgb);
    }
    else {
      // prim->colors[i]=info.rgb;
      prim->colors[i]=Rgb8ToA32(info->rgb);
    }
    prim->uvs[i]=uvs[i];
  }
  prim->texid=texid;
  prim->flags=info->semi_trans;
  z_sum=prim->verts[0].z+prim->verts[1].z+prim->verts[2].z;
  z_dist=z+(0x800-screen_proj/2); /* far??? */
  z_idx=z_dist-(z_sum/32);
  z_idx=limit(z_idx, 0, 0x7FF);
  next=static_cast<poly4i**>(ot)[z_idx];
  prim->next=next;
  prim->type=2;
  static_cast<poly4i**>(ot)[z_idx]=prim;
  *prims_tail+=sizeof(poly4i);
}

//----- (80018DBC) --------------------------------------------------------
void GfxTransformFontChar(gool_object *obj, gool_glyph *glyph, int32_t z,
  eid_t tpag, bound2 *bound, void *ot, int gouraud) {
  vec r_verts[4];
  fvec uvs[4];
  texinfo info;
  int texid;

  GfxFontCharVerts(bound, r_verts);
  TexinfoSetColinfo(&info, &glyph->texinfo);
  TexinfoSetRgninfo(&info, &glyph->texinfo.rgninfos[0]);
  info.tpage = tpag;
  texid=TextureLoad(&info, &uvs);
  GfxAddFontCharPrim(obj, &info, r_verts, uvs, texid, z, ot, gouraud);
}

typedef struct {
  char c;
  int width;
  void (*image_of)(uint8_t *rgba);
  int texid;
} font_made_char;

/* a made character's texture (hud_characters.h), made the first time it's drawn */
static int GfxMadeCharTexture(char c) {
  static font_made_char made_chars[] = {
    { '/', SLASH_WIDTH, SlashImage }, { ':', DOTS_WIDTH, ColonImage }, { '.', DOTS_WIDTH, PointImage }
  };
  const int widest = SLASH_WIDTH;
  static uint8_t rgba[widest*HUD_CHARACTER_HEIGHT*4];
  dim2 dim;

  for (font_made_char &made : made_chars) {
    if (made.c != c) { continue; }
    if (made.texid) { return made.texid; }
    made.image_of(rgba);
    dim.w = made.width;
    dim.h = HUD_CHARACTER_HEIGHT;
    made.texid = GLCreateTexture(dim, rgba);
    return made.texid;
  }
  return 0;
}

/*
 * a '/', ':' or '.' for a font with none (the hud's digits), in bound, drawn
 * in like_glyph's colours, so it matches the font
 */
void GfxTransformFontMadeChar(gool_object *obj, char c, gool_glyph *like_glyph, int32_t z,
  bound2 *bound, void *ot, int gouraud) {
  vec r_verts[4];
  fvec uvs[4] = { { .x = 0, .y = 0 }, { .x = 1, .y = 0 }, { .x = 0, .y = 1 }, { .x = 1, .y = 1 } };
  texinfo info;

  GfxFontCharVerts(bound, r_verts);
  TexinfoSetColinfo(&info, &like_glyph->texinfo);
  GfxAddFontCharPrim(obj, &info, r_verts, uvs, GfxMadeCharTexture(c), z, ot, gouraud);
}


//----- (80019144) --------------------------------------------------------
void GfxTransform(vec *in, mat16 *mat, vec *out) {
#define m mat->m
  out->x=((int64_t)m[0][0]*in->x+m[0][1]*in->y+m[0][2]*in->z)>>12;
  out->y=((int64_t)m[1][0]*in->x+m[1][1]*in->y+m[1][2]*in->z)>>12;
  out->z=((int64_t)m[2][0]*in->x+m[2][1]*in->y+m[2][2]*in->z)>>12;
#undef m
}

/* split out of GfxLoadWorlds (pc) */
void GfxPlaceWorld(zone_world *world, wgeo_header *w_header) {
  vec trans;
  int i;

  if (w_header->is_backdrop) {
    world->trans.x=0;
    world->trans.y=0;
    world->trans.z=0;
  }
  else {
    trans.x=w_header->trans_x-(cam_trans.x>>8);
    trans.y=w_header->trans_y-(cam_trans.y>>8);
    trans.z=w_header->trans_z-(cam_trans.z>>8);
    world->trans.x=(ms_cam_rot.m[0][0]*trans.x+ms_cam_rot.m[0][1]*trans.y+ms_cam_rot.m[0][2]*trans.z)>>12;
    world->trans.y=(ms_cam_rot.m[1][0]*trans.x+ms_cam_rot.m[1][1]*trans.y+ms_cam_rot.m[1][2]*trans.z)>>12;
    world->trans.z=(ms_cam_rot.m[2][0]*trans.x+ms_cam_rot.m[2][1]*trans.y+ms_cam_rot.m[2][2]*trans.z)>>12;
  }
  world->header=w_header;
  world->texinfos=w_header->texinfos;
  for (i=0;i<w_header->tpag_count;i++)
    NSLookup(&w_header->tpags[i]);
}

//----- (80018964) --------------------------------------------------------
void GfxLoadWorlds(zone_header *header) {
  zone_world *world;
  entry *wgeo;
  int i;

  for (i=0;i<header->world_count;i++) {
    world=&header->worlds[i];
    wgeo=NSLookup(&world->eid);
    if (ISERRORCODE(wgeo)) { continue; }
    world->polygons=reinterpret_cast<wgeo_polygon*>(wgeo->items[1]);
    world->vertices=reinterpret_cast<wgeo_vertex*>(wgeo->items[2]);
    GfxPlaceWorld(world, reinterpret_cast<wgeo_header*>(wgeo->items[0]));
  }
  if (ns.ldat->lid == LID_TITLE && title_state == TITLE_STATE_MAP)
    GfxAnimMapPaths(map_level_links, map_key_links); /* animate path */
}

//----- (80019508) --------------------------------------------------------
void GfxTransformWorlds(void *ot) {
  zone_header *header;
  zone_world *worlds;
  size_t size;
  void **prims_tail;

  if (!cur_poly_ids->len) { return; }
  header=reinterpret_cast<zone_header*>(cur_zone->items[0]);
  worlds=header->worlds;
  size=sizeof(header->worlds);
  memcpy(params.worlds,worlds,size);
  params.trans=cam_trans;
  params.m_rot=ms_cam_rot;
  params.m_light=mn_light;
  params.far_color1=params.far_color;
  prims_tail=GLGetPrimsTail();
  SwTransformWorlds(cur_poly_ids,ot,0x800-(screen_proj/2),draw_count,prims_tail,&params);
}

//----- (80019AF4) --------------------------------------------------------
static inline void GfxGetFar(int *far, int *shamt) {
  /* exists separately but usage is inlined */
  zone_header *header;
  int lid,visibility_depth;
  int _far,_shamt;

  header=reinterpret_cast<zone_header*>(cur_zone->items[0]);
  visibility_depth=header->visibility_depth;
  lid=ns.ldat->lid;
  if (lid == LID_ROADTONOWHERE || lid == LID_THEHIGHROAD) {
    _far=((visibility_depth-(3200*fog_z))>>8)-1600;
    _shamt=header->unknown_b;
    dword_800618B8=_far+2000;
  }
  else {
    _far=(visibility_depth>>8)-800;
    _shamt=header->unknown_b;
    if (_shamt)
      _far-=1200;
    dword_800618B8=_far+800;
  }
  *far=_far;
  *shamt=_shamt;
}

void GfxSetMist(void) {
  const mist_range no_mist = { 0 };
  zone_header *header;
  int far,shamt;

  header=reinterpret_cast<zone_header*>(cur_zone->items[0]);
  params.zone_mist = no_mist;
  if (!MistZoneIsFoggy(header->flags)) { return; }
  /* only in fog: it sets a global that the last boss's scripts keep a flag of theirs in */
  GfxGetFar(&far, &shamt);
  params.zone_mist = MistFromFog(header->far_color, far, shamt);
}

//----- (80019BCC) --------------------------------------------------------
void GfxTransformWorldsFog(void *ot) {
  zone_header *header;
  zone_world *worlds,*world;
  wgeo_header *w_header;
  size_t size;
  void **prims_tail;
  int i,far,shamt,val,is_backdrop;

  if (!cur_poly_ids) { return; }
  header=reinterpret_cast<zone_header*>(cur_zone->items[0]);
  worlds=header->worlds;
  size=sizeof(zone_world)*header->world_count;
  memcpy(params.worlds,worlds,size);
  params.trans=cam_trans;
  params.m_rot=ms_cam_rot;
  params.m_light=mn_light;
  params.far_color1=params.far_color;
  GfxGetFar(&far, &shamt);
  for (i=0;i<header->world_count;i++) {
    world=&params.worlds[i];
    w_header=world->header;
    is_backdrop=w_header->is_backdrop;
    val=is_backdrop?0xFFFF:far;
    world->tag=(shamt<<16)|val; /* tag is unioned with wgeo */
  }
  prims_tail=GLGetPrimsTail();
  SwTransformWorldsFog(cur_poly_ids,ot,0x800-(screen_proj/2),draw_count,prims_tail,&params);
}

/*
 * split out of GfxTransformWorldsRipple (pc): through the eye that draws the
 * worlds a few at a time, and the wave moves on once a game frame
 */
void GfxMoveRipple(void) {
  zone_header *header;
  int i;

  header=reinterpret_cast<zone_header*>(cur_zone->items[0]);
  if (paused || !cur_poly_ids->len || !RippleIsZonesEffect(header->flags)) { return; }
  for (i=0;i<16;i++) {
    tri_wave[i]+=ripple_speed;
    if (tri_wave[i]>ripple_period)
      tri_wave[i]=-(ripple_period-1); /* restart after reaching the peak */
  }
}

//----- (80019DE0) --------------------------------------------------------
void GfxTransformWorldsRipple(void *ot) {
  zone_header *header;
  zone_world *worlds;
  size_t size;
  void **prims_tail;
  int i, val;

  /* ripple_speed, ripple_period */
  if (!ot) {
    for (i=0;i<16;i++) {
      val=(ripple_period+1)/8;
      tri_wave[i]=-(ripple_period-i*val);
    }
    return;
  }
  if (!cur_poly_ids->len) { return; }
  header=reinterpret_cast<zone_header*>(cur_zone->items[0]);
  worlds=header->worlds;
  size=sizeof(header->worlds);
  for (i=0;i<16;i++)
    params.tri_wave[i] = abs(tri_wave[i]);
  memcpy(params.worlds,worlds,size);
  params.trans=cam_trans;
  params.m_rot=ms_cam_rot;
  params.m_light=mn_light;
  params.far_color1=params.far_color;
  prims_tail=GLGetPrimsTail();
  SwTransformWorldsRipple(cur_poly_ids,ot,0x800-(screen_proj/2),draw_count,prims_tail,&params);
}

//----- (80019F90) --------------------------------------------------------
void GfxTransformWorldsLightning(void *ot) {
  zone_header *header;
  zone_world *worlds;
  size_t size;
  void **prims_tail;

  if (!cur_poly_ids->len) { return; }
  header=reinterpret_cast<zone_header*>(cur_zone->items[0]);
  worlds=header->worlds;
  size=sizeof(header->worlds);
  memcpy(params.worlds,worlds,size);
  params.trans=cam_trans;
  params.m_rot=ms_cam_rot;
  params.m_light=mn_light;
  params.far_color1.r = far_color1.r*16;
  params.far_color1.g = far_color1.g*16;
  params.far_color1.b = far_color1.b*16;
  params.far_t1 = far_t1*16;
  params.far_color2.r = far_color2.r*16;
  params.far_color2.g = far_color2.g*16;
  params.far_color2.b = far_color2.b*16;
  params.far_t2 = far_t2*16;
  prims_tail=GLGetPrimsTail();
  SwTransformWorldsLightning(cur_poly_ids,ot,0x800-(screen_proj/2),draw_count,prims_tail,&params);
}

//----- (8001A0CC) --------------------------------------------------------
void GfxTransformWorldsDark(void *ot) {
  zone_header *header;
  zone_world *worlds,*world;
  size_t size;
  void **prims_tail;
  int32_t far;
  int i,shamt;

  if (!cur_poly_ids->len) { return; }
  header=reinterpret_cast<zone_header*>(cur_zone->items[0]);
  worlds=header->worlds;
  size=sizeof(header->worlds);
  GfxGetFar(&far, &shamt);
  memcpy(params.worlds,worlds,size);
  params.trans=cam_trans;
  params.m_rot=ms_cam_rot;
  params.m_light=mn_light;
  params.far_color1.r = far_color1.r*16;
  params.far_color1.g = far_color1.g*16;
  params.far_color1.b = far_color1.b*16;
  params.far_t1 = far_t1*16;
  params.far_color2.r = far_color2.r*16;
  params.far_color2.g = far_color2.g*16;
  params.far_color2.b = far_color2.b*16;
  params.far_t2 = far_t2*16;
  /* note: the original passes these as arguments instead of putting them in the tag */
  for (i=0;i<header->world_count;i++) {
    world=&params.worlds[i];
    world->tag=(shamt<<16)|far; /* tag is unioned with wgeo */
  }
  prims_tail=GLGetPrimsTail();
  SwTransformWorldsDark(cur_poly_ids,ot,0x800-(screen_proj/2),draw_count,prims_tail,&params);
}

//----- (8001A2E0) --------------------------------------------------------
void GfxTransformWorldsDark2(void *ot) {
  zone_header *header;
  zone_world *worlds,*world;
  size_t size;
  void **prims_tail,*dst;
  int i;

  if (!cur_poly_ids->len) { return; }
  header=reinterpret_cast<zone_header*>(cur_zone->items[0]);
  worlds=header->worlds;
  size=sizeof(header->worlds);
  memcpy(params.worlds,worlds,size);
  params.trans=cam_trans;
  params.m_rot=ms_cam_rot;
  params.m_light=mn_light;
  params.illum.x=dark_illum.x>>8;
  params.illum.y=dark_illum.y>>8;
  params.illum.z=dark_illum.z>>8;
  params.shamt_add=dark_shamt_add;
  params.shamt_sub=dark_shamt_sub;
  params.amb_fx0=dark_amb_fx0;
  params.amb_fx1=dark_amb_fx1;
  prims_tail=GLGetPrimsTail();
  SwTransformWorldsDark2(cur_poly_ids,ot,0x800-(screen_proj/2),draw_count,prims_tail,&params);
}

/*
  item4 for some wgeos seems to group polys by animation
  by specifying a list of 'poly_ids'

  1_______ ________ ________ __gggggg   g = group index
  0_______ iiiiiiii iiiiiiii iiiiiiii   i = group poly 1 index
  0_______ iiiiiiii iiiiiiii iiiiiiii   i = group poly 2 index
  0_______ iiiiiiii iiiiiiii iiiiiiii   ...
  ...
  1_______ ________ ________ __gggggg   g = group index
  0_______ iiiiiiii iiiiiiii iiiiiiii   i = group poly 1 index
  ...

  a maximum of 64 groups is allowed
  flags_a is a bitfield which disables texture animations (holds them at frame 16?) for group i if the i'th bit is set
  flags_b is a bitfield which disables texture animations (holds them at frame 2?) for group i-32 if the i'th bit is set
*/
void GfxAnimMapPaths(uint32_t flags_a, uint32_t flags_b) {
  zone_header *header; // $v0
  zone_world *worlds;
  entry *wgeo;
  wgeo_header *w_header;
  wgeo_polygon *polys, *poly;
  poly_id_list *id_list;
  poly_id poly_id;
  uint32_t mask;
  int poly_idx, poly_idx2, bit_idx;
  int i,ii,len;

  header = reinterpret_cast<zone_header*>(cur_zone->items[0]);
  worlds = header->worlds;
  for (i=0;i<header->world_count;i++) {
    wgeo = NSLookup(&worlds[i].eid);
    if (wgeo->item_count < 4) { continue; }
    w_header = reinterpret_cast<wgeo_header*>(wgeo->items[0]);
    id_list = reinterpret_cast<poly_id_list*>(wgeo->items[3]);
    len = id_list->len;
    for (ii=0;ii<len;ii++) {
      poly_id = id_list->ids[ii-1];
      poly_idx = poly_id.poly_idx;
      if (poly_id.flag) {
        poly_idx2 = poly_id.poly_idx;
        continue;
      }
      if (poly_idx >= w_header->poly_count) { continue; }
      polys = reinterpret_cast<wgeo_polygon*>(wgeo->items[1]);
      poly = &polys[poly_idx];
      bit_idx = poly_idx2 % 32;
      mask = (1 << bit_idx);
      if ((poly_idx2 < 32 && (flags_a & mask)) 
       || (poly_idx2 >= 32 && (flags_b & mask)))
        poly->anim_mask = 7;
      else 
        poly->anim_mask = 0;
    }
  }
}

/* with the effect the current zone has; split out of CoreLoop (pc) */
void GfxTransformCurZoneWorlds(void *ot) {
  zone_header *header;

  header = reinterpret_cast<zone_header*>(cur_zone->items[0]);
  if (header->flags & ZONE_FLAG_DARK2)
    GfxTransformWorldsDark2(ot);
  else if ((header->flags & ZONE_FLAG_FOG_LIGHTNING) == ZONE_FLAG_FOG_LIGHTNING)
    GfxTransformWorldsDark(ot);
  else if (header->flags & ZONE_FLAG_FOG)
    GfxTransformWorldsFog(ot);
  else if (header->flags & ZONE_FLAG_RIPPLE)
    GfxTransformWorldsRipple(ot);
  else if (header->flags & ZONE_FLAG_LIGHTNING)
    GfxTransformWorldsLightning(ot);
  else
    GfxTransformWorlds(ot);
}
