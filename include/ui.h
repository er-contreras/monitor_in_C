/* ui.h -- terminal rendering for the control station. */
#ifndef UI_H
#define UI_H

#include "station.h"

#include <stddef.h>

#define UI_BOX_WIDTH 46

void ui_begin(unsigned interval_sec);
void ui_end(void);
void ui_draw(const station_state_t *st);

/* Format seconds as "Nd HH:MM:SS" or "HH:MM:SS". */
void ui_format_uptime(double sec, char *buf, size_t len);

#endif /* UI_H */