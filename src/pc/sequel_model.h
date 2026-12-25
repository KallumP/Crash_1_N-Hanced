#ifndef _PC_SEQUEL_MODEL_H_
#define _PC_SEQUEL_MODEL_H_

#include "common.h"
#include "ns.h"

/* a word at a byte offset of data, however it's aligned */
static inline int32_t SequelRead32(const uint8_t *data, size_t offset) {
  int32_t value;

  memcpy(&value, data + offset, sizeof(value));
  return value;
}

static inline uint16_t SequelRead16(const uint8_t *data, size_t offset) {
  uint16_t value;

  memcpy(&value, data + offset, sizeof(value));
  return value;
}

#endif /* _PC_SEQUEL_MODEL_H_ */
