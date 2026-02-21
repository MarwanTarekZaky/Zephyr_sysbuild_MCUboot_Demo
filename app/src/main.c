
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/reboot.h>
#ifdef CONFIG_MCUBOOT_IMG_MANAGER
#include <zephyr/dfu/mcuboot.h>
#endif

LOG_MODULE_REGISTER(app, LOG_LEVEL_INF);

extern void uds_demo_start(void);

int main(void)
{
    LOG_INF("Zephyr sysbuild + MCUboot demo start");
#ifdef CONFIG_MCUBOOT_IMG_MANAGER
    int rc = boot_write_img_confirmed();
    if (rc == 0) {
        LOG_INF("Image confirmed");
    } else {
        LOG_WRN("Confirm failed: %d", rc);
    }
#endif
    uds_demo_start();
    while (1) {
        k_sleep(K_SECONDS(1));
    }
}
