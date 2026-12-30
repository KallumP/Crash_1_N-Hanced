#include <string.h>
#include "utest.h"
#include "launcher/extraction.h"

static extraction job;

/* as it's left once it's done: the files extracted, or -1 */
static void Finished(int file_count) {
  memset(&job, 0, sizeof(job));
  job.file_count = file_count;
}

UTEST(extraction, one_never_started_isnt_unfinished) {
  Finished(0);
  ASSERT_FALSE(IsExtractionUnfinished(&job));
}

UTEST(extraction, one_that_worked_isnt_unfinished) {
  Finished(76);
  ASSERT_FALSE(IsExtractionUnfinished(&job));
}

UTEST(extraction, one_that_failed_is_unfinished) {
  Finished(-1);
  ASSERT_TRUE(IsExtractionUnfinished(&job));
}

UTEST(extraction, one_running_is_unfinished) {
  memset(&job, 0, sizeof(job));
  ASSERT_TRUE(StartExtraction(&job, "no such disc.bin", "no such folder", 2));
  EXPECT_TRUE(IsExtractionUnfinished(&job));
  while (!UpdateExtraction(&job)) { SDL_Delay(1); }
}
