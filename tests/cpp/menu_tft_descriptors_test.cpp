#include <assert.h>
#include <stdio.h>
#include "../../firmware/minespclone/menu_tft_descriptions.h"

int main() {
  const unsigned count = sizeof(menu_tft_descriptions) / sizeof(menu_tft_descriptions[0]);
  assert(count >= 30);
  bool sawAnsi = false, sawMultiline = false;
  for (unsigned i = 0; i < count; ++i) {
    MenuDescriptor d = {};
    menuDatabaseRead(&menu_tft_descriptions[i], d);
    assert(menuDatabaseIdValid(d.id));
    assert(d.description != nullptr);
    assert(menuDatabaseReadChar(d.description, 0) != '\0');
    for (size_t n = 0; n < 256; ++n) {
      char c = menuDatabaseReadChar(d.description, n);
      if (!c) break;
      if ((unsigned char)c == 27) sawAnsi = true;
      if (c == '\n') sawMultiline = true;
    }
  }
  assert(sawAnsi && sawMultiline);
  assert(menuTftDescriptionForId(MENU_ITEM_MAIN_PLAY_GAME) != nullptr);
  assert(menuTftDescriptionForId(MENU_ITEM_PLAY_BACK) == nullptr);
  puts("menu_tft_descriptors_test: PASS");
}
