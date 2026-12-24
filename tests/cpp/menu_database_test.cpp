#include <assert.h>
#include <stdio.h>
#include "../../firmware/minespclone/src/ui/menu_database.h"

static const char playName[] PROGMEM = "Play Game";
static const char playDescription[] PROGMEM =
    "\033[36mOpen a saved world\033[0m or set up a world.\n"
    "Choose slot and mode before entering.";

static const MenuDescriptor descriptors[] PROGMEM = {
  {
    MENU_ITEM_MAIN_PLAY_GAME,
    playName,
    playDescription,
    MENU_ACTION_ENTER_MENU,
    { MENU_PARAM_MENU_PAGE, { MENU_PAGE_PLAY_GAME } }
  }
};

int main() {
  MenuDescriptor item = {};
  menuDatabaseRead(&descriptors[0], item);

  assert(item.id == MENU_ITEM_MAIN_PLAY_GAME);
  assert(menuDatabaseIdValid(item.id));
  assert(menuDatabaseIdValid(MENU_ITEM_CL_BACK));
  assert(!menuDatabaseIdValid(MENU_ITEM_NONE));
  assert(!menuDatabaseIdValid(MENU_ITEM_COUNT));
  assert(item.action == MENU_ACTION_ENTER_MENU);
  assert(item.parameter.type == MENU_PARAM_MENU_PAGE);
  assert(item.parameter.value.page == MENU_PAGE_PLAY_GAME);

  const char expected[] = "Play Game";
  for (size_t i = 0; i < sizeof(expected); ++i)
    assert(menuDatabaseReadChar(item.name, i) == expected[i]);

  // Confirm the ANSI-prefixed description survives the flash-safe byte reader.
  assert(menuDatabaseReadChar(item.description, 0) == '\033');
  assert(menuDatabaseReadChar(item.description, 1) == '[');
  assert(menuDatabaseReadChar(item.description, 2) == '3');
  assert(menuDatabaseReadChar(item.description, 3) == '6');
  assert(menuDatabaseReadChar(item.description, 4) == 'm');

  puts("menu_database_test: PASS");
  return 0;
}
