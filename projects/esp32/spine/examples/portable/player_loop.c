/* Application-owned platform hooks; implement these on your target. */
#include "openspine/openspine.h"
#include <stdint.h>
extern int board_load_asset(osp_asset *asset);
extern uint16_t *board_framebuffer(int *width, int *height);
extern void board_present_and_wait(uint16_t *pixels, int width, int height);
extern float board_delta_seconds(void);
extern int board_should_exit(void);
int openspine_portable_example(void) {
 osp_asset asset;
 if (!board_load_asset(&asset)) return 1;
 osp_player *player = osp_create(&asset);
 if (!player) return 2;
 if (!osp_play(player, 0, 1)) { osp_destroy(player); return 3; }
 while (!board_should_exit()) {
  int width, height;
  uint16_t *pixels = board_framebuffer(&width, &height);
  osp_update(player, board_delta_seconds());
  /* Replace x/y/scale with bounds fitted to your display. */
  osp_render(player, pixels, width, height, width * .5f, height * .8f, 1, 0);
  board_present_and_wait(pixels, width, height);
 }
 osp_destroy(player);
 return 0;
}
