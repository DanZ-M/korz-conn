/*
 * korz-conn: hunting. Selecting a Bluetooth profile (&bt BT_SEL n) starts a hunt:
 *  - host side: if the profile is bonded to a computer that is not connected, the dongle
 *    advertises with a shorter interval for CONN_HUNT_SECONDS (ZMK advertises at 100-150 ms and
 *    never stops, so a shorter interval is all there is to gain);
 *  - device side: if a device is linked to the profile (conn_config.h), it is hunted by its own
 *    module (korz_caliper_hunt()).
 *
 * ZMK calls bt_le_adv_start()/bt_le_adv_stop() and the behavior calls zmk_ble_prof_select();
 * all three go through the wraps below (see CMakeLists.txt). Without a hunt they pass straight
 * through. The hunt only changes the advertising interval; the data and flags are ZMK's own.
 */
#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/logging/log.h>
#include <zmk/ble.h>

#include "conn_config_load.h"

#if IS_ENABLED(CONFIG_KORZ_CALIPER)
#include <korz/caliper.h>
#endif

LOG_MODULE_REGISTER(korz_conn, CONFIG_KORZ_CONN_LOG_LEVEL);

#define MS_TO_ADV_UNITS(ms) ((ms) * 8 / 5) /* 0.625 ms units */

int __real_zmk_ble_prof_select(uint8_t index);
int __real_bt_le_adv_start(const struct bt_le_adv_param *param, const struct bt_data *ad,
			   size_t ad_len, const struct bt_data *sd, size_t sd_len);
int __real_bt_le_adv_stop(void);

static K_MUTEX_DEFINE(lock);

/* What ZMK last advertised with (undirected, connectable). ZMK's data arrays are static. */
static bool adv_running;
static struct bt_le_adv_param adv_param;
static const struct bt_data *adv_ad;
static size_t adv_ad_len;
static const struct bt_data *adv_sd;
static size_t adv_sd_len;

static bool hunting_adv; /* advertise fast */

static const uint8_t links[] = {CONN_PROFILE_0_DEVICE, CONN_PROFILE_1_DEVICE,
				CONN_PROFILE_2_DEVICE, CONN_PROFILE_3_DEVICE,
				CONN_PROFILE_4_DEVICE};

static struct bt_le_adv_param fast_param(const struct bt_le_adv_param *base)
{
	struct bt_le_adv_param p = *base;

	p.interval_min = MS_TO_ADV_UNITS(CONN_HUNT_ADV_MIN_MS);
	p.interval_max = MS_TO_ADV_UNITS(CONN_HUNT_ADV_MAX_MS);
	return p;
}

static bool is_plain_connectable(const struct bt_le_adv_param *param)
{
	return param->peer == NULL && (param->options & BT_LE_ADV_OPT_CONNECTABLE);
}

/* ZMK's advertising, through the wrap */
int __wrap_bt_le_adv_start(const struct bt_le_adv_param *param, const struct bt_data *ad,
			   size_t ad_len, const struct bt_data *sd, size_t sd_len)
{
	struct bt_le_adv_param fast;
	int err;

	k_mutex_lock(&lock, K_FOREVER);
	if (is_plain_connectable(param)) {
		adv_param = *param;
		adv_ad = ad;
		adv_ad_len = ad_len;
		adv_sd = sd;
		adv_sd_len = sd_len;
		if (hunting_adv) {
			fast = fast_param(param);
			param = &fast;
		}
		err = __real_bt_le_adv_start(param, ad, ad_len, sd, sd_len);
		adv_running = (err == 0);
	} else {
		err = __real_bt_le_adv_start(param, ad, ad_len, sd, sd_len);
	}
	k_mutex_unlock(&lock);
	return err;
}

int __wrap_bt_le_adv_stop(void)
{
	int err;

	k_mutex_lock(&lock, K_FOREVER);
	err = __real_bt_le_adv_stop();
	adv_running = false;
	if (hunting_adv) {
		hunting_adv = false; /* stopped by ZMK, e.g. the profile changed */
		LOG_INF("host hunt over (advertising stopped)");
	}
	k_mutex_unlock(&lock);
	return err;
}

/* Restart ZMK's advertising with fast or normal timing, same data. Call with the lock held. */
static void restart_adv_locked(bool fast)
{
	if (!adv_running) {
		return;
	}
	struct bt_le_adv_param p = fast ? fast_param(&adv_param) : adv_param;
	int err = __real_bt_le_adv_stop();

	if (err) {
		LOG_WRN("advertising stop failed (%d), hunt not changed", err);
		return;
	}
	err = __real_bt_le_adv_start(&p, adv_ad, adv_ad_len, adv_sd, adv_sd_len);
	if (err && fast) {
		LOG_WRN("fast advertising failed (%d), back to normal", err);
		err = __real_bt_le_adv_start(&adv_param, adv_ad, adv_ad_len, adv_sd, adv_sd_len);
	}
	adv_running = (err == 0);
	if (err) {
		LOG_ERR("advertising did not restart (%d)", err);
	}
}

static void adv_hunt_end_fn(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(adv_hunt_end_work, adv_hunt_end_fn);

/* The computer connected: ZMK's advertising is one-time, so the controller stopped it by itself
 * and no stop call comes through the wrap. Without this, adv_running stays true and the end of
 * the hunt would start advertising again while connected. Done in a work item: no waiting in the
 * Bluetooth thread. */
static void host_connected_fn(struct k_work *work)
{
	ARG_UNUSED(work);
	k_mutex_lock(&lock, K_FOREVER);
	adv_running = false;
	if (hunting_adv) {
		hunting_adv = false;
		LOG_INF("host hunt over (connected)");
	}
	k_mutex_unlock(&lock);
	k_work_cancel_delayable(&adv_hunt_end_work);
}

static K_WORK_DEFINE(host_connected_work, host_connected_fn);

static void on_connected(struct bt_conn *conn, uint8_t err)
{
	struct bt_conn_info info;

	if (err || bt_conn_get_info(conn, &info) != 0 || info.role != BT_CONN_ROLE_PERIPHERAL) {
		return; /* links we open ourselves (halves, caliper) do not matter here */
	}
	k_work_submit(&host_connected_work);
}

BT_CONN_CB_DEFINE(korz_conn_cb) = {
	.connected = on_connected,
};

static void adv_hunt_end_fn(struct k_work *work)
{
	ARG_UNUSED(work);
	k_mutex_lock(&lock, K_FOREVER);
	if (hunting_adv) {
		hunting_adv = false;
		LOG_INF("host hunt over (time)");
		restart_adv_locked(false);
	}
	k_mutex_unlock(&lock);
}

static void hunt_device(uint8_t dev)
{
	/* CONN_DEV_CALIPER is device slot 0, the next ones are slots 1, 2, 3 (see caliper_config.h) */
#if IS_ENABLED(CONFIG_KORZ_CALIPER)
	if (dev >= CONN_DEV_CALIPER && dev - 1 < korz_caliper_slot_count()) {
		korz_caliper_slot_hunt(dev - 1, CONN_HUNT_SECONDS);
	} else {
		LOG_WRN("profile is linked to device %u but the caliper module has no such slot "
			"(CAL_SLOTS in caliper_config.h)", dev);
	}
#else
	LOG_WRN("profile is linked to a device but CONFIG_KORZ_CALIPER is off");
#endif
}

static void hunt_device_stop(void)
{
#if IS_ENABLED(CONFIG_KORZ_CALIPER)
	for (uint8_t i = 0; i < korz_caliper_slot_count(); i++) {
		korz_caliper_slot_hunt(i, 0);
	}
#endif
}

static void hunt(uint8_t index)
{
	if (CONN_HUNT_SECONDS == 0) {
		return;
	}
	/* the computer: only a bonded profile whose computer is not connected is hunted */
	if (!zmk_ble_profile_is_open(index) && !zmk_ble_profile_is_connected(index)) {
		k_mutex_lock(&lock, K_FOREVER);
		hunting_adv = true;
		LOG_INF("profile %u: hunting the computer for %d s (advertising %d-%d ms)", index,
			CONN_HUNT_SECONDS, CONN_HUNT_ADV_MIN_MS, CONN_HUNT_ADV_MAX_MS);
		restart_adv_locked(true);
		k_mutex_unlock(&lock);
		k_work_reschedule(&adv_hunt_end_work, K_SECONDS(CONN_HUNT_SECONDS));
	}
	/* the device linked to this profile */
	if (index < ARRAY_SIZE(links) && links[index] != CONN_DEV_NONE) {
		LOG_INF("profile %u: hunting device %u", index, links[index]);
		hunt_device(links[index]);
	}
}

/* &bt BT_SEL n */
int __wrap_zmk_ble_prof_select(uint8_t index)
{
	/* a new selection ends the hunts of the previous one */
	k_mutex_lock(&lock, K_FOREVER);
	bool was_hunting = hunting_adv;

	hunting_adv = false;
	k_mutex_unlock(&lock);
	k_work_cancel_delayable(&adv_hunt_end_work);
	hunt_device_stop();

	int err = __real_zmk_ble_prof_select(index);

	if (err == 0) {
		hunt(index);
	}
	k_mutex_lock(&lock, K_FOREVER);
	if (was_hunting && !hunting_adv) {
		restart_adv_locked(false); /* nothing new to hunt: back to ZMK's normal timing */
	}
	k_mutex_unlock(&lock);
	return err;
}
