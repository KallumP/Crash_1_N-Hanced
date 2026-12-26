#ifndef _SMF_H_
#define _SMF_H_

#include "common.h"

typedef uint8_t uint24_t[3];

typedef struct { /* smf header chunk */
  char type[4];
  int length;
  uint16_t format;
  uint16_t tracks;
  union {
    struct {
      uint16_t tpqn;
    };
    struct {
      uint16_t tf:8;
      uint16_t fs:7;
      uint16_t fmt:1;
    } division;
  };
} __attribute__((packed)) MThd;

typedef struct { /* smf track chunk */
  char type[4];
  int length;
  uint8_t data[];
} __attribute__((packed)) MTrk;

#define STATUS_META         0xFF
#define META_END_OF_TRACK   0x2F
#define META_SET_TEMPO      0x51
#define META_SMPTE_OFFSET   0x54
#define META_TIME_SIGNATURE 0x58
#define META_KEY_SIGNATURE  0x59

typedef struct { /* meta-event */
  uint8_t delta_time;
  uint8_t status; /* STATUS_META */
  uint8_t type;
  uint8_t length;
  uint8_t data[];
} __attribute__((packed)) MMev;

typedef uint24_t MTmp;

typedef struct {
  uint8_t hours;
  uint8_t minutes;
  uint8_t seconds;
  uint8_t frames;
  uint8_t subframes;
} MSmp;

typedef struct {
  uint8_t num;
  uint8_t denom;
  uint8_t cpt;
  uint8_t npc;
} MTsg;

typedef struct {
  uint8_t sf;
  uint8_t mi;
} MKsg;

typedef union { /* meta-event data */
  MTmp *tmp;
  MTsg *tsg;
} MMed;

#endif /* _SMF_H_ */
