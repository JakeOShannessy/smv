#include "colorbars.h"
#include "dmalloc.h"
#include "file_util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// These are tests so we'll always want the asserts to run
#undef NDEBUG
#include <assert.h>

int MakeUniformScalebarTicks(scalebarticks *sbt, float start, float end,
                             int n_ticks, int ndecimals, int fixed_point);
int MakeNonUniformScalebarTicks(scalebarticks *sbt, float *ticks, int n_ticks,
                                float start, float end, int ndecimals,
                                int fixed_point);
void FreeScalebarTicks(scalebarticks *sbt);

// TODO: add a test that tick values are converted to the selected display unit,
// not just the unit name. E.g., a temperature scale bar switched from C to F
// should label 100 C as 212 F. This applies to every data type shown on a scale
// bar. The conversion currently lives (or is missing) in smokeview's
// colortimebar.c, so it will need to be callable from a test.

int main(int argc, char **argv) {
  initMALLOC();
  SetStdOut(stdout);
  {
    scalebarticks sbt = {0};
    int ret = MakeUniformScalebarTicks(&sbt, 5, 10, 3, 3, 0);
    assert(!ret);
    assert(sbt.n_ticks == 3);
    for(int i = 0; i < sbt.n_ticks; i++) {
      fprintf(stderr, "[%d]: %f: %s\n", i, sbt.ticks[i], sbt.tick_labels[i]);
    }
    FreeScalebarTicks(&sbt);
  }
  {
    scalebarticks sbt = {0};
    float ticks[3] = {5.0, 9.0, 10.0};
    int ret = MakeNonUniformScalebarTicks(&sbt, ticks, 3, 5.0, 10.0, 3, 0);
    assert(!ret);
    assert(sbt.n_ticks == 3);
    for(int i = 0; i < sbt.n_ticks; i++) {
      fprintf(stderr, "[%d]: %f: %s\n", i, sbt.ticks[i], sbt.tick_labels[i]);
    }
    FreeScalebarTicks(&sbt);
  }
  {
    scalebarticks sbt = {0};
    // Monotonic decreasing is ok.
    float ticks[3] = {10.0, 9.0, 5.0};
    int ret = MakeNonUniformScalebarTicks(&sbt, ticks, 3, 10.0, 5.0, 3, 0);
    assert(!ret);
    assert(sbt.n_ticks == 3);
    for(int i = 0; i < sbt.n_ticks; i++) {
      fprintf(stderr, "[%d]: %f: %s\n", i, sbt.ticks[i], sbt.tick_labels[i]);
    }
    FreeScalebarTicks(&sbt);
  }
  {
    scalebarticks sbt = {0};
    float ticks[3] = {5.0, 5.0, 10.0};
    int ret = MakeNonUniformScalebarTicks(&sbt, ticks, 3, 5.0, 10.0, 3, 0);
    // We've specified ticks where two values are the same, this should be
    // invalid. The return code should be 2.
    assert(ret == 2);
    // No ticks should be assigned and entries should be null
    assert(sbt.n_ticks == 0);
    assert(sbt.ticks == NULL);
    assert(sbt.tick_labels == NULL);
    FreeScalebarTicks(&sbt);
  }
  {
    scalebarticks sbt = {0};
    float ticks[3] = {5.0, 4.0, 10.0};
    int ret = MakeNonUniformScalebarTicks(&sbt, ticks, 3, 5.0, 10.0, 3, 0);
    // We've specified ticks which are not monotonic, this should be
    // invalid. The return code should be 2.
    assert(ret == 2);
    // No ticks should be assigned and entries should be null
    assert(sbt.n_ticks == 0);
    assert(sbt.ticks == NULL);
    assert(sbt.tick_labels == NULL);
    FreeScalebarTicks(&sbt);
  }
  return 0;
}
