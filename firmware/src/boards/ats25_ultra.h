// BULOTI ATS25 Ultra. Pines sacados del backup y de la pantalla "Circuit elements" (ver docs/pines.md).
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

namespace board {
constexpr const char *NAME = "ATS25 Ultra", *MAKER = "BULOTI", *PARTS = "Si4732, Si5351, SA612", *PANEL = "ILI9488 IPS, 480x320";
constexpr int ENC_A = 17, ENC_B = 16, ENC_SW = 33;
constexpr bool ENC_REVERSED = true;    // visto en la radio
constexpr int I2C_SDA = 21, I2C_SCL = 22, SI4732_RESET = 12, BATTERY = 35, CHARGING = 36, BEEPER = 13, LNA = 26, BT_POWER = 27, BT_RECEIVE = 25;
constexpr int DECODER = 39, SCOPE = 32, BACKLIGHT = 14;
constexpr int LCD_SCLK = 18, LCD_MOSI = 23, LCD_MISO = 19, LCD_CS = 15, LCD_DC = 2, LCD_RST = 4, TOUCH_CS = 5;
constexpr uint32_t XTAL_5351 = 25000000;
constexpr int LNA_ON = 1, BT_ON = 1;  // nivel que enciende
constexpr float BATT_DIVIDER = 2.0f;  // falta confirmar midiendo

class Lcd : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9488 panel;
  lgfx::Bus_SPI bus;
  lgfx::Light_PWM light;
  lgfx::Touch_XPT2046 touch;
 public:
  Lcd() {
    auto b = bus.config();
    b.spi_host = VSPI_HOST;
    b.freq_write = 40000000;          // la misma velocidad que usa H-RADIO; después se prueba más
    b.freq_read = 16000000;
    b.dma_channel = SPI_DMA_CH_AUTO;
    b.pin_sclk = LCD_SCLK; b.pin_mosi = LCD_MOSI; b.pin_miso = LCD_MISO; b.pin_dc = LCD_DC;
    bus.config(b);
    panel.setBus(&bus);
    auto p = panel.config();
    p.pin_cs = LCD_CS; p.pin_rst = LCD_RST;
    p.panel_width = 320; p.panel_height = 480;
    p.invert = true;                  // panel IPS
    p.bus_shared = true;              // el táctil usa los mismos cables
    p.readable = false;
    panel.config(p);
    auto l = light.config();
    l.pin_bl = BACKLIGHT;
    l.freq = 5000;
    light.config(l);
    panel.setLight(&light);
    auto t = touch.config();
    t.spi_host = VSPI_HOST;
    t.freq = 2000000;
    t.pin_sclk = LCD_SCLK; t.pin_mosi = LCD_MOSI; t.pin_miso = LCD_MISO; t.pin_cs = TOUCH_CS; t.pin_int = -1;
    t.x_min = 300; t.x_max = 3900; t.y_min = 3900; t.y_max = 300;   // el lado largo va al revés (visto en la radio); falta calibrar fino
    touch.config(t);
    panel.setTouch(&touch);
    setPanel(&panel);
  }
};
}  // namespace board
