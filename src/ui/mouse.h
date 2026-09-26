#ifndef QSTM_MOUSE_H
#define QSTM_MOUSE_H

#include <xcb/xcb.h>

void mouse_on_press(xcb_button_press_event_t *e);
#endif
