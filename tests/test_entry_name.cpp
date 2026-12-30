#include "utest.h"
#include "ns.h"
#include "pc/entry_name.h"

UTEST(entry_name, a_name_is_the_same_entry_as_the_game_makes_it) {
  static const char *const names[] = { "01234", "56789", "abcde", "fghij", "klmno", "pqrst", "uvwxy", "zABCD", "EFGHI",
    "JKLMN", "OPQRS", "TUVWX", "YZ_!0" }; /* every letter a name can have */
  size_t i;

  for (i=0;i<sizeof(names)/sizeof(names[0]);i++)
    EXPECT_EQ(NSStringToEID(names[i]), EntryNameToEid(names[i]));
}
