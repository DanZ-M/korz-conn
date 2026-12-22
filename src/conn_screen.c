/*
 * korz-conn: the connections screen. A full-screen window (drawn by korz-epaper) like the
 * calculator: a menu with HOSTS (the Bluetooth profiles to computers), DEVICES (the device slots of
 * korz-caliper) and a clear-all for each. While it is open it takes keys from the keyboard (arrows,
 * Enter, Esc, letters, digits, Backspace, Delete); everything else goes on to the computer. It reads
 * keycodes, so it works from any layer (qwerty, number, ...) whatever layer is on.
 *
 * Names of hosts and devices (12 characters) are typed on this screen and saved in the dongle
 * (settings "korz_conn/h<n>", "korz_conn/d<n>"); without one the default of conn_config.h /
 * caliper_config.h is used.
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/settings/settings.h>
#include <stdio.h>
#include <string.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/ble.h>
#include <dt-bindings/zmk/hid_usage_pages.h>
#include <dt-bindings/zmk/modifiers.h>
#include <korz/conn.h>
#include <dt-bindings/korz/conn.h>

#include "conn_config_load.h"

#if IS_ENABLED(CONFIG_KORZ_CALIPER)
#include <korz/caliper.h>
#endif

LOG_MODULE_DECLARE(korz_conn, CONFIG_KORZ_CONN_LOG_LEVEL);

ZMK_EVENT_IMPL(korz_conn_changed);

#define HOSTS_MAX 8
#define DEVS_MAX 4

static const char *const host_default[HOSTS_MAX] = {
	CONN_HOST_0_NAME, CONN_HOST_1_NAME, CONN_HOST_2_NAME, CONN_HOST_3_NAME,
	CONN_HOST_4_NAME, CONN_HOST_5_NAME, CONN_HOST_6_NAME, CONN_HOST_7_NAME,
};

static K_MUTEX_DEFINE(lock);

static struct {
	bool open;
	uint8_t win;
	int8_t sel;
	bool editing;
	char edit[KORZ_CONN_NAME_MAX + 1];
	uint8_t confirm; /* 0 none, 1 clear all hosts, 2 clear all devices */
	char msg[28];
} s;

static char host_name[HOSTS_MAX][KORZ_CONN_NAME_MAX + 1]; /* typed names; "" = the default */
static char dev_name[DEVS_MAX][KORZ_CONN_NAME_MAX + 1];

/* special keys, away from the characters */
enum { K_NONE = 0, K_UP = 256, K_DOWN, K_ENTER, K_ESC, K_BKSP, K_DEL };

/* ---- what there is ---- */

static int hosts_n(void)
{
	return MIN(ZMK_BLE_PROFILE_COUNT, HOSTS_MAX);
}

static int devs_n(void)
{
#if IS_ENABLED(CONFIG_KORZ_CALIPER)
	return MIN((int)korz_caliper_slot_count(), DEVS_MAX);
#else
	return 0;
#endif
}

static int rows_in(uint8_t win)
{
	switch (win) {
	case KORZ_CONN_HOSTS:
		return hosts_n();
	case KORZ_CONN_DEVICES:
		return devs_n();
	default:
		return 4;
	}
}

static const char *host_label(int i)
{
	return host_name[i][0] ? host_name[i] : host_default[i];
}

static const char *dev_label(int i)
{
	if (dev_name[i][0]) {
		return dev_name[i];
	}
#if IS_ENABLED(CONFIG_KORZ_CALIPER)
	return korz_caliper_slot_name(i);
#else
	return "";
#endif
}

static const char *host_state(int i)
{
	if (zmk_ble_profile_is_connected(i)) {
		return "CONNECTED";
	}
	return zmk_ble_profile_is_open(i) ? "FREE" : "BONDED";
}

#if IS_ENABLED(CONFIG_KORZ_CALIPER)
static const char *dev_state(int i)
{
	if (!korz_caliper_slot_is_enabled(i)) {
		return "OFF";
	}
	switch (korz_caliper_slot_state(i)) {
	case KORZ_CALIPER_SEARCHING:
		if (!korz_caliper_slot_is_paired(i)) {
			return "PAIRING";
		}
		return korz_caliper_slot_is_always(i) ? "ALWAYS" : "LOOKING";
	case KORZ_CALIPER_HUNTING:
		return "HUNTING";
	case KORZ_CALIPER_SETUP:
		return "SETUP";
	case KORZ_CALIPER_READY:
		return "CONNECTED";
	case KORZ_CALIPER_RESTING:
		return korz_caliper_slot_is_paired(i) ? "RESTING" : "EMPTY";
	default:
		return "OFF";
	}
}
#endif

static int hosts_bonded(void)
{
	int n = 0;

	for (int i = 0; i < hosts_n(); i++) {
		n += !zmk_ble_profile_is_open(i);
	}
	return n;
}

static int devs_paired(void)
{
	int n = 0;

#if IS_ENABLED(CONFIG_KORZ_CALIPER)
	for (int i = 0; i < devs_n(); i++) {
		n += korz_caliper_slot_is_paired(i);
	}
#endif
	return n;
}

/* ---- saved names ---- */

static int conn_set(const char *name, size_t len, settings_read_cb read_cb, void *cb_arg)
{
	char (*table)[KORZ_CONN_NAME_MAX + 1];
	int max;

	if (name[0] == 'h') {
		table = host_name;
		max = HOSTS_MAX;
	} else if (name[0] == 'd') {
		table = dev_name;
		max = DEVS_MAX;
	} else {
		return -ENOENT;
	}
	int i = name[1] - '0';

	if (i < 0 || i >= max || name[2] != '\0' || len > KORZ_CONN_NAME_MAX) {
		return -EINVAL;
	}
	memset(table[i], 0, KORZ_CONN_NAME_MAX + 1);
	if (len > 0 && read_cb(cb_arg, table[i], len) < 0) {
		table[i][0] = '\0';
	}
	return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(korz_conn, "korz_conn", NULL, conn_set, NULL, NULL);

static void save_name(char kind, int i, const char *text)
{
	char key[16];

	snprintf(key, sizeof(key), "korz_conn/%c%d", kind, i);
	int err = settings_save_one(key, text, strlen(text)); /* length 0 deletes it */

	if (err) {
		LOG_WRN("saving %s failed (%d)", key, err);
	}
}

/* ---- actions ---- */

static void say(const char *text)
{
	snprintf(s.msg, sizeof(s.msg), "%s", text);
}

static void open_screen(void)
{
	s.open = true;
	s.win = KORZ_CONN_MENU;
	s.sel = 0;
	s.editing = false;
	s.confirm = 0;
	s.msg[0] = '\0';
}

static void start_edit(void)
{
	snprintf(s.edit, sizeof(s.edit), "%s",
		 s.win == KORZ_CONN_HOSTS ? host_label(s.sel) : dev_label(s.sel));
	s.editing = true;
}

static void finish_edit(void)
{
	/* a name equal to the default is kept as "no name": the default can change in the config */
	bool host = s.win == KORZ_CONN_HOSTS;
	const char *def = host ? host_default[s.sel]
#if IS_ENABLED(CONFIG_KORZ_CALIPER)
			       : korz_caliper_slot_name(s.sel);
#else
			       : "";
#endif
	char *dst = host ? host_name[s.sel] : dev_name[s.sel];

	if (strcmp(s.edit, def) == 0) {
		s.edit[0] = '\0';
	}
	snprintf(dst, KORZ_CONN_NAME_MAX + 1, "%s", s.edit);
	save_name(host ? 'h' : 'd', s.sel, dst);
	s.editing = false;
	say("NAME SAVED");
}

static void do_clear(void)
{
	if (s.confirm == 1) {
		zmk_ble_clear_all_bonds();
		say("ALL HOSTS CLEARED");
	} else {
#if IS_ENABLED(CONFIG_KORZ_CALIPER)
		for (int i = 0; i < devs_n(); i++) {
			korz_caliper_slot_forget(i);
		}
#endif
		say("ALL DEVICES CLEARED");
	}
	s.confirm = 0;
}

static void act_host(int k)
{
	int i = s.sel;

	switch (k) {
	case K_ENTER:
		if (zmk_ble_prof_select(i) == 0) {
			say("HOST SELECTED");
		}
		break;
	case 'F':
		if (zmk_ble_profile_is_open(i)) {
			say("ALREADY FREE");
			break;
		}
		if (i != zmk_ble_active_profile_index() && zmk_ble_prof_select(i) != 0) {
			break;
		}
		zmk_ble_clear_bonds();
		say("HOST FORGOTTEN");
		break;
	case 'E':
		start_edit();
		break;
	}
}

#if IS_ENABLED(CONFIG_KORZ_CALIPER)
static void act_device(int k)
{
	int i = s.sel;

	switch (k) {
	case K_ENTER:
	case 'S':
		korz_caliper_slot_set_enabled(i, true);
		korz_caliper_slot_search(i);
		say("SEARCHING");
		break;
	case 'R':
		korz_caliper_slot_rest(i);
		say(korz_caliper_slot_is_always(i) ? "A STOPS ALWAYS" : "RESTING");
		break;
	case 'F':
		korz_caliper_slot_forget(i);
		say("DEVICE FORGOTTEN");
		break;
	case 'O':
		korz_caliper_slot_set_enabled(i, !korz_caliper_slot_is_enabled(i));
		break;
	case 'A':
		if (!korz_caliper_slot_is_paired(i)) {
			say("PAIR A DEVICE FIRST");
			break;
		}
		korz_caliper_slot_set_always(i, !korz_caliper_slot_is_always(i));
		say(korz_caliper_slot_is_always(i) ? "ALWAYS LOOKING" : "ONLY IN SEARCH");
		break;
	case 'E':
		start_edit();
		break;
	}
}
#endif

static void act_menu(int k)
{
	if (k != K_ENTER) {
		return;
	}
	switch (s.sel) {
	case 0:
		s.win = KORZ_CONN_HOSTS;
		s.sel = MIN(MAX(zmk_ble_active_profile_index(), 0), hosts_n() - 1);
		break;
	case 1:
		if (devs_n() == 0) {
			say("NO DEVICE SLOTS");
			break;
		}
		s.win = KORZ_CONN_DEVICES;
		s.sel = 0;
		break;
	case 2:
		s.confirm = 1;
		break;
	case 3:
		if (devs_n() == 0) {
			say("NO DEVICE SLOTS");
			break;
		}
		s.confirm = 2;
		break;
	}
}

/* one key, with the lock held */
static void act(int k)
{
	if (s.editing) {
		size_t n = strlen(s.edit);

		switch (k) {
		case K_ENTER:
			finish_edit();
			break;
		case K_ESC:
			s.editing = false;
			break;
		case K_BKSP:
			if (n > 0) {
				s.edit[n - 1] = '\0';
			}
			break;
		case K_DEL:
			s.edit[0] = '\0';
			break;
		default:
			if (k > ' ' - 1 && k < 127 && n < KORZ_CONN_NAME_MAX) {
				s.edit[n] = (char)k;
				s.edit[n + 1] = '\0';
			}
			break;
		}
		return;
	}
	s.msg[0] = '\0';
	if (s.confirm) {
		if (k == K_ENTER) {
			do_clear();
		} else if (k == K_ESC) {
			s.confirm = 0;
		}
		return;
	}
	int n = rows_in(s.win);

	switch (k) {
	case K_UP:
		s.sel = (s.sel + n - 1) % MAX(n, 1);
		return;
	case K_DOWN:
		s.sel = (s.sel + 1) % MAX(n, 1);
		return;
	case K_ESC:
		if (s.win == KORZ_CONN_MENU) {
			s.open = false;
		} else {
			s.sel = s.win == KORZ_CONN_HOSTS ? 0 : 1;
			s.win = KORZ_CONN_MENU;
		}
		return;
	}
	switch (s.win) {
	case KORZ_CONN_MENU:
		act_menu(k);
		break;
	case KORZ_CONN_HOSTS:
		act_host(k);
		break;
#if IS_ENABLED(CONFIG_KORZ_CALIPER)
	case KORZ_CONN_DEVICES:
		act_device(k);
		break;
#endif
	}
}

static void changed(void)
{
	raise_korz_conn_changed((struct korz_conn_changed){.open = s.open});
}

bool korz_conn_is_open(void)
{
	return s.open;
}

void korz_conn_command(uint8_t cmd)
{
	bool was;

	k_mutex_lock(&lock, K_FOREVER);
	was = s.open;
	switch (cmd) {
	case CONN_TOGGLE:
		if (s.open) {
			s.open = false;
		} else {
			open_screen();
		}
		break;
	case CONN_OPEN:
		if (!s.open) {
			open_screen();
		}
		break;
	case CONN_CLOSE:
		s.open = false;
		break;
	case CONN_UP:
		if (s.open) {
			act(K_UP);
		}
		break;
	case CONN_DOWN:
		if (s.open) {
			act(K_DOWN);
		}
		break;
	case CONN_ENTER:
		if (s.open) {
			act(K_ENTER);
		}
		break;
	case CONN_ESC:
		if (s.open) {
			act(K_ESC);
		}
		break;
	}
	bool now = s.open;

	k_mutex_unlock(&lock);
	if (was || now) {
		changed();
	}
}

/* ---- keys ---- */

static uint32_t taken[256 / 32];

static int key_of(uint32_t id, bool shift)
{
	if (id >= 0x04 && id <= 0x1D) { /* A - Z */
		return 'A' + (int)(id - 0x04);
	}
	if (id >= 0x1E && id <= 0x26) { /* 1 - 9 */
		return '1' + (int)(id - 0x1E);
	}
	if (id >= 0x59 && id <= 0x61) { /* keypad 1 - 9 */
		return '1' + (int)(id - 0x59);
	}
	switch (id) {
	case 0x27:
	case 0x62:
		return '0';
	case 0x2C:
		return ' ';
	case 0x2D:
		return shift ? '_' : '-';
	case 0x56:
		return '-';
	case 0x37:
	case 0x63:
		return '.';
	case 0x28:
	case 0x58:
		return K_ENTER;
	case 0x29:
		return K_ESC;
	case 0x2A:
		return K_BKSP;
	case 0x4C:
		return K_DEL;
	case 0x52:
		return K_UP;
	case 0x51:
		return K_DOWN;
	}
	return K_NONE;
}

static bool shift_down; /* our own Shift: the keyboard's Shift is swallowed while the screen is open */

static int on_keycode(const zmk_event_t *eh)
{
	const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);

	if (ev == NULL) {
		return ZMK_EV_EVENT_BUBBLE;
	}
	bool keyboard = ev->usage_page == HID_USAGE_KEY && ev->keycode <= 0xFF;
	uint32_t id = ev->keycode;
	uint32_t bit = BIT(id % 32);

	if (!ev->state) {
		/* a release is swallowed only for a key that was pressed while the screen was open; a key
		 * pressed before stays down on the computer until its own release gets through */
		if (keyboard && (taken[id / 32] & bit)) {
			taken[id / 32] &= ~bit;
			if (id == 0xE1 || id == 0xE5) {
				shift_down = false;
			}
			return ZMK_EV_EVENT_HANDLED;
		}
		return ZMK_EV_EVENT_BUBBLE;
	}
	if (!s.open) {
		return ZMK_EV_EVENT_BUBBLE;
	}
	/* while the screen is open no key reaches the computer */
	if (!keyboard) {
		return ZMK_EV_EVENT_HANDLED; /* consumer keys and the like: only the press is held back */
	}
	taken[id / 32] |= bit;
	if (id == 0xE1 || id == 0xE5) { /* Shift */
		shift_down = true;
		return ZMK_EV_EVENT_HANDLED;
	}
	int k = key_of(id, shift_down || (ev->implicit_modifiers & (MOD_LSFT | MOD_RSFT)));

	if (k == K_NONE) {
		return ZMK_EV_EVENT_HANDLED; /* modifiers, F keys, Tab ...: nothing, and not to the computer */
	}
	k_mutex_lock(&lock, K_FOREVER);
	act(k);
	k_mutex_unlock(&lock);
	changed();
	return ZMK_EV_EVENT_HANDLED;
}

ZMK_LISTENER(korz_conn_keys, on_keycode);
ZMK_SUBSCRIPTION(korz_conn_keys, zmk_keycode_state_changed);

/* a link or a profile changes while the screen is on: draw it again */
static int on_link(const zmk_event_t *eh)
{
	if (s.open) {
		changed();
	}
	return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(korz_conn_link, on_link);
ZMK_SUBSCRIPTION(korz_conn_link, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(korz_conn_link, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_KORZ_CALIPER)
ZMK_SUBSCRIPTION(korz_conn_link, korz_caliper_changed);
#endif

/* ---- the view ---- */

static void put(struct korz_conn_view *v, int i, const char *name, const char *state)
{
	snprintf(v->rows[i].name, sizeof(v->rows[i].name), "%s", name);
	snprintf(v->rows[i].state, sizeof(v->rows[i].state), "%s", state);
}

void korz_conn_get_view(struct korz_conn_view *v)
{
	char a[32], b[16];

	memset(v, 0, sizeof(*v));
	k_mutex_lock(&lock, K_FOREVER);
	v->open = s.open;
	v->window = s.win;
	v->sel = s.sel;
	v->editing = s.editing;
	v->rows_n = rows_in(s.win);
	if (!s.open) {
		k_mutex_unlock(&lock);
		return;
	}
	switch (s.win) {
	case KORZ_CONN_MENU:
		snprintf(v->title, sizeof(v->title), "CONNECTIONS");
		snprintf(b, sizeof(b), "%d PAIRED", hosts_bonded());
		put(v, 0, "HOSTS", b);
		snprintf(b, sizeof(b), "%d PAIRED", devs_paired());
		put(v, 1, "DEVICES", devs_n() ? b : "NONE");
		put(v, 2, "CLEAR ALL HOSTS", "");
		put(v, 3, "CLEAR ALL DEVICES", "");
		snprintf(v->hint[0], sizeof(v->hint[0]), "UP/DOWN pick  ENT open");
		snprintf(v->hint[1], sizeof(v->hint[1]), "ESC close");
		break;
	case KORZ_CONN_HOSTS:
		snprintf(v->title, sizeof(v->title), "HOSTS");
		for (int i = 0; i < hosts_n(); i++) {
			snprintf(a, sizeof(a), "%c%d %.12s",
				 i == zmk_ble_active_profile_index() ? '*' : ' ', i + 1,
				 host_label(i));
			put(v, i, a, host_state(i));
		}
		snprintf(v->hint[0], sizeof(v->hint[0]), "ENT use F forget ESC back");
		snprintf(v->hint[1], sizeof(v->hint[1]), "E name   * = in use");
		break;
	case KORZ_CONN_DEVICES:
		snprintf(v->title, sizeof(v->title), "DEVICES  ESC back");
#if IS_ENABLED(CONFIG_KORZ_CALIPER)
		for (int i = 0; i < devs_n(); i++) {
			snprintf(a, sizeof(a), "%c%d %.12s", korz_caliper_slot_is_always(i) ? 'A' : ' ',
				 i + 1, dev_label(i));
			put(v, i, a, dev_state(i));
		}
#endif
		snprintf(v->hint[0], sizeof(v->hint[0]), "ENT find R rest A always");
		snprintf(v->hint[1], sizeof(v->hint[1]), "F forget O on/off E name");
		break;
	}
	if (s.editing) {
		snprintf(v->line, sizeof(v->line), "NAME %s_", s.edit);
		snprintf(v->hint[0], sizeof(v->hint[0]), "type name  ENT save");
		snprintf(v->hint[1], sizeof(v->hint[1]), "BKSP erase DEL clear ESC");
	} else if (s.confirm) {
		snprintf(v->line, sizeof(v->line), "CLEAR ALL %s?",
			 s.confirm == 1 ? "HOSTS" : "DEVICES");
		snprintf(v->hint[0], sizeof(v->hint[0]), "ENT yes");
		snprintf(v->hint[1], sizeof(v->hint[1]), "ESC no");
	} else {
		snprintf(v->line, sizeof(v->line), "%s", s.msg);
	}
	k_mutex_unlock(&lock);
}
