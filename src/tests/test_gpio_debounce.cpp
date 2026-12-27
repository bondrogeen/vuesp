// Unit test for the GPIO debounce state machine (src/gpio/gpioDebounce.h).
#include <assert.h>
#include <stdint.h>

#include "../gpio/gpioDebounce.h"

int main() {
  // Debounce disabled: a changed sample is accepted immediately, an equal
  // sample is ignored, and nothing stays pending.
  {
    IGpioDebounce immediate = {};
    assert(immediate.sample(false, 0, 1, 100));
    assert(!immediate.isPending);
    assert(!immediate.sample(false, 1, 1, 100));
  }

  // Debounce enabled: a changed sample schedules a deadline and is accepted
  // only once the deadline is reached.
  {
    IGpioDebounce delayed = {};
    assert(!delayed.sample(true, 0, 1, 100));
    assert(delayed.isPending);
    assert(delayed.deadline == 120);
    assert(!delayed.sample(true, 0, 1, 110));
    assert(delayed.isPending);
    assert(!delayed.sample(true, 0, 1, 119));
    assert(delayed.isPending);
    assert(delayed.deadline == 120);
    assert(delayed.sample(true, 0, 1, 120));
    assert(!delayed.isPending);
  }

  // A sample equal to the accepted value cancels a pending change; a new
  // changed sample afterwards schedules a fresh deadline.
  {
    IGpioDebounce cancel = {};
    assert(!cancel.sample(true, 0, 1, 100));
    assert(cancel.isPending);
    assert(!cancel.sample(true, 0, 0, 105));
    assert(!cancel.isPending);
    assert(!cancel.sample(true, 0, 1, 110));
    assert(cancel.isPending);
    assert(cancel.deadline == 130);
    assert(!cancel.sample(true, 0, 1, 129));
    assert(cancel.isPending);
    assert(cancel.sample(true, 0, 1, 130));
    assert(!cancel.isPending);
  }

  // Independent states keep their own deadlines.
  {
    IGpioDebounce first = {};
    IGpioDebounce second = {};
    assert(!first.sample(true, 0, 1, 100));
    assert(!second.sample(true, 0, 1, 105));
    assert(first.deadline == 120);
    assert(second.deadline == 125);
    assert(first.sample(true, 0, 1, 120));
    assert(!first.isPending);
    assert(!second.sample(true, 0, 1, 124));
    assert(second.isPending);
    assert(second.sample(true, 0, 1, 125));
    assert(!second.isPending);
  }

  // Deadline arithmetic wraps around uint32_t overflow.
  {
    IGpioDebounce wrap = {};
    assert(!wrap.sample(true, 0, 1, UINT32_MAX - 19));
    assert(wrap.isPending);
    assert(wrap.deadline == 0);
    assert(!wrap.sample(true, 0, 1, UINT32_MAX));
    assert(wrap.isPending);
    assert(wrap.sample(true, 0, 1, 0));
    assert(!wrap.isPending);
  }

  return 0;
}
