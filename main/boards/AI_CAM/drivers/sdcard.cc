#include "sdcard.h"
#include "config.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdmmc_host.h"
#include "esp_log.h"
#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>


static const char *TAG = "SDCARD";
static sdmmc_card_t *card = nullptr;
static bool s_mounted = false;
#define MOUNT_POINT "/sdcard"

// Call this before re-mounting to avoid ESP_ERR_INVALID_STATE
esp_err_t sdcard_deinit(void) {
    if (!s_mounted) return ESP_OK;

    esp_err_t ret = esp_vfs_fat_sdcard_unmount(MOUNT_POINT, card);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Unmount failed: %s", esp_err_to_name(ret));
        // Still mark as unmounted — host may already be torn down
    }
    card = nullptr;
    s_mounted = false;
    return ret;
}

esp_err_t sdcard_init(void) {
    // Guard: unmount cleanly before retrying
    if (s_mounted) {
        ESP_LOGW(TAG, "Already mounted, unmounting first");
        sdcard_deinit();
    }

    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    // host.max_freq_khz = SDMMC_FREQ_HIGHSPEED;
    host.max_freq_khz = SDMMC_FREQ_PROBING;

    sdmmc_slot_config_t slot_config = SDMMC_SLOT_CONFIG_DEFAULT();
    slot_config.width = 1;
    slot_config.clk   = GPIO_NUM_47;
    slot_config.cmd   = GPIO_NUM_48;
    slot_config.d0    = GPIO_NUM_21;
    slot_config.d1    = GPIO_NUM_NC;
    slot_config.d2    = GPIO_NUM_NC;
    slot_config.d3    = GPIO_NUM_NC;

    // Pull-ups are required for reliable 1-line SDMMC
    slot_config.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;

    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024
    };

    esp_err_t ret = esp_vfs_fat_sdmmc_mount(
        MOUNT_POINT, &host, &slot_config, &mount_config, &card);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SD card mount failed: %s", esp_err_to_name(ret));
        card = nullptr;
        s_mounted = false;
        return ret;
    }

    s_mounted = true;
    ESP_LOGI(TAG, "SD card mounted at %s", MOUNT_POINT);
    sdmmc_card_print_info(stdout, card);  // helpful for debugging

   

    return ESP_OK;
}

esp_err_t sdcard_save_file(const char* path, const uint8_t* data, size_t len) {
    if (!s_mounted || !card) {
        ESP_LOGE(TAG, "SD未挂载");
        return ESP_ERR_INVALID_STATE;
    }

    struct stat st;
    int stat_ret = stat("/sdcard", &st);
    ESP_LOGI(TAG, "stat(/sdcard)=%d  path=[%s] len=%d ptr=%p", 
         stat_ret, path, (int)len, data);
    
    // 用低级API测试
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    ESP_LOGI(TAG, "open() fd=%d errno=%d", fd, errno);
    if (fd >= 0) {
        write(fd, data, len);
        close(fd);
        ESP_LOGI(TAG, "open()方式写入成功");
        return ESP_OK;
    }


    FILE* f = fopen(path, "wb");
    if (!f) {
        // errno gives you the real reason (ENOSPC, ENOENT, EROFS, etc.)
        ESP_LOGE(TAG, "fopen failed for %s: errno=%d (%s)",
                 path, errno, strerror(errno));
        return ESP_FAIL;
    }

    size_t written = fwrite(data, 1, len, f);
    int flush_err = fflush(f);
    fclose(f);

    if (written != len) {
        ESP_LOGE(TAG, "Short write: %d of %d bytes, errno=%d", written, (int)len, errno);
        return ESP_FAIL;
    }
    if (flush_err != 0) {
        ESP_LOGE(TAG, "fflush failed: errno=%d", errno);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Saved %d bytes to %s", (int)len, path);
    return ESP_OK;
}

bool sdcard_is_mounted(void) {
    return s_mounted;
}

