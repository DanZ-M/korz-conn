/* korz-conn public interface: the connections screen (state for displays, commands for behaviors) */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <zmk/event_manager.h>

#define KORZ_CONN_ROWS 8       /* rows a window can show: hosts 1 - 8, devices 1 - 4, menu 4 */
#define KORZ_CONN_NAME_MAX 12  /* characters of a host or device name */

/* raised whenever anything the display shows changes */
struct korz_conn_changed {
	bool open;
};

ZMK_EVENT_DECLARE(korz_conn_changed);

enum korz_conn_window {
	KORZ_CONN_MENU,
	KORZ_CONN_HOSTS,
	KORZ_CONN_DEVICES,
};

struct korz_conn_row {
	char name[20];  /* left: marker, number and name */
	char state[12]; /* right */
};

struct korz_conn_view {
	bool open;       /* the screen is on */
	uint8_t window;  /* enum korz_conn_window */
	uint8_t rows_n;  /* rows filled in rows[] */
	int8_t sel;      /* the row with the cursor */
	bool editing;    /* a name is being typed */
	char title[24];  /* top bar, left */
	char hint[2][28]; /* the two lines at the bottom */
	char line[28];   /* the line above the hints: the name being typed, a question or a message */
	struct korz_conn_row rows[KORZ_CONN_ROWS];
};

void korz_conn_get_view(struct korz_conn_view *v);

/* commands of &conn, see dt-bindings/korz/conn.h */
void korz_conn_command(uint8_t cmd);
bool korz_conn_is_open(void);
