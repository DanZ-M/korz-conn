/* korz-conn settings. Copy this file to config/conn_config.h in your ZMK config repo.
 * Lines you delete use the default shown here. Plain text: edit it on a phone, no backslashes.
 *
 * CONTENTS
 *   1. HUNTING      what happens when you select a Bluetooth profile (&bt BT_SEL n)
 *   2. LINKS        which device belongs to which profile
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
