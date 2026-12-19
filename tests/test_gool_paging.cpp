#include "utest.h"
#include "ns.h"
#include "pc/gool_paging.h"
#include "test_gool_object.h"

/* an entry already in memory: its table entry holds a pointer, which is never odd like a page id */
static nsd_pte loaded_pte;
static entry_ref loaded_ref;

static uint32_t *LoadedEntryRef() {
  memset(&loaded_pte, 0, sizeof(loaded_pte));
  memset(&loaded_ref, 0, sizeof(loaded_ref));
  loaded_ref.pte = &loaded_pte;
  return reinterpret_cast<uint32_t*>(&loaded_ref);
}

UTEST(gool_paging, asking_whether_an_entry_is_loaded_pushes_one_answer) {
  MakeObject(OTHER_EXEC_EID, 0);
  obj.sp = &obj.regs[0];
  GoolPagingOp(&obj, GOOL_PAGING_IS_LOADED, LoadedEntryRef());
  ASSERT_EQ(1, (int)(obj.sp - &obj.regs[0]));
}

UTEST(gool_paging, asking_about_a_loaded_entry_answers_that_it_is_loaded) {
  MakeObject(OTHER_EXEC_EID, 0);
  obj.sp = &obj.regs[0];
  GoolPagingOp(&obj, GOOL_PAGING_IS_LOADED, LoadedEntryRef());
  ASSERT_EQ(1u, obj.regs[0]);
}
