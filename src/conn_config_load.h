/* korz-conn: reads config/conn_config.h from the ZMK config folder, then fills defaults */
#pragma once

#define CONN_DEV_NONE    0
#define CONN_DEV_CALIPER 1 /* device slot 0 */
#define CONN_DEV_NUMPAD  2 /* device slot 1 */
#define CONN_DEV_3       3 /* device slot 2 */
#define CONN_DEV_4       4 /* device slot 3 */

#if __has_include("conn_config.h")
#include "conn_config.h"
#endif

#ifndef CONN_HUNT_SECONDS
#define CONN_HUNT_SECONDS 60
#endif
#ifndef CONN_HUNT_ADV_MIN_MS
#define CONN_HUNT_ADV_MIN_MS 30
#endif
#ifndef CONN_HUNT_ADV_MAX_MS
#define CONN_HUNT_ADV_MAX_MS 60
#endif
#ifndef CONN_PROFILE_0_DEVICE
#define CONN_PROFILE_0_DEVICE CONN_DEV_NONE
#endif
#ifndef CONN_PROFILE_1_DEVICE
#define CONN_PROFILE_1_DEVICE CONN_DEV_NONE
#endif
#ifndef CONN_PROFILE_2_DEVICE
#define CONN_PROFILE_2_DEVICE CONN_DEV_NONE
#endif
#ifndef CONN_PROFILE_3_DEVICE
#define CONN_PROFILE_3_DEVICE CONN_DEV_NONE
#endif
#ifndef CONN_PROFILE_4_DEVICE
#define CONN_PROFILE_4_DEVICE CONN_DEV_NONE
#endif

/* names of the Bluetooth profiles (hosts) on the connections screen, up to 12 characters; the names
 * typed on the screen are saved in the dongle and win over these */
#ifndef CONN_HOST_0_NAME
#define CONN_HOST_0_NAME "HOST 1"
#endif
#ifndef CONN_HOST_1_NAME
#define CONN_HOST_1_NAME "HOST 2"
#endif
#ifndef CONN_HOST_2_NAME
#define CONN_HOST_2_NAME "HOST 3"
#endif
#ifndef CONN_HOST_3_NAME
#define CONN_HOST_3_NAME "HOST 4"
#endif
#ifndef CONN_HOST_4_NAME
#define CONN_HOST_4_NAME "HOST 5"
#endif
#ifndef CONN_HOST_5_NAME
#define CONN_HOST_5_NAME "HOST 6"
#endif
#ifndef CONN_HOST_6_NAME
#define CONN_HOST_6_NAME "HOST 7"
#endif
#ifndef CONN_HOST_7_NAME
#define CONN_HOST_7_NAME "HOST 8"
#endif

#if CONN_HUNT_SECONDS < 0 || CONN_HUNT_SECONDS > 3600
#error "conn_config.h: CONN_HUNT_SECONDS must be 0..3600"
#endif
#if CONN_HUNT_ADV_MIN_MS < 20 || CONN_HUNT_ADV_MIN_MS > 10240
#error "conn_config.h: CONN_HUNT_ADV_MIN_MS must be 20..10240"
#endif
#if CONN_HUNT_ADV_MAX_MS < CONN_HUNT_ADV_MIN_MS || CONN_HUNT_ADV_MAX_MS > 10240
#error "conn_config.h: CONN_HUNT_ADV_MAX_MS must be CONN_HUNT_ADV_MIN_MS..10240"
#endif
#if CONN_PROFILE_0_DEVICE < 0 || CONN_PROFILE_0_DEVICE > 4 || CONN_PROFILE_1_DEVICE < 0 || \
	CONN_PROFILE_1_DEVICE > 4 || CONN_PROFILE_2_DEVICE < 0 || CONN_PROFILE_2_DEVICE > 4 || \
	CONN_PROFILE_3_DEVICE < 0 || CONN_PROFILE_3_DEVICE > 4 || CONN_PROFILE_4_DEVICE < 0 || \
	CONN_PROFILE_4_DEVICE > 4
#error "conn_config.h: CONN_PROFILE_n_DEVICE must be CONN_DEV_NONE, CONN_DEV_CALIPER, CONN_DEV_NUMPAD, CONN_DEV_3 or CONN_DEV_4"
#endif
