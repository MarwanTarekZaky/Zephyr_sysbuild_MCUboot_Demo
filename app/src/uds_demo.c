
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/fs/fs.h>
#include <zephyr/storage/flash_map.h>
#include <zephyr/drivers/flash.h>
#include <zephyr/net/socket.h>
#include <zephyr/net/socketcan.h>
#include <zephyr/net/isotp.h>

LOG_MODULE_REGISTER(uds_demo, LOG_LEVEL_INF);

/* Simple, non-production: rx=0x708, tx=0x700 */
#define CAN_IFACE   "can0"
#define RX_ID       0x708
#define TX_ID       0x700

static int isotp_open(void)
{
    int s = socket(AF_CAN, SOCK_DGRAM, CAN_ISOTP);
    if (s < 0) {
        LOG_ERR("socket failed");
        return -1;
    }
    struct sockaddr_can addr = { 0 };
    addr.can_family = AF_CAN;
    addr.can_ifindex = zsock_iface_get_index_by_name(CAN_IFACE);
    addr.can_addr.tp.rx_id = RX_ID;
    addr.can_addr.tp.tx_id = TX_ID;
    if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        LOG_ERR("bind failed");
        zsock_close(s);
        return -1;
    }
    return s;
}

static const struct flash_area *storage_fa;
static size_t written;

static int storage_begin(size_t total)
{
    ARG_UNUSED(total);
    if (flash_area_open(FLASH_AREA_ID(storage), &storage_fa) != 0) {
        LOG_ERR("flash_area_open storage");
        return -1;
    }
    if (flash_area_erase(storage_fa, 0, storage_fa->fa_size) != 0) {
        LOG_ERR("erase storage");
        return -1;
    }
    written = 0;
    return 0;
}

static int storage_append(const uint8_t *data, size_t len)
{
    if (!storage_fa) return -1;
    if (written + len > storage_fa->fa_size) return -1;
    int rc = flash_area_write(storage_fa, written, data, len);
    if (rc == 0) written += len;
    return rc;
}

static void storage_end(void)
{
    if (storage_fa) {
        flash_area_close(storage_fa);
        storage_fa = NULL;
    }
}

void uds_demo_start(void)
{
    int s = isotp_open();
    if (s < 0) {
        LOG_WRN("ISO-TP open failed; demo disabled");
        return;
    }

    LOG_INF("UDS demo listening (rx=0x%03x tx=0x%03x)", RX_ID, TX_ID);

    k_thread_spawn(&(struct k_thread) {0}, NULL, 0, NULL, NULL, NULL, 0, 0, K_NO_WAIT);

    while (1) {
        uint8_t buf[1024];
        int n = zsock_recv(s, buf, sizeof(buf), 0);
        if (n <= 0) {
            k_sleep(K_MSEC(50));
            continue;
        }
        uint8_t sid = buf[0];
        uint8_t resp[8] = {0};
        int rn = 0;
        if (sid == 0x10 && n >= 2) { /* session */
            resp[0] = 0x50; resp[1] = buf[1]; rn = 2;
        } else if (sid == 0x3E) { /* tester present */
            resp[0] = 0x7E; rn = 1;
        } else if (sid == 0x34 && n >= 6) { /* requestDownload */
            size_t size = ((size_t)buf[2] << 24) | ((size_t)buf[3] << 16) | ((size_t)buf[4] << 8) | buf[5];
            if (storage_begin(size) == 0) { resp[0] = 0x74; resp[1] = 0x20; rn = 2; }
        } else if (sid == 0x36 && n >= 2) { /* transferData */
            const uint8_t *data = &buf[2]; size_t len = n - 2;
            if (storage_append(data, len) == 0) { resp[0] = 0x76; resp[1] = buf[1]; rn = 2; }
        } else if (sid == 0x37) { /* transferExit */
            resp[0] = 0x77; resp[1] = 0; resp[2] = 0; resp[3] = 0; resp[4] = 0; rn = 5; storage_end();
        } else {
            resp[0] = 0x7F; resp[1] = sid; resp[2] = 0x11; rn = 3; /* service not supported */
        }
        if (rn > 0) {
            zsock_send(s, resp, rn, 0);
        }
    }
}
