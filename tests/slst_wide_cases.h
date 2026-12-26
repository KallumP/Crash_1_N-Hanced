#ifndef _TESTS_SLST_WIDE_CASES_H_
#define _TESTS_SLST_WIDE_CASES_H_

#include <stdint.h>

/*
 * wide sort list changes as the level build writes them (tools/level_editor/builder/slst.ts), so the game's tests
 * (test_slst_wide.cpp) and the build's (tests/builder/slst.test.ts, which reads this file) check the same words.
 * the long case's lists start with ids 0 to SLST_WIDE_LONG_PREFIX - 1, then the ids given
 */
#define SLST_WIDE_LONG_PREFIX 4500

/* 11 12 taken out at place 1; 20 21 put in at place 2, and 30 alone at place 6 (flagged 0x8000) */
static const uint16_t short_before[] = { 10, 11, 12, 13, 14, 15 };
static const uint16_t short_after[] = { 10, 13, 20, 21, 14, 15, 30 };
static const uint16_t short_change[] = { 1, 1, 2, 11, 12, 2, 2, 2, 20, 21, 0x8006, 30 };

/* 9001 taken out alone at place 4501; 7000 to 7002 put in at place 4502, and 9999 alone at place 4506 */
static const uint16_t long_before[] = { 9000, 9001, 9002, 9003 };
static const uint16_t long_after[] = { 9000, 9002, 7000, 7001, 7002, 9003, 9999 };
static const uint16_t long_change[] = { 1, 0x9195, 9001, 2, 4502, 3, 7000, 7001, 7002, 0x919A, 9999 };

#endif /* _TESTS_SLST_WIDE_CASES_H_ */
