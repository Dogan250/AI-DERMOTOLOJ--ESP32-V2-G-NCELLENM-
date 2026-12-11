#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/ble_att.h"
#include "host/util/util.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

#define PIN_SDA   GPIO_NUM_17
#define PIN_SCL   GPIO_NUM_18
#define OLED_ADDR 0x3C

static const char *TAG = "CILT_AI";
static uint8_t ble_addr_type;
static const ble_uuid16_t adv_uuids16[] = { BLE_UUID16_INIT(0xFFE0) };
static uint8_t oled_buf[128 * 8];

static volatile bool yeni_veri = false;
static volatile bool baglandi_bayrak = false;
static volatile bool koptu_bayrak = false;
static char gelen_buf[64];

// ---------- SAF C BIT-BANGING I2C (GPIO 17/18) ----------
static inline void i2c_bekle(void) { esp_rom_delay_us(4); }

static void bb_i2c_init(void) {
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << PIN_SDA) | (1ULL << PIN_SCL),
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&cfg);
    gpio_set_level(PIN_SDA, 1);
    gpio_set_level(PIN_SCL, 1);
    vTaskDelay(pdMS_TO_TICKS(50));
}

static void bb_start(void) {
    gpio_set_level(PIN_SDA, 1); gpio_set_level(PIN_SCL, 1); i2c_bekle();
    gpio_set_level(PIN_SDA, 0); i2c_bekle();
    gpio_set_level(PIN_SCL, 0); i2c_bekle();
}

static void bb_stop(void) {
    gpio_set_level(PIN_SDA, 0); i2c_bekle();
    gpio_set_level(PIN_SCL, 1); i2c_bekle();
    gpio_set_level(PIN_SDA, 1); i2c_bekle();
}

static void bb_yaz_byte(uint8_t b) {
    for (int i = 7; i >= 0; i--) {
        gpio_set_level(PIN_SDA, (b >> i) & 1);
        i2c_bekle();
        gpio_set_level(PIN_SCL, 1);
        i2c_bekle();
        gpio_set_level(PIN_SCL, 0);
    }
    gpio_set_level(PIN_SDA, 1); i2c_bekle();
    gpio_set_level(PIN_SCL, 1); i2c_bekle();
    gpio_set_level(PIN_SCL, 0);
}

static void oled_cmd(uint8_t c) {
    bb_start();
    bb_yaz_byte(OLED_ADDR << 1);
    bb_yaz_byte(0x00);
    bb_yaz_byte(c);
    bb_stop();
}

static void oled_guncelle(void) {
    for (uint8_t p = 0; p < 8; p++) {
        oled_cmd(0xB0 + p);
        oled_cmd(0x00);
        oled_cmd(0x10);
        bb_start();
        bb_yaz_byte(OLED_ADDR << 1);
        bb_yaz_byte(0x40);
        for (int x = 0; x < 128; x++) {
            bb_yaz_byte(oled_buf[p * 128 + x]);
        }
        bb_stop();
    }
}

static void oled_temizle(void) {
    memset(oled_buf, 0, sizeof(oled_buf));
}

static void oled_baslat(void) {
    bb_i2c_init();
    const uint8_t seq[] = {
        0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
        0x8D, 0x14, 0x20, 0x02, 0xA1, 0xC8, 0xDA, 0x12,
        0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF
    };
    for (size_t i = 0; i < sizeof(seq); i++) oled_cmd(seq[i]);
    oled_temizle();
    oled_guncelle();
}

// ---------- 5x5 OZEL BITMAP YAZI VE RISK BARI ----------
#define G(a,b,c,d,e) (((uint32_t)(a)<<20)|((uint32_t)(b)<<15)|((uint32_t)(c)<<10)|((uint32_t)(d)<<5)|(e))

static uint32_t karakter_haritasi(char c) {
    switch (toupper((unsigned char)c)) {
        case '0': return G(0b01110,0b10011,0b10101,0b11001,0b01110);
        case '1': return G(0b00100,0b01100,0b00100,0b00100,0b01110);
        case '2': return G(0b11110,0b00001,0b01110,0b10000,0b11111);
        case '3': return G(0b11110,0b00001,0b01110,0b00001,0b11110);
        case '4': return G(0b10010,0b10010,0b11111,0b00010,0b00010);
        case '5': return G(0b11111,0b10000,0b11110,0b00001,0b11110);
        case '6': return G(0b01110,0b10000,0b11110,0b10001,0b01110);
        case '7': return G(0b11111,0b00010,0b00100,0b01000,0b01000);
        case '8': return G(0b01110,0b10001,0b01110,0b10001,0b01110);
        case '9': return G(0b01110,0b10001,0b01111,0b00001,0b01110);
        case 'A': return G(0b01110,0b10001,0b11111,0b10001,0b10001);
        case 'B': return G(0b11110,0b10001,0b11110,0b10001,0b11110);
        case 'C': return G(0b01111,0b10000,0b10000,0b10000,0b01111);
        case 'D': return G(0b11110,0b10001,0b10001,0b10001,0b11110);
        case 'E': return G(0b11111,0b10000,0b11110,0b10000,0b11111);
        case 'F': return G(0b11111,0b10000,0b11110,0b10000,0b10000);
        case 'G': return G(0b01111,0b10000,0b10111,0b10001,0b01111);
        case 'H': return G(0b10001,0b10001,0b11111,0b10001,0b10001);
        case 'I': return G(0b01110,0b00100,0b00100,0b00100,0b01110);
        case 'J': return G(0b00111,0b00010,0b00010,0b10010,0b01100);
        case 'K': return G(0b10001,0b10010,0b11100,0b10010,0b10001);
        case 'L': return G(0b10000,0b10000,0b10000,0b10000,0b11111);
        case 'M': return G(0b10001,0b11011,0b10101,0b10001,0b10001);
        case 'N': return G(0b10001,0b11001,0b10101,0b10011,0b10001);
        case 'O': return G(0b01110,0b10001,0b10001,0b10001,0b01110);
        case 'P': return G(0b11110,0b10001,0b11110,0b10000,0b10000);
        case 'R': return G(0b11110,0b10001,0b11110,0b10010,0b10001);
        case 'S': return G(0b01111,0b10000,0b01110,0b00001,0b11110);
        case 'T': return G(0b11111,0b00100,0b00100,0b00100,0b00100);
        case 'U': return G(0b10001,0b10001,0b10001,0b10001,0b01110);
        case 'V': return G(0b10001,0b10001,0b10001,0b01010,0b00100);
        case 'W': return G(0b10001,0b10001,0b10101,0b11011,0b10001);
        case 'X': return G(0b10001,0b01010,0b00100,0b01010,0b10001);
        case 'Y': return G(0b10001,0b01010,0b00100,0b00100,0b00100);
        case 'Z': return G(0b11111,0b00010,0b00100,0b01000,0b11111);
        case '%': return G(0b11001,0b11010,0b00100,0b01011,0b10011);
        case '.': return G(0b00000,0b00000,0b00000,0b01100,0b01100);
        case ':': return G(0b00000,0b00100,0b00000,0b00100,0b00000);
        case '-': return G(0b00000,0b00000,0b11111,0b00000,0b00000);
        case '!': return G(0b00100,0b00100,0b00100,0b00000,0b00100);
        default:  return 0;
    }
}

static void oled_yazi(int page, int x, const char *s) {
    if (page < 0 || page > 7) return;
    while (*s && x <= 122) {
        uint32_t m = karakter_haritasi(*s++);
        for (int col = 0; col < 5; col++) {
            uint8_t sutun = 0;
            for (int row = 0; row < 5; row++) {
                if ((m >> ((4 - row) * 5 + (4 - col))) & 1) {
                    sutun |= (1 << (row + 1));
                }
            }
            oled_buf[page * 128 + x + col] = sutun;
        }
        x += 6;
    }
}

static void oled_bar_ciz(int page, float yuzde) {
    if (yuzde < 0) yuzde = 0;
    if (yuzde > 100) yuzde = 100;
    int dolu = (int)((yuzde / 100.0f) * 116.0f);
    for (int x = 4; x < 124; x++) {
        uint8_t b = 0x81; // ust-alt cerceve
        if (x == 4 || x == 123) b = 0xFF;
        else if (x - 6 < dolu && x >= 6) b |= 0x3C;
        oled_buf[page * 128 + x] = b;
    }
}

static void ekran_bekleme(const char *durum) {
    oled_temizle();
    oled_yazi(0, 12, "CILT AI - BLE");
    for (int x = 0; x < 128; x++) oled_buf[1 * 128 + x] = 0x08;
    oled_yazi(3, 6, durum);
    oled_yazi(5, 6, "AD: CILTAI-ESP32");
    oled_yazi(7, 6, "TANI ARACI DEGIL");
    oled_guncelle();
}

static void ekran_sonuc_goster(const char *msg) {
    // Beklenen kisa paket: "S;82.4" (S=Supheli, K=Kararsiz, N=Isaretlenmedi, R=Okunamadi)
    char kod = msg[0];
    float yuzde = 0.0f;
    const char *p = strchr(msg, ';');
    if (p) yuzde = strtof(p + 1, NULL);

    const char *baslik = "BILINMIYOR";
    const char *uyari = "TANI DEGILDIR";

    if (kod == 'S')      { baslik = "SUPHELI!";      uyari = "DOKTORA GOSTER"; }
    else if (kod == 'K') { baslik = "KARARSIZ";      uyari = "DOKTORA GOSTER"; }
    else if (kod == 'N') { baslik = "ISARETLENMEDI"; uyari = "TANI DEGILDIR";  }
    else if (kod == 'R') { baslik = "OKUNAMADI";     uyari = "TEKRAR CEK";     }

    char yuzde_str[24];
    snprintf(yuzde_str, sizeof(yuzde_str), "RISK: %%%.1f", yuzde);

    oled_temizle();
    oled_yazi(0, 10, "ANALIZ SONUCU");
    for (int x = 0; x < 128; x++) oled_buf[1 * 128 + x] = 0x08;
    oled_yazi(2, 6, baslik);
    oled_yazi(4, 6, yuzde_str);
    oled_bar_ciz(5, yuzde);
    oled_yazi(7, 6, uyari);
    oled_guncelle();
}

// ---------- NIMBLE BLE ----------
static void ble_app_advertise(void);

static int ble_veri_geldi(uint16_t conn_handle, uint16_t attr_handle,
                          struct ble_gatt_access_ctxt *ctxt, void *arg) {
    uint16_t len = OS_MBUF_PKTLEN(ctxt->om);
    if (len >= sizeof(gelen_buf)) len = sizeof(gelen_buf) - 1;
    os_mbuf_copydata(ctxt->om, 0, len, gelen_buf);
    gelen_buf[len] = '\0';
    ESP_LOGI(TAG, "BLE veri geldi: %s", gelen_buf);
    yeni_veri = true;
    return 0;
}

static const struct ble_gatt_svc_def gatt_svcs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(0xFFE0),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BLE_UUID16_DECLARE(0xFFE1),
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP,
                .access_cb = ble_veri_geldi,
            },
            {0}
        },
    },
    {0}
};

static int ble_gap_event(struct ble_gap_event *event, void *arg) {
    switch (event->type) {
        case BLE_GAP_EVENT_CONNECT:
            if (event->connect.status == 0) {
                ESP_LOGI(TAG, "iPhone baglandi!");
                baglandi_bayrak = true;
            } else {
                ble_app_advertise();
            }
            break;
        case BLE_GAP_EVENT_DISCONNECT:
            ESP_LOGI(TAG, "Baglanti koptu, tekrar yayinda...");
            koptu_bayrak = true;
            ble_app_advertise();
            break;
        default:
            break;
    }
    return 0;
}

static void ble_app_advertise(void) {
    struct ble_hs_adv_fields fields;
    memset(&fields, 0, sizeof(fields));
    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    const char *name = ble_svc_gap_device_name();
    fields.name = (uint8_t *)name;
    fields.name_len = strlen(name);
    fields.name_is_complete = 1;
    fields.uuids16 = (ble_uuid16_t *)adv_uuids16;
    fields.num_uuids16 = 1;
    fields.uuids16_is_complete = 1;

    ble_gap_adv_set_fields(&fields);

    struct ble_gap_adv_params adv_params;
    memset(&adv_params, 0, sizeof(adv_params));
    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;

    ble_gap_adv_start(ble_addr_type, NULL, BLE_HS_FOREVER, &adv_params, ble_gap_event, NULL);
    ESP_LOGI(TAG, "BLE yayini basladi! Cihaz adi: CiltAI-ESP32");
}

static void ble_app_on_sync(void) {
    ble_hs_util_ensure_addr(0);
    ble_hs_id_infer_auto(0, &ble_addr_type);
    ble_app_advertise();
}

static void ble_host_task(void *param) {
    nimble_port_run();
    nimble_port_freertos_deinit();
}

void app_main(void) {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    oled_baslat();
    ekran_bekleme("IPHONE BEKLENIYOR");

    ESP_ERROR_CHECK(nimble_port_init());
    ble_att_set_preferred_mtu(128);
    ble_svc_gap_init();
    ble_svc_gatt_init();
    ble_gatts_count_cfg(gatt_svcs);
    ble_gatts_add_svcs(gatt_svcs);
    ble_svc_gap_device_name_set("CiltAI-ESP32");
    ble_hs_cfg.sync_cb = ble_app_on_sync;
    nimble_port_freertos_init(ble_host_task);

    while (1) {
        if (baglandi_bayrak) {
            baglandi_bayrak = false;
            ekran_bekleme("IPHONE BAGLANDI");
        }
        if (koptu_bayrak) {
            koptu_bayrak = false;
            ekran_bekleme("IPHONE BEKLENIYOR");
        }
        if (yeni_veri) {
            yeni_veri = false;
            ekran_sonuc_goster(gelen_buf);
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
