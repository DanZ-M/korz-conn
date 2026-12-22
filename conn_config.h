/* korz-conn settings. Copy this file to config/conn_config.h in your ZMK config repo.
 * Lines you delete use the default shown here. Plain text: edit it on a phone, no backslashes.
 *
 * CONTENTS
 *   1. HUNTING      what happens when you select a Bluetooth profile (&bt BT_SEL n)
 *   2. LINKS        which device belongs to which profile
 *   3. NAMES        default names of the profiles (hosts) on the connections screen
 */

/* 1. HUNTING ------------------------------------------------------------------------------
 * Selecting profile n starts a hunt of CONN_HUNT_SECONDS:
 *  - if the profile is bonded to a computer that is not connected, the dongle advertises with a
 *    shorter interval, so the computer finds it sooner (normal ZMK: 100 - 150 ms);
 *  - if a device is linked to the profile (section 2), the dongle searches harder for it.
 * The hunt stops by itself: when the computer connects, or after CONN_HUNT_SECONDS.
 * A selected profile that is not bonded (free) does not hunt: it is waiting to be paired.  */
#define CONN_HUNT_SECONDS 60   /* 0 = no hunting; 1 - 3600                         */
#define CONN_HUNT_ADV_MIN_MS 30 /* 20 - 10240 */
#define CONN_HUNT_ADV_MAX_MS 60 /* CONN_HUNT_ADV_MIN_MS - 10240 */

/* 2. LINKS ---------------------------------------------------------------------------------
 * The device that belongs to each Bluetooth profile 0 - 4: CONN_DEV_NONE, CONN_DEV_CALIPER (slot 0),
 * CONN_DEV_NUMPAD (slot 1), CONN_DEV_3 (slot 2) or CONN_DEV_4 (slot 3), the device slots of caliper_config.h.
 * Example: the caliper is used with the work computer on profile 2.                          */
#define CONN_PROFILE_0_DEVICE CONN_DEV_NONE
#define CONN_PROFILE_1_DEVICE CONN_DEV_NONE
#define CONN_PROFILE_2_DEVICE CONN_DEV_CALIPER
#define CONN_PROFILE_3_DEVICE CONN_DEV_NONE
#define CONN_PROFILE_4_DEVICE CONN_DEV_NONE

/* 3. NAMES ---------------------------------------------------------------------------------
 * The connections screen (&conn CONN_TOGGLE) lists the Bluetooth profiles as HOSTS. Up to 12
 * characters, A-Z 0-9 space - . _ ; a name typed on the screen is saved in the dongle and wins
 * over these. The names of the devices are CAL_SLOT_n_NAME in caliper_config.h.            */
#define CONN_HOST_0_NAME "HOST 1"
#define CONN_HOST_1_NAME "HOST 2"
#define CONN_HOST_2_NAME "HOST 3"
#define CONN_HOST_3_NAME "HOST 4"
#define CONN_HOST_4_NAME "HOST 5"
#define CONN_HOST_5_NAME "HOST 6"
#define CONN_HOST_6_NAME "HOST 7"
#define CONN_HOST_7_NAME "HOST 8"
