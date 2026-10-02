#include "oled_driver.h"
#include <string.h>

#include "mcc_generated_files/i2c_host/mssp1.h"

// ---- I2C通信設定 ----
#define OLED_I2C_ADDRESS_7BIT 0x3C   // SSD1306のI2Cアドレス (8ビット表記では0x78)
#define OLED_CONTROL_COMMAND 0x00    // 制御バイト: 以降はコマンド列
#define OLED_CONTROL_DATA 0x40       // 制御バイト: 以降は表示データ列
#define OLED_TX_MAX_LENGTH PHYSICAL_WIDTH // 1回の送信で送る最大バイト数 (制御バイトを除く)
#define OLED_I2C_POLL_US 10          // 送信完了待ちの確認間隔 (us)
#define OLED_I2C_TIMEOUT_POLLS 1000  // 送信完了待ちの最大確認回数 (約10ms)

// ---- 初期化時の待ち時間 ----
#define OLED_POWER_ON_DELAY_MS 10     // 電源投入後、初期化を始めるまでの待ち時間 (ms)
#define OLED_CHARGE_PUMP_DELAY_MS 100 // 表示ON後、チャージポンプを有効にするまでの待ち時間 (ms)

// ---- SSD1306コマンド ----
#define OLED_CMD_SET_LOW_COLUMN 0x00        // カラムアドレス下位4ビット設定
#define OLED_CMD_SET_HIGH_COLUMN 0x10       // カラムアドレス上位4ビット設定
#define OLED_CMD_MEMORY_ADDR_MODE 0x20      // メモリアドレッシングモード設定
#define OLED_CMD_DEACTIVATE_SCROLL 0x2E     // スクロール無効化
#define OLED_CMD_SET_START_LINE 0x40        // 表示開始ライン設定
#define OLED_CMD_SET_CONTRAST 0x81          // コントラスト設定
#define OLED_CMD_CHARGE_PUMP 0x8D           // チャージポンプ設定
#define OLED_CMD_SEG_REMAP 0xA0             // セグメントリマップ (通常)
#define OLED_CMD_DISPLAY_ALL_ON_RESUME 0xA4 // RAMの内容に従って表示
#define OLED_CMD_NORMAL_DISPLAY 0xA6        // 通常表示 (非反転)
#define OLED_CMD_SET_MULTIPLEX 0xA8         // マルチプレクス比設定
#define OLED_CMD_DISPLAY_OFF 0xAE           // 表示OFF
#define OLED_CMD_DISPLAY_ON 0xAF            // 表示ON
#define OLED_CMD_SET_PAGE 0xB0              // ページアドレス設定
#define OLED_CMD_COM_SCAN_INC 0xC0          // COM出力スキャン方向 (昇順)
#define OLED_CMD_SET_DISPLAY_OFFSET 0xD3    // 表示オフセット設定
#define OLED_CMD_SET_DISPLAY_CLOCK_DIV 0xD5 // 表示クロック分周比/発振周波数設定
#define OLED_CMD_SET_PRECHARGE 0xD9         // プリチャージ期間設定
#define OLED_CMD_SET_COM_PINS 0xDA          // COMピン設定
#define OLED_CMD_SET_VCOM_DETECT 0xDB       // VCOMH電圧設定

// ---- SSD1306初期化パラメータ ----
#define OLED_INIT_CLOCK_DIV 0x80              // クロック分周比/発振周波数
#define OLED_INIT_MULTIPLEX (PHYSICAL_HEIGHT - 1) // マルチプレクス比 (64MUX)
#define OLED_INIT_DISPLAY_OFFSET 0x00         // 表示オフセットなし
#define OLED_INIT_START_LINE 0x00             // 表示開始ライン0
#define OLED_INIT_MEM_ADDR_MODE 0x02          // ページアドレッシングモード
#define OLED_INIT_COM_PINS 0x12               // COMピン: Alternative, リマップなし
#define OLED_INIT_CONTRAST 0xCF               // コントラスト
#define OLED_INIT_PRECHARGE 0x22              // プリチャージ期間
#define OLED_INIT_VCOM_DETECT 0x30            // VCOMH電圧
#define OLED_CHARGE_PUMP_ON 0x14              // チャージポンプ有効
#define OLED_CHARGE_PUMP_OFF 0x10             // チャージポンプ無効

// ---- 画面バッファ ----
#define OLED_PAGE_COUNT (PHYSICAL_HEIGHT / 8) // 1ページ = 縦8ドット
#define OLED_LAST_PAGE (OLED_PAGE_COUNT - 1)
#define OLED_LAST_COLUMN (PHYSICAL_WIDTH - 1)

// 対応している文字コードの範囲 (範囲外は FONT_FALLBACK_CHAR で描画する)
#define FONT_FIRST_CHAR ' '
#define FONT_LAST_CHAR '~'
#define FONT_FALLBACK_CHAR '?'

// 最大桁数 (uint16_t の最大値 65535 が5桁)
#define OLED_UINT_MAX_DIGITS 5

// 画面バッファ (物理レイアウト 128x64、1バイト = 縦8ドット)
// 論理座標 (lx, ly) は物理座標 (px, py) = (127 - ly, lx) に対応する。
// つまり論理Xはページ内のビット位置、論理Yはカラム位置になる。
static uint8_t oled_buffer[PHYSICAL_WIDTH * OLED_PAGE_COUNT];

// I2C送信用バッファ (制御バイト + データ)
static uint8_t tx_buffer[OLED_TX_MAX_LENGTH + 1];

// 起動時の初期化コマンド列 (この後に表示ONとチャージポンプ有効化を別に送る)
static const uint8_t init_commands[] = {
    OLED_CMD_DISPLAY_OFF,
    OLED_CMD_SET_DISPLAY_CLOCK_DIV, OLED_INIT_CLOCK_DIV,
    OLED_CMD_SET_MULTIPLEX, OLED_INIT_MULTIPLEX,
    OLED_CMD_SET_DISPLAY_OFFSET, OLED_INIT_DISPLAY_OFFSET,
    OLED_CMD_SET_START_LINE | OLED_INIT_START_LINE,
    OLED_CMD_MEMORY_ADDR_MODE, OLED_INIT_MEM_ADDR_MODE,
    OLED_CMD_SEG_REMAP,
    OLED_CMD_COM_SCAN_INC,
    OLED_CMD_SET_COM_PINS, OLED_INIT_COM_PINS,
    OLED_CMD_SET_CONTRAST, OLED_INIT_CONTRAST,
    OLED_CMD_SET_PRECHARGE, OLED_INIT_PRECHARGE,
    OLED_CMD_SET_VCOM_DETECT, OLED_INIT_VCOM_DETECT,
    OLED_CMD_DISPLAY_ALL_ON_RESUME,
    OLED_CMD_NORMAL_DISPLAY,
    OLED_CMD_DEACTIVATE_SCROLL,
    OLED_CMD_DISPLAY_ON,
};

static const uint8_t display_on_commands[] = {
    OLED_CMD_DISPLAY_ON,
    OLED_CMD_CHARGE_PUMP, OLED_CHARGE_PUMP_ON,
};

// チャージポンプを先に止めてから表示をOFFにする
static const uint8_t display_off_commands[] = {
    OLED_CMD_CHARGE_PUMP, OLED_CHARGE_PUMP_OFF,
    OLED_CMD_DISPLAY_OFF,
};

static const uint8_t charge_pump_on_commands[] = {
    OLED_CMD_CHARGE_PUMP, OLED_CHARGE_PUMP_ON,
};

// 5x7ドットフォント (1文字5バイト、1バイトが縦1列、ビット0が最上段)
static const uint8_t font5x7[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, // ' '
    0x00, 0x00, 0x5F, 0x00, 0x00, // '!'
    0x00, 0x07, 0x00, 0x07, 0x00, // '"'
    0x14, 0x7F, 0x14, 0x7F, 0x14, // '#'
    0x24, 0x2A, 0x7F, 0x2A, 0x12, // '$'
    0x23, 0x13, 0x08, 0x64, 0x62, // '%'
    0x36, 0x49, 0x55, 0x22, 0x50, // '&'
    0x00, 0x05, 0x03, 0x00, 0x00, // '''
    0x00, 0x1C, 0x22, 0x41, 0x00, // '('
    0x00, 0x41, 0x22, 0x1C, 0x00, // ')'
    0x14, 0x08, 0x3E, 0x08, 0x14, // '*'
    0x08, 0x08, 0x3E, 0x08, 0x08, // '+'
    0x00, 0x50, 0x30, 0x00, 0x00, // ','
    0x08, 0x08, 0x08, 0x08, 0x08, // '-'
    0x00, 0x60, 0x60, 0x00, 0x00, // '.'
    0x20, 0x10, 0x08, 0x04, 0x02, // '/'
    0x3E, 0x51, 0x49, 0x45, 0x3E, // '0'
    0x00, 0x42, 0x7F, 0x40, 0x00, // '1'
    0x42, 0x61, 0x51, 0x49, 0x46, // '2'
    0x21, 0x41, 0x45, 0x4B, 0x31, // '3'
    0x18, 0x14, 0x12, 0x7F, 0x10, // '4'
    0x27, 0x45, 0x45, 0x45, 0x39, // '5'
    0x3C, 0x4A, 0x49, 0x49, 0x30, // '6'
    0x01, 0x71, 0x09, 0x05, 0x03, // '7'
    0x36, 0x49, 0x49, 0x49, 0x36, // '8'
    0x06, 0x49, 0x49, 0x29, 0x1E, // '9'
    0x00, 0x36, 0x36, 0x00, 0x00, // ':'
    0x00, 0x56, 0x36, 0x00, 0x00, // ';'
    0x08, 0x14, 0x22, 0x41, 0x00, // '<'
    0x14, 0x14, 0x14, 0x14, 0x14, // '='
    0x00, 0x41, 0x22, 0x14, 0x08, // '>'
    0x02, 0x01, 0x51, 0x09, 0x06, // '?'
    0x32, 0x49, 0x79, 0x41, 0x3E, // '@'
    0x7E, 0x11, 0x11, 0x11, 0x7E, // 'A'
    0x7F, 0x49, 0x49, 0x49, 0x36, // 'B'
    0x3E, 0x41, 0x41, 0x41, 0x22, // 'C'
    0x7F, 0x41, 0x41, 0x22, 0x1C, // 'D'
    0x7F, 0x49, 0x49, 0x49, 0x41, // 'E'
    0x7F, 0x09, 0x09, 0x09, 0x01, // 'F'
    0x3E, 0x41, 0x49, 0x49, 0x7A, // 'G'
    0x7F, 0x08, 0x08, 0x08, 0x7F, // 'H'
    0x00, 0x41, 0x7F, 0x41, 0x00, // 'I'
    0x20, 0x40, 0x41, 0x3F, 0x01, // 'J'
    0x7F, 0x08, 0x14, 0x22, 0x41, // 'K'
    0x7F, 0x40, 0x40, 0x40, 0x40, // 'L'
    0x7F, 0x02, 0x0C, 0x02, 0x7F, // 'M'
    0x7F, 0x04, 0x08, 0x10, 0x7F, // 'N'
    0x3E, 0x41, 0x41, 0x41, 0x3E, // 'O'
    0x7F, 0x09, 0x09, 0x09, 0x06, // 'P'
    0x3E, 0x41, 0x51, 0x21, 0x5E, // 'Q'
    0x7F, 0x09, 0x19, 0x29, 0x46, // 'R'
    0x46, 0x49, 0x49, 0x49, 0x31, // 'S'
    0x01, 0x01, 0x7F, 0x01, 0x01, // 'T'
    0x3F, 0x40, 0x40, 0x40, 0x3F, // 'U'
    0x1F, 0x20, 0x40, 0x20, 0x1F, // 'V'
    0x3F, 0x40, 0x38, 0x40, 0x3F, // 'W'
    0x63, 0x14, 0x08, 0x14, 0x63, // 'X'
    0x07, 0x08, 0x70, 0x08, 0x07, // 'Y'
    0x61, 0x51, 0x49, 0x45, 0x43, // 'Z'
    0x00, 0x7F, 0x41, 0x41, 0x00, // '['
    0x02, 0x04, 0x08, 0x10, 0x20, // バックスラッシュ
    0x00, 0x41, 0x41, 0x7F, 0x00, // ']'
    0x04, 0x02, 0x01, 0x02, 0x04, // '^'
    0x40, 0x40, 0x40, 0x40, 0x40, // '_'
    0x00, 0x01, 0x02, 0x04, 0x00, // '`'
    0x20, 0x54, 0x54, 0x54, 0x78, // 'a'
    0x7F, 0x48, 0x44, 0x44, 0x38, // 'b'
    0x38, 0x44, 0x44, 0x44, 0x20, // 'c'
    0x38, 0x44, 0x44, 0x48, 0x7F, // 'd'
    0x38, 0x54, 0x54, 0x54, 0x18, // 'e'
    0x08, 0x7E, 0x09, 0x01, 0x02, // 'f'
    0x0C, 0x52, 0x52, 0x52, 0x3E, // 'g'
    0x7F, 0x08, 0x04, 0x04, 0x78, // 'h'
    0x00, 0x44, 0x7D, 0x40, 0x00, // 'i'
    0x20, 0x40, 0x44, 0x3D, 0x00, // 'j'
    0x7F, 0x10, 0x28, 0x44, 0x00, // 'k'
    0x00, 0x41, 0x7F, 0x40, 0x00, // 'l'
    0x7C, 0x04, 0x18, 0x04, 0x78, // 'm'
    0x7C, 0x08, 0x04, 0x04, 0x78, // 'n'
    0x38, 0x44, 0x44, 0x44, 0x38, // 'o'
    0x7C, 0x14, 0x14, 0x14, 0x08, // 'p'
    0x08, 0x14, 0x14, 0x18, 0x7C, // 'q'
    0x7C, 0x08, 0x04, 0x04, 0x08, // 'r'
    0x48, 0x54, 0x54, 0x54, 0x20, // 's'
    0x04, 0x3F, 0x44, 0x40, 0x20, // 't'
    0x3C, 0x40, 0x40, 0x20, 0x7C, // 'u'
    0x1C, 0x20, 0x40, 0x20, 0x1C, // 'v'
    0x3C, 0x40, 0x30, 0x40, 0x3C, // 'w'
    0x44, 0x28, 0x10, 0x28, 0x44, // 'x'
    0x0C, 0x50, 0x50, 0x50, 0x3C, // 'y'
    0x44, 0x64, 0x54, 0x4C, 0x44, // 'z'
    0x00, 0x08, 0x36, 0x41, 0x00, // '{'
    0x00, 0x00, 0x7F, 0x00, 0x00, // '|'
    0x00, 0x41, 0x36, 0x08, 0x00, // '}'
    0x02, 0x01, 0x02, 0x04, 0x02, // '~'
};

// ---- I2C送信 ----

// 制御バイトに続けてデータ列を1回のI2C転送で送り、完了まで待つ
static bool oled_send(uint8_t control, const uint8_t *data, uint8_t length) {
    tx_buffer[0] = control;
    memcpy(&tx_buffer[1], data, length);

    if (!I2C1_Write(OLED_I2C_ADDRESS_7BIT, tx_buffer, (size_t) length + 1)) {
        return false;
    }

    uint16_t polls = OLED_I2C_TIMEOUT_POLLS;
    while (I2C1_IsBusy()) {
        if (--polls == 0) {
            return false;
        }
        __delay_us(OLED_I2C_POLL_US);
    }
    return I2C1_ErrorGet() == I2C_ERROR_NONE;
}

// 物理座標で指定したページ・カラム範囲を転送する (各引数は範囲内であること)
static void oled_transfer(uint8_t page_first, uint8_t page_last, uint8_t col_first, uint8_t col_last) {
    uint8_t length = (uint8_t) (col_last - col_first + 1);
    uint8_t commands[3];

    commands[1] = (uint8_t) (OLED_CMD_SET_LOW_COLUMN | (col_first & 0x0F));
    commands[2] = (uint8_t) (OLED_CMD_SET_HIGH_COLUMN | (col_first >> 4));

    for (uint8_t page = page_first; page <= page_last; page++) {
        commands[0] = (uint8_t) (OLED_CMD_SET_PAGE | page);
        if (!oled_send(OLED_CONTROL_COMMAND, commands, sizeof (commands))) {
            return;
        }
        if (!oled_send(OLED_CONTROL_DATA, &oled_buffer[(uint16_t) page * PHYSICAL_WIDTH + col_first], length)) {
            return;
        }
    }
}

// ---- 描画の内部処理 ----

// 論理座標に1ドット描画する (画面外は無視する)
static void oled_put_pixel(int16_t lx, int16_t ly, uint8_t color) {
    if (lx < 0 || lx >= LOGICAL_WIDTH || ly < 0 || ly >= LOGICAL_HEIGHT) {
        return;
    }
    uint8_t *dst = &oled_buffer[(uint16_t) ((uint8_t) lx >> 3) * PHYSICAL_WIDTH + (OLED_LAST_COLUMN - (uint8_t) ly)];
    uint8_t mask = (uint8_t) (1 << ((uint8_t) lx & 7));

    if (color) {
        *dst |= mask;
    } else {
        *dst &= (uint8_t) ~mask;
    }
}

// 1文字を描画する (文字の右側1ドットは背景色で塗る)
static void oled_draw_char(int16_t lx, int16_t ly, char c) {
    if (c < FONT_FIRST_CHAR || c > FONT_LAST_CHAR) {
        c = FONT_FALLBACK_CHAR;
    }
    const uint8_t *glyph = &font5x7[(uint16_t) (c - FONT_FIRST_CHAR) * OLED_FONT_WIDTH];

    for (uint8_t col = 0; col < OLED_CHAR_PITCH; col++) {
        uint8_t bits = (col < OLED_FONT_WIDTH) ? glyph[col] : 0;
        for (uint8_t row = 0; row < OLED_FONT_HEIGHT; row++) {
            oled_put_pixel(lx + col, ly + row, bits & 0x01);
            bits >>= 1;
        }
    }
}

// ---- 公開関数 ----

void oled_init(void) {
    __delay_ms(OLED_POWER_ON_DELAY_MS);
    oled_send(OLED_CONTROL_COMMAND, init_commands, sizeof (init_commands));

    __delay_ms(OLED_CHARGE_PUMP_DELAY_MS);
    oled_send(OLED_CONTROL_COMMAND, charge_pump_on_commands, sizeof (charge_pump_on_commands));

    oled_clear();
    oled_update_screen();
}

void oled_display_on(void) {
    oled_send(OLED_CONTROL_COMMAND, display_on_commands, sizeof (display_on_commands));
}

void oled_display_off(void) {
    oled_send(OLED_CONTROL_COMMAND, display_off_commands, sizeof (display_off_commands));
}

void oled_clear(void) {
    memset(oled_buffer, 0x00, sizeof (oled_buffer));
}

void oled_fill_rect(int16_t lx, int16_t ly, int16_t width, int16_t height, uint8_t color) {
    int16_t x_end = lx + width;
    int16_t y_end = ly + height;

    // 画面内に切り詰める
    if (lx < 0) lx = 0;
    if (ly < 0) ly = 0;
    if (x_end > LOGICAL_WIDTH) x_end = LOGICAL_WIDTH;
    if (y_end > LOGICAL_HEIGHT) y_end = LOGICAL_HEIGHT;
    if (lx >= x_end || ly >= y_end) {
        return;
    }

    // 論理Yの範囲は物理カラムの範囲、論理Xの範囲はページとビットマスクになる
    uint8_t col_first = (uint8_t) (PHYSICAL_WIDTH - y_end);
    uint8_t col_count = (uint8_t) (y_end - ly);
    uint8_t x_first = (uint8_t) lx;
    uint8_t x_last = (uint8_t) (x_end - 1);
    uint8_t page_first = x_first >> 3;
    uint8_t page_last = x_last >> 3;

    for (uint8_t page = page_first; page <= page_last; page++) {
        uint8_t mask = 0xFF;
        if (page == page_first) {
            mask &= (uint8_t) (0xFF << (x_first & 7));
        }
        if (page == page_last) {
            mask &= (uint8_t) (0xFF >> (7 - (x_last & 7)));
        }

        uint8_t *dst = &oled_buffer[(uint16_t) page * PHYSICAL_WIDTH + col_first];
        uint8_t n = col_count;
        if (color) {
            do {
                *dst++ |= mask;
            } while (--n);
        } else {
            mask = (uint8_t) ~mask;
            do {
                *dst++ &= mask;
            } while (--n);
        }
    }
}

void oled_draw_string(int16_t lx, int16_t ly, const char *str) {
    while (*str && lx < LOGICAL_WIDTH) {
        oled_draw_char(lx, ly, *str);
        lx += OLED_CHAR_PITCH;
        str++;
    }
}

void oled_draw_uint(int16_t lx, int16_t ly, uint16_t value, uint8_t digits) {
    char text[OLED_UINT_MAX_DIGITS + 1];

    if (digits > OLED_UINT_MAX_DIGITS) {
        digits = OLED_UINT_MAX_DIGITS;
    }
    text[digits] = '\0';
    for (uint8_t i = digits; i > 0; i--) {
        text[i - 1] = (char) ('0' + value % 10);
        value /= 10;
    }
    oled_draw_string(lx, ly, text);
}

void oled_draw_bitmap(int16_t lx, int16_t ly, const uint8_t *bitmap, int16_t width, int16_t height) {
    uint8_t bytes_per_row = (uint8_t) ((width + 7) / 8);

    for (int16_t y = 0; y < height; y++) {
        const uint8_t *row = &bitmap[(uint16_t) y * bytes_per_row];
        for (int16_t x = 0; x < width; x++) {
            uint8_t bit = (row[x >> 3] >> (x & 7)) & 0x01;
            oled_put_pixel(lx + x, ly + y, !bit);
        }
    }
}

void oled_update_screen(void) {
    oled_transfer(0, OLED_LAST_PAGE, 0, OLED_LAST_COLUMN);
}

void oled_update_rect(int16_t lx, int16_t ly, int16_t width, int16_t height) {
    int16_t x_end = lx + width;
    int16_t y_end = ly + height;

    if (lx < 0) lx = 0;
    if (ly < 0) ly = 0;
    if (x_end > LOGICAL_WIDTH) x_end = LOGICAL_WIDTH;
    if (y_end > LOGICAL_HEIGHT) y_end = LOGICAL_HEIGHT;
    if (lx >= x_end || ly >= y_end) {
        return;
    }

    oled_transfer((uint8_t) (lx >> 3), (uint8_t) ((x_end - 1) >> 3),
                  (uint8_t) (PHYSICAL_WIDTH - y_end), (uint8_t) (OLED_LAST_COLUMN - ly));
}
