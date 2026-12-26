#include <string.h>
#include "utest.h"
#include "pc/sequel_level.h"
#include "pc/sequel_model.h"
#include "pc/standin_model.h"

#define PAGES 2
#define ANIM  0x1001
#define MODEL 0x2001
#define OTHER 0x3001

static uint8_t pages[PAGES * PAGE_SIZE];
static size_t page_used[PAGES];

static void Put16(uint8_t *at, uint16_t value) { memcpy(at, &value, 2); }
static void Put32(uint8_t *at, uint32_t value) { memcpy(at, &value, 4); }

static void Pages(void) {
  page *pg;
  int i;

  memset(pages, 0, sizeof(pages));
  for (i=0;i<PAGES;i++) {
    pg = (page*)&pages[i * PAGE_SIZE];
    pg->magic = MAGIC_PAGE;
    page_used[i] = 0x100;
  }
}

/* an entry of one item, at the end of page idx: its item's bytes for the caller to fill */
static uint8_t *Entry(int idx, eid_t eid, int type, int item, int item_count, size_t item_size) {
  page *pg;
  entry *en;
  size_t at, head;
  int i;

  pg = (page*)&pages[idx * PAGE_SIZE];
  at = page_used[idx];
  head = sizeof(entry) + (item_count + 1) * sizeof(uint32_t);
  pg->entry_offsets[pg->entry_count++] = at;
  en = (entry*)&pages[idx * PAGE_SIZE + at];
  en->magic = MAGIC_ENTRY;
  en->eid = eid;
  en->type = type;
  en->item_count = item_count;
  for (i=0;i<=item_count;i++)
    en->item_offsets[i] = head + (i > item ? item_size : 0);
  page_used[idx] = at + head + item_size;
  return (uint8_t*)en + head;
}

static uint8_t *Groups(int idx, size_t size) {
  return Entry(idx, OTHER, SEQUEL_OBJECT_TYPE, SEQUEL_FRAME_GROUPS_ITEM, 6, size);
}

static void Crash2Group(uint8_t *at, int frames, eid_t anim, int interpolated) {
  Put16(at, 1); Put16(at + 2, frames); Put32(at + 4, anim); Put32(at + 8, interpolated);
}

static void Crash3Group(uint8_t *at, int frames, int interpolated, eid_t model, eid_t anim) {
  Put16(at, 1); Put16(at + 2, frames); Put32(at + 4, interpolated); Put32(at + 8, 2);
  Put32(at + 12, model); Put32(at + 16, anim);
}

#define CRASH_2_MODEL_END 20 /* a crash 2 frame names its model in its bytes 16 to 19 */

static entry *Crash2AnimOf(int idx, eid_t model, size_t frame_size) {
  uint8_t *frame;

  frame = Entry(idx, ANIM, SEQUEL_ANIM_TYPE, 0, 1, frame_size);
  Put32(frame + 16, model);
  return (entry*)&pages[idx * PAGE_SIZE + ((page*)&pages[idx * PAGE_SIZE])->entry_offsets[0]];
}

static void Crash2Anim(int idx, eid_t model) {
  Crash2AnimOf(idx, model, 32);
}

static int Found(int game, sequel_frame_group *group) {
  return SequelFrameGroup(pages, sizeof(pages), game, ANIM, group);
}

UTEST(sequel_group, a_crash_2_groups_frame_count_is_its_own) {
  sequel_frame_group group;

  Pages();
  Crash2Group(Groups(0, 12), 21, ANIM, 1);
  Crash2Anim(1, MODEL);
  ASSERT_TRUE(Found(STANDIN_CRASH_2, &group));
  ASSERT_EQ(21, group.frame_count);
}

UTEST(sequel_group, a_crash_2_group_of_1_is_interpolated) {
  sequel_frame_group group;

  Pages();
  Crash2Group(Groups(0, 12), 21, ANIM, 1);
  Crash2Anim(1, MODEL);
  Found(STANDIN_CRASH_2, &group);
  ASSERT_EQ(1, group.interpolated);
}

UTEST(sequel_group, a_crash_2_group_of_0_isnt_interpolated) {
  sequel_frame_group group;

  Pages();
  Crash2Group(Groups(0, 12), 12, ANIM, 0);
  Crash2Anim(1, MODEL);
  Found(STANDIN_CRASH_2, &group);
  ASSERT_EQ(0, group.interpolated);
}

UTEST(sequel_group, a_crash_2_animations_model_is_the_one_its_first_frame_names) {
  sequel_frame_group group;

  Pages();
  Crash2Group(Groups(0, 12), 21, ANIM, 1);
  Crash2Anim(1, MODEL);
  Found(STANDIN_CRASH_2, &group);
  ASSERT_EQ((eid_t)MODEL, group.model);
}

UTEST(sequel_group, a_crash_2_animation_not_in_the_level_isnt_found) {
  sequel_frame_group group;

  Pages();
  Crash2Group(Groups(0, 12), 21, ANIM, 1);
  ASSERT_FALSE(Found(STANDIN_CRASH_2, &group));
}

UTEST(sequel_group, a_crash_2_frame_just_long_enough_to_name_its_model_names_it) {
  sequel_frame_group group;

  Pages();
  Crash2Group(Groups(0, 12), 21, ANIM, 1);
  Crash2AnimOf(1, MODEL, CRASH_2_MODEL_END);
  ASSERT_TRUE(Found(STANDIN_CRASH_2, &group));
}

UTEST(sequel_group, a_crash_2_frame_too_short_to_name_its_model_isnt_read) {
  sequel_frame_group group;

  Pages();
  Crash2Group(Groups(0, 12), 21, ANIM, 1);
  Crash2AnimOf(1, MODEL, CRASH_2_MODEL_END - 4);
  ASSERT_FALSE(Found(STANDIN_CRASH_2, &group));
}

UTEST(sequel_group, a_crash_2_frame_running_past_the_level_isnt_read) {
  sequel_frame_group group;

  Pages();
  Crash2Group(Groups(0, 12), 21, ANIM, 1);
  Crash2AnimOf(1, MODEL, 32)->item_offsets[1] = PAGE_SIZE;
  ASSERT_FALSE(Found(STANDIN_CRASH_2, &group));
}

UTEST(sequel_group, a_crash_2_group_a_byte_short_of_its_item_isnt_read) {
  sequel_frame_group group;

  Pages();
  Crash2Group(Groups(0, 11), 21, ANIM, 1);
  Crash2Anim(1, MODEL);
  ASSERT_FALSE(Found(STANDIN_CRASH_2, &group));
}

UTEST(sequel_group, a_crash_3_group_a_byte_short_of_its_item_isnt_read) {
  sequel_frame_group group;

  Pages();
  Crash3Group(Groups(0, 19), 21, 1, MODEL, ANIM);
  ASSERT_FALSE(Found(STANDIN_CRASH_3, &group));
}

UTEST(sequel_group, every_group_in_the_level_is_listed) {
  sequel_frame_group groups[4];
  uint8_t *item;

  Pages();
  item = Groups(0, 40);
  Crash3Group(item, 21, 1, MODEL, ANIM);
  Crash3Group(item + 20, 9, 0, MODEL, OTHER);
  ASSERT_EQ(2, SequelFrameGroups(pages, sizeof(pages), STANDIN_CRASH_3, groups, 4));
  ASSERT_EQ((eid_t)OTHER, groups[1].anim);
}

UTEST(sequel_group, no_more_groups_are_listed_than_asked_for) {
  sequel_frame_group groups[4];
  uint8_t *item;

  Pages();
  item = Groups(0, 40);
  Crash3Group(item, 21, 1, MODEL, ANIM);
  Crash3Group(item + 20, 9, 0, MODEL, OTHER);
  ASSERT_EQ(1, SequelFrameGroups(pages, sizeof(pages), STANDIN_CRASH_3, groups, 1));
}

UTEST(sequel_group, a_crash_3_animations_model_is_the_one_its_group_names) {
  sequel_frame_group group;

  Pages();
  Crash3Group(Groups(0, 20), 33, 1, MODEL, ANIM);
  ASSERT_TRUE(Found(STANDIN_CRASH_3, &group));
  ASSERT_EQ((eid_t)MODEL, group.model);
}

UTEST(sequel_group, a_crash_3_groups_frame_count_and_interpolation_are_its_own) {
  sequel_frame_group group;

  Pages();
  Crash3Group(Groups(0, 20), 12, 0, MODEL, ANIM);
  Found(STANDIN_CRASH_3, &group);
  ASSERT_EQ(12, group.frame_count);
  ASSERT_EQ(0, group.interpolated);
}

UTEST(sequel_group, a_group_after_other_code_is_found) {
  sequel_frame_group group;
  uint8_t *item;

  Pages();
  item = Groups(0, 32);
  memset(item, 0xAB, 12);
  Crash3Group(item + 12, 33, 1, MODEL, ANIM);
  ASSERT_TRUE(Found(STANDIN_CRASH_3, &group));
}

UTEST(sequel_group, a_group_in_a_later_page_is_found) {
  sequel_frame_group group;

  Pages();
  Groups(0, 20);
  Crash3Group(Groups(1, 20), 33, 1, MODEL, ANIM);
  ASSERT_TRUE(Found(STANDIN_CRASH_3, &group));
}

UTEST(sequel_group, another_animations_group_isnt_its) {
  sequel_frame_group group;

  Pages();
  Crash3Group(Groups(0, 20), 33, 1, MODEL, OTHER);
  ASSERT_FALSE(Found(STANDIN_CRASH_3, &group));
}

UTEST(sequel_group, a_group_whose_interpolation_is_neither_0_nor_1_isnt_one) {
  sequel_frame_group group;

  Pages();
  Crash3Group(Groups(0, 20), 33, 2, MODEL, ANIM);
  ASSERT_FALSE(Found(STANDIN_CRASH_3, &group));
}

UTEST(sequel_group, a_group_of_another_kind_isnt_one) {
  sequel_frame_group group;
  uint8_t *item;

  Pages();
  item = Groups(0, 20);
  Crash3Group(item, 33, 1, MODEL, ANIM);
  Put16(item, 2);
  ASSERT_FALSE(Found(STANDIN_CRASH_3, &group));
}

UTEST(sequel_group, a_group_running_past_its_item_isnt_read) {
  sequel_frame_group group;
  uint8_t *item;

  Pages();
  item = Groups(0, 16);
  Crash3Group(item, 33, 1, MODEL, ANIM);
  ASSERT_FALSE(Found(STANDIN_CRASH_3, &group));
}

/* the item's end, added to where the entry is, wraps past 32 bits to before the page */
UTEST(sequel_group, a_group_item_whose_end_wraps_past_32_bits_isnt_read) {
  sequel_frame_group group;
  entry *en;

  Pages();
  Crash3Group(Groups(0, 20), 21, 1, MODEL, ANIM);
  en = (entry*)&pages[((page*)pages)->entry_offsets[0]];
  en->item_offsets[SEQUEL_FRAME_GROUPS_ITEM + 1] = 0xFFFFFFF0u;
  ASSERT_FALSE(Found(STANDIN_CRASH_3, &group));
}

UTEST(sequel_group, a_group_in_another_item_isnt_read) {
  sequel_frame_group group;

  Pages();
  Crash3Group(Entry(0, OTHER, SEQUEL_OBJECT_TYPE, 4, 6, 20), 33, 1, MODEL, ANIM);
  ASSERT_FALSE(Found(STANDIN_CRASH_3, &group));
}

UTEST(sequel_group, a_group_in_an_entry_that_isnt_code_isnt_read) {
  sequel_frame_group group;

  Pages();
  Crash3Group(Entry(0, OTHER, SEQUEL_MODEL_TYPE, SEQUEL_FRAME_GROUPS_ITEM, 6, 20), 33, 1, MODEL, ANIM);
  ASSERT_FALSE(Found(STANDIN_CRASH_3, &group));
}

UTEST(sequel_group, an_object_of_too_few_items_isnt_read) {
  sequel_frame_group group;

  Pages();
  Crash3Group(Entry(0, OTHER, SEQUEL_OBJECT_TYPE, 4, 5, 20), 33, 1, MODEL, ANIM);
  ASSERT_FALSE(Found(STANDIN_CRASH_3, &group));
}
