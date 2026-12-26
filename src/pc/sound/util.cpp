/*
 * psx seq/vab conversion
 */
#include "util.h"
#include "formats/psx.h"
#include "formats/smf.h"
#include "formats/sf2.h"

/* <math.h> would find the game's own src/math.h, so use the builtins */
#define log10 __builtin_log10
#define log2 __builtin_log2
#define pow __builtin_pow
#define lround __builtin_lround

static inline int _setnc(char *dst, char *src, int slen) {
  int i;

  for (i=0;i<slen;i++)
    *(dst++) = *(src++);
  if (slen % 2) { /* str must be uint16_t aligned */
    *(dst++) = 0; /* pad with additional null term */
    ++slen;
  }
  return slen;
}

static inline void _padnc(char *dst, char *src, int dlen, int slen) {
  int i;

  for (i=0;i<slen;i++)
    *(dst++) = *(src++);
  for (;i<dlen;i++)
    *(dst++) = 0;
}

static inline void zeromem(void *dst, int size) {
  uint8_t *b;
  int i;

  b = (uint8_t*)dst;
  for (i=0;i<size;i++)
    *(b++) = 0;
}

#define setnc(d,s) _setnc(d,s,sizeof(s))
#define padnc(d,s) _padnc(d,s,sizeof(d),sizeof(s))

#define Next(g,t,d) \
d = (t*)g; \
g += sizeof(t)

#define VAG_LOOP_END    1 /* the wave's last line */
#define VAG_LOOP_REPEAT 2 /* on the last line: jump back to the loop start */
#define VAG_LOOP_START  4

/* *loop gets where the wave loops from, in pcm bytes, or -1 if it doesn't repeat */
size_t ADPCMToPCM16(uint8_t *adpcm, size_t size, uint8_t *pcm, int *loop) {
  const int f0[16] ={ 0,60,115, 98,122,0,0,0,0,0,0,0,0,0,0,0 };
  const int f1[16] ={ 0, 0,-52,-55,-60,0,0,0,0,0,0,0,0,0,0,0 };
  VagLine *line;
  double s0, s1, tmp;
  int16_t *ld;
  uint8_t *start;
  int i, j, loop_start, repeats;

  start = pcm;
  s0 = 0; s1 = 0;
  loop_start = 0;
  repeats = 0;
  for (i=0;i<size/sizeof(VagLine);i++) {
    Next(adpcm, VagLine, line);
    if (line->flags & VAG_LOOP_START)
      loop_start = (int)(pcm - start);
    repeats = (line->flags & VAG_LOOP_REPEAT) != 0;
    for (j=0;j<14;j++) {
      Next(pcm, int16_t, ld);
      tmp = s0*(double)f0[line->predict]+s1*(double)f1[line->predict];
      *ld=((int16_t)(line->data[j].adl<<12))>>line->factor;
      s1 = s0;
      s0 = (double)(*ld)+(tmp/64);
      *ld=(int16_t)s0;
      Next(pcm, int16_t, ld);
      tmp = s0*(double)f0[line->predict]+s1*(double)f1[line->predict];
      *ld=((int16_t)(line->data[j].adh<<12))>>line->factor;
      s1 = s0;
      s0 = (double)(*ld)+(tmp/64);
      *ld=(int16_t)s0;
    }
    if (line->flags & VAG_LOOP_END) { break; }
  }
  if (loop) { *loop = repeats ? loop_start : -1; }
  size = pcm - start;
  return size;
}

#define MB(d,i) ((d)&(255<<((i)*8)))
#define SB(d,a,b) ((MB(d,a)<<(b*8))|(MB(d,a+b)>>(b*8)))
#define SwapEndian(d,f) \
(sizeof(f)==2?SB(d,0,1): \
 sizeof(f)==4?(SB(d,0,3)|SB(d,1,1)): \
 d)

#define SeqNext(s,t,d) Next(s,t,d)
#define MidNext(m,t,d) Next(m,t,d)

typedef struct {
  uint8_t *seq;
  uint8_t *seq_end;
  uint8_t *mid;
} SeqCopy;

static uint8_t NextByte(SeqCopy *copy) {
  if (copy->seq >= copy->seq_end) { return 0; }
  return *copy->seq;
}

static void CopyBytes(SeqCopy *copy, int count) {
  int i;

  for (i=0;i<count && copy->seq<copy->seq_end;i++)
    *(copy->mid++) = *(copy->seq++);
}

#define DELAY_CONTINUES 0x80 /* on each byte of a delay but its last */

static void CopyDelay(SeqCopy *copy) {
  while (NextByte(copy) & DELAY_CONTINUES)
    CopyBytes(copy, 1);
  CopyBytes(copy, 1);
}

static int MetaDataLength(uint8_t type) {
  switch (type) {
  case META_SET_TEMPO: return sizeof(MTmp);
  case META_SMPTE_OFFSET: return sizeof(MSmp);
  case META_TIME_SIGNATURE: return sizeof(MTsg);
  case META_KEY_SIGNATURE: return sizeof(MKsg);
  default: return 0;
  }
}

/* a seq leaves out a meta event's length, which midi needs */
static uint8_t CopyMetaEvent(SeqCopy *copy) {
  uint8_t type;
  int length;

  CopyBytes(copy, 1);
  type = NextByte(copy);
  length = MetaDataLength(type);
  CopyBytes(copy, 1);
  *(copy->mid++) = length;
  CopyBytes(copy, length);
  return type;
}

#define EVENT_HAS_STATUS       0x80 /* an event without one uses the last channel event's */
#define EVENT_TYPE_MASK        0xF0 /* the rest of the status is the channel */
#define EVENT_PROGRAM_CHANGE   0xC0
#define EVENT_CHANNEL_PRESSURE 0xD0

static int ChannelDataLength(uint8_t status) {
  switch (status & EVENT_TYPE_MASK) {
  case EVENT_PROGRAM_CHANGE:
  case EVENT_CHANNEL_PRESSURE: return 1;
  default: return 2;
  }
}

static void CopyChannelEvent(SeqCopy *copy, uint8_t *last_status) {
  if (NextByte(copy) & EVENT_HAS_STATUS) {
    *last_status = NextByte(copy);
    CopyBytes(copy, 1);
  }
  CopyBytes(copy, ChannelDataLength(*last_status));
}

/* returns 0 if the song has no end marker */
static int CopyEvents(SeqCopy *copy) {
  uint8_t last_status;

  last_status = 0;
  while (copy->seq < copy->seq_end) {
    CopyDelay(copy);
    if (NextByte(copy) != STATUS_META)
      CopyChannelEvent(copy, &last_status);
    else if (CopyMetaEvent(copy) == META_END_OF_TRACK)
      return 1;
  }
  return 0;
}

static MTrk *WriteMidHeader(SThd *sthd, uint8_t *mid) {
  MThd *mthd;
  MTrk *mtrk;

  MidNext(mid, MThd, mthd);
  set4c(mthd->type, "MThd");
  mthd->length = SwapEndian(6, mthd->length);
  mthd->format = SwapEndian(0, mthd->format);
  mthd->tracks = SwapEndian(1, mthd->tracks); /* single track */
  mthd->tpqn = sthd->tpqn;
  MidNext(mid, MTrk, mtrk);
  set4c(mtrk->type, "MTrk");
  return mtrk;
}

static uint8_t *WriteMetaHeader(uint8_t *mid, uint8_t type) {
  MMev *mmev;

  MidNext(mid, MMev, mmev);
  mmev->delta_time = 0;
  mmev->status = STATUS_META;
  mmev->type = type;
  mmev->length = MetaDataLength(type);
  return mid;
}

static uint8_t *WriteTempoAndTimeSignature(SThd *sthd, uint8_t *mid) {
  MMed m;

  mid = WriteMetaHeader(mid, META_SET_TEMPO);
  MidNext(mid, MTmp, m.tmp);
  set3b(*m.tmp, sthd->init_tempo);
  mid = WriteMetaHeader(mid, META_TIME_SIGNATURE);
  MidNext(mid, MTsg, m.tsg);
  m.tsg->num = sthd->tsg_num;
  m.tsg->denom = sthd->tsg_denom;
  m.tsg->cpt = 24;
  m.tsg->npc = 8;
  return mid;
}

/* the midi's size, or 0 if there isn't a whole song before seq_end */
size_t SeqToMid(uint8_t *seq, uint8_t *seq_end, uint8_t *mid, size_t *seq_size) {
  SThd *sthd;
  MTrk *mtrk;
  SeqCopy copy;
  int length;

  if (seq_end - seq < (int)sizeof(SThd)) { return 0; }
  SeqNext(seq, SThd, sthd);
  mtrk = WriteMidHeader(sthd, mid);
  copy = { seq, seq_end, WriteTempoAndTimeSignature(sthd, mtrk->data) };
  if (!CopyEvents(&copy)) { return 0; }
  length = copy.mid - mtrk->data;
  mtrk->length = SwapEndian(length, mtrk->length);
  if (seq_size)
    *seq_size = (size_t)(copy.seq - (uint8_t*)sthd) + 1; /* the next song starts after a zero */
  return copy.mid - mid;
}

#define Sf2Next(s,t,d) Next(s,t,d)

#define Sf2NextCc(s,c,t,n) \
Sf2Next(s,CK,c); \
set4c(c->ckID,t); \
set4c(c->fccType,n); \
s += sizeof(char)*4; 

#define Sf2NextCk(s,c,n) \
Sf2Next(s,CK,c); \
set4c(c->ckID,n)

#define Sf2NextCd(s,c,n,t,d) \
Sf2NextCk(s,c,n); \
c->ckSize = sizeof(t); \
Sf2Next(s,t,d)

#define Sf2NextCs(s,c,n,a) \
Sf2NextCk(s,c,n); \
c->ckSize = setnc((char*)s,a); \
s += c->ckSize

#define VabNext(v,t,d) Next(v,t,d)

typedef struct {
  ProgAtr *atr;
  VagAtr *vagatr[16];
  VagBody *waves[16];
} VabProg;

#define SF2_MAX_ATTENUATION 1440 /* centibels; silent */

/*
 * the soundfont initialAttenuation (in centibels) for a vab tone, whose
 * amplitude the ps1 scales by both its tone volume and its program volume
 * (each 0-127)
 */
int16_t VabVolumeToAttenuation(uint8_t tone_vol, uint8_t prog_vol) {
  double amplitude, centibels;

  amplitude = ((double)tone_vol / 127) * ((double)prog_vol / 127);
  if (amplitude <= 0) { return SF2_MAX_ATTENUATION; }
  centibels = -200 * log10(amplitude);
  if (centibels > SF2_MAX_ATTENUATION) { return SF2_MAX_ATTENUATION; }
  return (int16_t)lround(centibels);
}

#define SPU_MAX_LEVEL      0x7FFF
#define SPU_SAMPLE_RATE    44100
#define SPU_MAX_RATE       31
#define SPU_PIVOT_RATE     11 /* below it the step grows, above it the wait between steps */
#define SF2_MIN_RELEASE    -12000
#define SF2_MAX_RELEASE    8000
#define RUNG_OUT_DB        60.0 /* a note has rung out once it's 60 dB down */
#define FLUIDSYNTH_SILENT_DB 96.0 /* fluidsynth's release falls this far, evenly in dB */

/*
 * the samples the spu's release takes to fall RUNG_OUT_DB from full, as psx-spx
 * gives its envelope: a step of 8 down, shifted by the rate, every 2^(rate-11)
 * samples, scaled by the level when exponential (rounding down, so it keeps
 * falling at the bottom)
 */
static int64_t SpuReleaseSamples(int rate, int exponential) {
  int64_t samples;
  int32_t level, step;
  double rung_out_level;

  rung_out_level = SPU_MAX_LEVEL * pow(10, -RUNG_OUT_DB / 20);
  level = SPU_MAX_LEVEL;
  samples = 0;
  while (level > rung_out_level) {
    step = -(8 << (rate < SPU_PIVOT_RATE ? SPU_PIVOT_RATE - rate : 0));
    if (exponential)
      step = (step * level) >> 15;
    level += step;
    samples += (int64_t)1 << (rate > SPU_PIVOT_RATE ? rate - SPU_PIVOT_RATE : 0);
  }
  return samples;
}

/* fluidsynth's release falls further than the ps1's has to, so it's stretched to pass RUNG_OUT_DB together */
int16_t VabReleaseToTimecents(uint8_t rate, int exponential) {
  double seconds, timecents;

  if (rate > SPU_MAX_RATE) { rate = SPU_MAX_RATE; }
  seconds = (double)SpuReleaseSamples(rate, exponential) / SPU_SAMPLE_RATE;
  timecents = 1200 * log2(seconds * FLUIDSYNTH_SILENT_DB / RUNG_OUT_DB);
  if (timecents < SF2_MIN_RELEASE) { return SF2_MIN_RELEASE; }
  if (timecents > SF2_MAX_RELEASE) { return SF2_MAX_RELEASE; }
  return (int16_t)lround(timecents);
}

#define FLUIDSYNTH_ATTENUATION_SCALE 0.4 /* as the emu8000 applied it */

/*
 * the initialAttenuation to write for fluidsynth to attenuate by centibels,
 * as it applies only FLUIDSYNTH_ATTENUATION_SCALE of the value
 */
int16_t FluidSynthAttenuation(int16_t centibels) {
  long scaled;

  scaled = lround(centibels / FLUIDSYNTH_ATTENUATION_SCALE);
  if (scaled > SF2_MAX_ATTENUATION) { return SF2_MAX_ATTENUATION; }
  return (int16_t)scaled;
}

#define SHIFT_STEP 8 /* the ps1 tunes by a shift in 16ths of a semitone: 8 of its 128ths */

/*
 * the soundfont fineTune (in cents) for a vab tone's shift, which the ps1
 * (libsnd's SsPitchFromNote) adds to the note, rounded down to its steps
 */
int16_t VabShiftToFineTune(uint8_t shift) {
  int steps;

  steps = shift / SHIFT_STEP;
  return (int16_t)lround(steps * 100.0 / 16);
}

#define LINEAR_VELOCITY_ATTENUATION 480 /* centibels; half fluidsynth's default 960 */

/*
 * replace fluidsynth's default velocity-to-attenuation modulator (same
 * source, destination and amount source) with half its amount: its 960 cB
 * on a concave curve squares velocity, where the ps1 scales amplitude by it
 */
static void SetLinearVelocityModulator(sfInstModList *mod) {
  zeromem(mod, sizeof(sfInstModList));
  setsfm(mod->sfModSrcOper, noteOnVel, 0, 1, 0, concave); /* max to min, unipolar */
  mod->sfModDestOper = initialAttenuation;
  mod->modAmount = LINEAR_VELOCITY_ATTENUATION;
  setsfm(mod->sfModAmtSrcOper, noController, 0, 0, 0, linear);
  mod->sfModTransOper = _linear;
}

size_t VabToSf2(uint8_t *vab, uint8_t *sf2) {
  VabProg *prog, progs[128];
  VagBody *wave;
  VagAtr *atr;
  VabA *va; VabB *vb; VabBody *vbd;
  CK *ck0, *ck1, *ck2, *ck3;
  iRC irc; hRC hrc;
  sfPresetHeader *presets[128];
  sfPresetBag *pbags[128], *tpbag;
  sfInst *insts[128], *tinst;
  sfInstBag *ibags[128][17], *tibag;
  size_t size;
  uint32_t wave_offs;
  uint8_t *waves[255], *wave_ends[255];
  int loops[255];
  int i, j, prog_count, zone_count, sample_count;

  va = (VabA*)vab;
  vb = (VabB*)&va->vagatrs[va->hdr.ps];
  wave_offs = 0;
  for (i=0;i<va->hdr.vs;i++) {
    waves[i] = &vb->body[wave_offs];
    wave_offs += vb->wave_sizes[i] << 3;
  }
  prog_count = 0;
  for (i=0;i<128;i++) { 
    prog = &progs[i];
    prog->atr = &va->atrs[i];
    if (prog->atr->tones == 0) { continue; }
    for (j=0;j<prog->atr->tones;j++) {
      prog->vagatr[j] = &va->vagatrs[prog_count][j];
      prog->waves[j] = waves[prog->vagatr[j]->vag];
    }
    ++prog_count;
  }
  Sf2NextCc(sf2, ck0, "RIFF", "sfbk");
  Sf2NextCc(sf2, ck1, "LIST", "INFO");
  Sf2NextCd(sf2, ck2, "ifil", sfVersionTag, irc.ifil);
  irc.ifil->wMajor = 2;
  irc.ifil->wMinor = 8; /* 2.08 */
  Sf2NextCs(sf2, ck2, "isng", "EMU8080");
  Sf2NextCs(sf2, ck2, "INAM", "General MIDI");
  ck1->ckSize = (sf2 - (uint8_t*)ck1) - 8;
  Sf2NextCc(sf2, ck1, "LIST", "sdta");
  Sf2NextCk(sf2, ck2, "smpl");
  for (i=0;i<va->hdr.vs;i++) {
    wave = waves[i];
    waves[i] = sf2;
    sf2 += ADPCMToPCM16(wave, vb->wave_sizes[i]<<3, sf2, &loops[i]);
    wave_ends[i] = sf2;
    sf2 += (sf2 - waves[i]) % 46;
  }
  ck2->ckSize = (sf2 - (uint8_t*)ck2) - 8;
  ck1->ckSize = (sf2 - (uint8_t*)ck1) - 8;
  Sf2NextCc(sf2, ck1, "LIST", "pdta");
  Sf2NextCk(sf2, ck2, "phdr");
  prog_count = 0;
  for (i=0;i<128;i++) {
    prog = &progs[i];
    prog->atr = &va->atrs[i];
    if (prog->atr->tones == 0) { continue; }
    Sf2Next(sf2, sfPresetHeader, hrc.phdr);
    padnc(hrc.phdr->achPresetName, "preset");
    hrc.phdr->achPresetName[6] = '0'+(i/100);
    hrc.phdr->achPresetName[7] = '0'+((i/10)%10);
    hrc.phdr->achPresetName[8] = '0'+(i%10);
    hrc.phdr->wPreset = i;
    hrc.phdr->wBank = 0;
    hrc.phdr->wPresetBagNdx = prog_count;
    hrc.phdr->dwLibrary = 0;
    hrc.phdr->dwGenre = 0;
    hrc.phdr->dwMorphology = 0;
    presets[i] = hrc.phdr;
    ++prog_count;
  }
  Sf2Next(sf2, sfPresetHeader, hrc.phdr);
  hrc.phdr->wPreset = -1;
  hrc.phdr->wBank = -1;
  hrc.phdr->wPresetBagNdx = prog_count;
  ck2->ckSize = (sf2 - (uint8_t*)ck2) - 8;
  Sf2NextCk(sf2, ck2, "pbag");
  for (i=0;i<128;i++) {
    prog = &progs[i];
    if (prog->atr->tones == 0) { continue; }
    Sf2Next(sf2, sfPresetBag, hrc.pbag);
    pbags[i] = hrc.pbag;
  }
  Sf2Next(sf2, sfPresetBag, hrc.pbag);
  tpbag = hrc.pbag;
  ck2->ckSize = (sf2 - (uint8_t*)ck2) - 8;
  Sf2NextCk(sf2, ck2, "pmod");
  Sf2Next(sf2, sfModList, hrc.pmod);
  *((uint16_t*)hrc.pmod) = 0;
  ck2->ckSize = (sf2 - (uint8_t*)ck2) - 8;
  Sf2NextCk(sf2, ck2, "pgen");
  prog_count = 0;
  for (i=0;i<128;i++) {
    prog = &progs[i];
    if (prog->atr->tones == 0) { continue; }
    pbags[i]->wModNdx = 0;
    pbags[i]->wGenNdx = ((sf2 - (uint8_t*)ck2) - 8) / sizeof(sfGenList);
    Sf2Next(sf2, sfGenList, hrc.pgen);
    hrc.pgen->sfGenOper = instrument;
    hrc.pgen->genAmount.shAmount = prog_count; /* instr idx */
    ++prog_count;
  }
  tpbag->wModNdx = 0;
  tpbag->wGenNdx = ((sf2 - (uint8_t*)ck2) - 8) / sizeof(sfGenList);
  Sf2Next(sf2, sfGenList, hrc.pgen);  
  *((uint16_t*)hrc.pgen) = 0; 
  ck2->ckSize = (sf2 - (uint8_t*)ck2) - 8;
  Sf2NextCk(sf2, ck2, "inst");
  prog_count = 0;
  for (i=0;i<128;i++) {
    prog = &progs[i];
    if (prog->atr->tones == 0) { continue; }
    Sf2Next(sf2, sfInst, hrc.inst);
    padnc(hrc.inst->achInstName, "inst");
    hrc.inst->achInstName[4] = '0'+(i/100);
    hrc.inst->achInstName[5] = '0'+((i/10)%10);
    hrc.inst->achInstName[6] = '0'+(i%10);
    insts[i] = hrc.inst;
    ++prog_count;
  }
  Sf2Next(sf2, sfInst, hrc.inst);
  zeromem(hrc.inst, sizeof(sfInst));
  tinst = hrc.inst;
  ck2->ckSize = (sf2 - (uint8_t*)ck2) - 8;
  zone_count = 0;
  Sf2NextCk(sf2, ck2, "ibag");
  for (i=0;i<128;i++) {
    prog = &progs[i];
    if (prog->atr->tones == 0) { continue; }
    insts[i]->wInstBagNdx = zone_count;
    for (j=0;j<prog->atr->tones;j++) {
      Sf2Next(sf2, sfInstBag, hrc.ibag);
      ibags[i][j] = hrc.ibag;
      ++zone_count;
    }
  }
  tinst->wInstBagNdx = zone_count;
  Sf2Next(sf2, sfInstBag, hrc.ibag);
  tibag = hrc.ibag;
  ck2->ckSize = (sf2 - (uint8_t*)ck2) - 8;
  Sf2NextCk(sf2, ck2, "imod");
  for (i=0;i<128;i++) {
    prog = &progs[i];
    if (prog->atr->tones == 0) { continue; }
    for (j=0;j<prog->atr->tones;j++) {
      atr = prog->vagatr[j];
      ibags[i][j]->wInstModNdx = ((sf2 - (uint8_t*)ck2) - 8) / sizeof(sfInstModList);
      Sf2Next(sf2, sfInstModList, hrc.imod);
      SetLinearVelocityModulator(hrc.imod);
      /* pbmin 0-127, 127=1 octave
         1 = 12/127 semitone
         (pbmin*12)/127 = semitones
         (((pbmin*12)%127)*100)/127) = cents */
      // Sf2Next(sf2, sfInstModList, hrc.imod);
      // setsfm(hrc.imod->sfModSrcOper, pitchWheel, 0, 1, 0, linear); /* - unipolar */
      // hrc.imod->sfModDestOper = coarseTune;
      // hrc.imod->modAmount = (atr->pbmin*12)/127; /* semitones */
      // setsfm(hrc.imod->sfModAmtSrcOper, pitchWheelSens, 0, 0, 0, linear);
      // hrc.imod->sfModTransOper = linear;
      // Sf2Next(sf2, sfInstModList, hrc.imod);
      // setsfm(hrc.imod->sfModSrcOper, pitchWheel, 0, 1, 0, linear); /* - unipolar */
      // hrc.imod->sfModDestOper = fineTune;
      // hrc.imod->modAmount = (((atr->pbmin*12)%127)*100)/127; /* cents */
      // setsfm(hrc.imod->sfModAmtSrcOper, pitchWheelSens, 0, 0, 0, linear);
      // hrc.imod->sfModTransOper = linear;
      // Sf2Next(sf2, sfInstModList, hrc.imod);
      // setsfm(hrc.imod->sfModSrcOper, pitchWheel, 0, 0, 0, linear); /* + unipolar */
      // hrc.imod->sfModDestOper = coarseTune;
      // hrc.imod->modAmount = (atr->pbmax*12)/127; /* semitones */
      // setsfm(hrc.imod->sfModAmtSrcOper, pitchWheelSens, 0, 0, 0, linear);
      // hrc.imod->sfModTransOper = linear;
      // Sf2Next(sf2, sfInstModList, hrc.imod);
      // setsfm(hrc.imod->sfModSrcOper, pitchWheel, 0, 0, 0, linear); /* + unipolar */
      // hrc.imod->sfModDestOper = fineTune;
      // hrc.imod->modAmount = (((atr->pbmax*12)%127)*100)/127; /* cents */
      // setsfm(hrc.imod->sfModAmtSrcOper, pitchWheelSens, 0, 0, 0, linear);
      // hrc.imod->sfModTransOper = linear;
    }
  }
  tibag->wInstModNdx = ((sf2 - (uint8_t*)ck2) - 8) / sizeof(sfInstModList);
  Sf2Next(sf2, sfInstModList, hrc.imod);
  zeromem(hrc.imod, sizeof(sfInstModList));
  ck2->ckSize = (sf2 - (uint8_t*)ck2) - 8;
  Sf2NextCk(sf2, ck2, "igen");
  for (i=0;i<128;i++) {
    prog = &progs[i];
    for (j=0;j<prog->atr->tones;j++) {
      atr = prog->vagatr[j];
      ibags[i][j]->wInstGenNdx = ((sf2 - (uint8_t*)ck2) - 8) / sizeof(sfInstGenList);
      Sf2Next(sf2, sfInstGenList, hrc.igen);
      hrc.igen->sfGenOper = keyRange;
      hrc.igen->genAmount.ranges.byLo = atr->min;
      hrc.igen->genAmount.ranges.byHi = atr->max;
      Sf2Next(sf2, sfInstGenList, hrc.igen);
      hrc.igen->sfGenOper = pan;
      hrc.igen->genAmount.shAmount = ((atr->pan-64)*500)/64;
      Sf2Next(sf2, sfInstGenList, hrc.igen);
      hrc.igen->sfGenOper = initialAttenuation;
      hrc.igen->genAmount.shAmount =
        FluidSynthAttenuation(VabVolumeToAttenuation(atr->vol, prog->atr->mvol));
      Sf2Next(sf2, sfInstGenList, hrc.igen);
      hrc.igen->sfGenOper = overridingRootKey;
      hrc.igen->genAmount.shAmount = atr->center;
      Sf2Next(sf2, sfInstGenList, hrc.igen);
      hrc.igen->sfGenOper = fineTune;
      hrc.igen->genAmount.shAmount = VabShiftToFineTune(atr->shift);
      Sf2Next(sf2, sfInstGenList, hrc.igen);
      hrc.igen->sfGenOper = releaseVolEnv;
      hrc.igen->genAmount.shAmount = VabReleaseToTimecents(atr->rr, atr->r_mode);
      Sf2Next(sf2, sfInstGenList, hrc.igen);
      hrc.igen->sfGenOper = sampleModes;
      hrc.igen->genAmount.shAmount = loops[atr->vag-1] >= 0;
      Sf2Next(sf2, sfInstGenList, hrc.igen);
      hrc.igen->sfGenOper = sampleID;
      hrc.igen->genAmount.shAmount = atr->vag-1;
    }
  }
  tibag->wInstGenNdx = ((sf2 - (uint8_t*)ck2) - 8) / sizeof(sfInstGenList);
  Sf2Next(sf2, sfInstGenList, hrc.igen);
  zeromem(hrc.igen, sizeof(sfInstGenList));
  ck2->ckSize = (sf2 - (uint8_t*)ck2) - 8;
  Sf2NextCk(sf2, ck2, "shdr");
  for (i=0;i<va->hdr.vs;i++) {
    Sf2Next(sf2, sfSample, hrc.shdr);
    padnc(hrc.shdr->achSampleName, "sample");
    hrc.shdr->achSampleName[6] = '0'+(i/100);
    hrc.shdr->achSampleName[7] = '0'+((i/10)%10);
    hrc.shdr->achSampleName[8] = '0'+(i%10);
    hrc.shdr->dwStart = (waves[i] - waves[0]) / sizeof(int16_t);
    hrc.shdr->dwEnd = (wave_ends[i] - waves[0]) / sizeof(int16_t); 
    hrc.shdr->dwStartloop = hrc.shdr->dwStart;
    hrc.shdr->dwEndloop = hrc.shdr->dwStart;
    if (loops[i] >= 0) {
      hrc.shdr->dwStartloop += loops[i] / sizeof(int16_t);
      hrc.shdr->dwEndloop = hrc.shdr->dwEnd;
    }
    hrc.shdr->dwSampleRate = 44100;
    hrc.shdr->byOriginalKey = 60;
    hrc.shdr->chCorrection = 0;
    hrc.shdr->sfSampleType = monoSample;
    hrc.shdr->wSampleLink = 0;
  }
  Sf2Next(sf2, sfSample, hrc.shdr);
  zeromem(hrc.shdr, sizeof(sfSample));
  ck2->ckSize = (sf2 - (uint8_t*)ck2) - 8;
  ck1->ckSize = (sf2 - (uint8_t*)ck1) - 8;
  ck0->ckSize = (sf2 - (uint8_t*)ck0) - 8;
  size = ck0->ckSize + 8;  
  return size;
}
