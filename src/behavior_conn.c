/* korz-conn: &conn <command>, see include/dt-bindings/korz/conn.h */
#define DT_DRV_COMPAT korz_behavior_conn

#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <korz/conn.h>
#include <dt-bindings/korz/conn.h>

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int on_conn_pressed(struct zmk_behavior_binding *binding,
                           struct zmk_behavior_binding_event event) {
    if (binding->param1 > CONN_ESC) {
        return -ENOTSUP;
    }
    korz_conn_command((uint8_t)binding->param1);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_conn_released(struct zmk_behavior_binding *binding,
                            struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_conn_driver_api = {
    .binding_pressed = on_conn_pressed,
    .binding_released = on_conn_released,
};

#define CONN_INST(n)                                                                               \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL,                                \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_conn_driver_api);

DT_INST_FOREACH_STATUS_OKAY(CONN_INST)

#endif
