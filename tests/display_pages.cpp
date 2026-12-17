#include "../src/DisplayPages.h"
#include <cassert>

static void checkSleep(DisplayMode mode) {
  DisplayPages pages;
  pages.tick(mode, false, 59999);
  assert(!pages.asleep);
  const unsigned visiblePage = pages.page;
  assert(!pages.tick(mode, false, 60000) && pages.asleep);
  assert(!pages.tick(mode, true, 90000));
  assert(!pages.tick(mode, false, 90005));
  assert(!pages.tick(mode, true, 90010));
  assert(pages.tick(mode, true, 90050));
  assert(!pages.asleep && pages.page == visiblePage);
  assert(!pages.tick(mode, true, 90500));
  pages.tick(mode, false, 90600);
  pages.tick(mode, false, 90640);
  pages.tick(mode, true, 91000);
  pages.tick(mode, true, 91040);
  assert(pages.page == (mode == ButtonOnly ? visiblePage + 1 : visiblePage));
  if (mode == AutoScroll) {
    assert(!pages.tick(mode, false, 100049));
    assert(pages.tick(mode, false, 100050));
  }
  pages.tick(mode, false, 151039);
  assert(!pages.asleep);
  pages.tick(mode, false, 151040);
  assert(pages.asleep);
}

int main() {
  checkSleep(HomeOnly);
  checkSleep(AutoScroll);
  checkSleep(ButtonOnly);
  DisplayPages pages;
  for (unsigned i = 1; i <= 7; ++i) {
    pages.tick(ButtonOnly, false, i * 1000);
    pages.tick(ButtonOnly, false, i * 1000 + 40);
    pages.tick(ButtonOnly, true, i * 1000 + 50);
    assert(pages.tick(ButtonOnly, true, i * 1000 + 90));
    assert(pages.page == i % 7);
  }
}
