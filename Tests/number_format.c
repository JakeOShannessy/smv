#include "colorbars.h"
#include "dmalloc.h"
#include "file_util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// These are tests so we'll always want the asserts to run
#undef NDEBUG
#include <assert.h>

int main(int argc, char **argv) {
  initMALLOC();
  SetStdOut(stdout);
  {
    char *c_val = malloc(1024 * sizeof(char));
    Float2String(c_val, 55000000, 10, 0);
    fprintf(stderr, "%s\n", c_val);
    assert(strcmp(c_val,"5.5E7")==0);
  }

  return 0;
}
