#include "../src/DisplayPages.h"
#include <cassert>
#include <initializer_list>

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
  assert(pages.page == visiblePage);
  pages.tick(mode, false, 91100);
  pages.tick(mode, false, 91140);
  assert(pages.page == (mode == ButtonOnly ? visiblePage + 1 : visiblePage));
  if (mode == AutoScroll) {
    assert(!pages.tick(mode, false, 100049));
    assert(pages.tick(mode, false, 100050));
  }
  pages.tick(mode, false, 151139);
  assert(!pages.asleep);
  pages.tick(mode, false, 151140);
  assert(pages.asleep);
}

static void checkHold(DisplayMode mode, uint32_t start) {
  DisplayPages pages;
  pages.tick(mode, true, start);
  pages.tick(mode, true, start + 40);
  assert(!pages.asleep);
  const auto page = pages.page;
  pages.tick(mode, true, start + 4999);
  assert(!pages.pairingRequested);
  pages.tick(mode, true, start + 5000);
  assert(pages.pairingRequested && pages.page == page);
  pages.tick(mode, true, start + 6100);
  assert(!pages.pairingRequested);
  pages.tick(mode, false, start + 7000);
  pages.tick(mode, false, start + 7040);
  assert(!pages.pairingRequested && pages.page == page);
}

int main() {
  for (auto mode : {HomeOnly, AutoScroll, ButtonOnly}) {
    checkHold(mode, 100);
    checkHold(mode, 90000);
    checkHold(mode, UINT32_MAX - 2000);
  }
  checkSleep(HomeOnly);
  checkSleep(AutoScroll);
  checkSleep(ButtonOnly);
  DisplayPages pages;
  for (unsigned i = 1; i <= 7; ++i) {
    pages.tick(ButtonOnly, false, i * 1000);
    pages.tick(ButtonOnly, false, i * 1000 + 40);
    pages.tick(ButtonOnly, true, i * 1000 + 50);
    assert(!pages.tick(ButtonOnly, true, i * 1000 + 90));
    pages.tick(ButtonOnly, false, i * 1000 + 140);
    assert(pages.tick(ButtonOnly, false, i * 1000 + 180));
    assert(pages.page == i % 7);
  }
}
