#include "tft043_st7701s.h"

#define GPIO_BASE           (0x01C20800)

#define GPIOI_CFG_REG       (*(volatile unsigned int *)(GPIO_BASE + 0x0124))
#define GPIOI_DATA_REG      (*(volatile unsigned int *)(GPIO_BASE + 0x0130))

#define GPIOA_CFG_REG       (*(volatile unsigned int *)(GPIO_BASE + 0x0000))
#define GPIOA_DATA_REG      (*(volatile unsigned int *)(GPIO_BASE + 0x0010))

#define GPIOI_PIN10_MASK    (1U << 10)

#define GPIOA_PIN0_MASK     (1U << 0)
#define GPIOA_PIN1_MASK     (1U << 1)
#define GPIOA_PIN2_MASK     (1U << 2)
#define GPIOA_PIN4_MASK     (1U << 4)

#define lcd_cs_set(void)	GPIOA_DATA_REG |= GPIOA_PIN0_MASK
#define lcd_cs_clr(void)	GPIOA_DATA_REG &= ~GPIOA_PIN0_MASK
#define lcd_clk_set(void)	GPIOA_DATA_REG |= GPIOA_PIN1_MASK
#define lcd_clk_clr(void)	GPIOA_DATA_REG &= ~GPIOA_PIN1_MASK
#define lcd_data_set(void)	GPIOA_DATA_REG |= GPIOA_PIN2_MASK
#define lcd_data_clr(void)	GPIOA_DATA_REG &= ~GPIOA_PIN2_MASK
#define lcd_reset_set(void)	GPIOA_DATA_REG |= GPIOA_PIN4_MASK
#define lcd_reset_clr(void)	GPIOA_DATA_REG &= ~GPIOA_PIN4_MASK

static void lcd_spi_write_byte(unsigned char value);
// static void st7701s_spi_wr(u32 value);
static void LCD_power_on(u32 sel);
static void LCD_power_off(u32 sel);
static void LCD_bl_open(u32 sel);
static void LCD_bl_close(u32 sel);

static void LCD_panel_init(u32 sel);
static void LCD_panel_exit(u32 sel);
static void lcd_gpio_init(void);

static void lcd_gpio_init(void)
{
    GPIOI_CFG_REG &= ~(0x7 << 8);
    GPIOI_CFG_REG |=  (0x1 << 8);
    GPIOI_DATA_REG |= GPIOI_PIN10_MASK;

    GPIOA_CFG_REG &= ~( (0x7 << 0)  | (0x7 << 4) |
						(0x7 << 8) | (0x7 << 16) );
    GPIOA_CFG_REG |=  ( (0x1 << 0)  | (0x1 << 4) |
						(0x1 << 8) | (0x1 << 16) );

    GPIOA_DATA_REG |= GPIOA_PIN0_MASK;
    GPIOA_DATA_REG |= GPIOA_PIN1_MASK;
    GPIOA_DATA_REG |= GPIOA_PIN2_MASK;

    GPIOA_DATA_REG &= ~GPIOA_PIN4_MASK;
    sunxi_lcd_delay_ms(100);
    GPIOA_DATA_REG |= GPIOA_PIN4_MASK;
}

void lcd_spi_write_byte(uint8_t data)
{
    int i;

    for (i = 0; i < 8; i++) {
        lcd_clk_clr();

        if (data & 0x80)
            lcd_data_set();
        else
            lcd_data_clr();

        udelay(1); 

        lcd_clk_set();
        udelay(1);

        data <<= 1;
    }
    lcd_clk_clr();
}

static void st7701s_write_command(uint16_t cmd)
{
    lcd_cs_clr();

	lcd_spi_write_byte(0x20);
	lcd_spi_write_byte(cmd>>8);

	lcd_spi_write_byte(0x00);
	lcd_spi_write_byte(cmd);

    lcd_cs_set();
}

static void st7701s_write_data(uint8_t data)
{
    lcd_cs_clr();

	lcd_spi_write_byte(0x40);
	lcd_spi_write_byte(data);

    lcd_cs_set();
}

static void LCD_cfg_panel_info(panel_extend_para * info)
{
	u32 i = 0, j=0;
	u32 items;
	u8 lcd_gamma_tbl[][2] =
	{
		//{input value, corrected value}
		{0, 0},
		{15, 15},
		{30, 30},
		{45, 45},
		{60, 60},
		{75, 75},
		{90, 90},
		{105, 105},
		{120, 120},
		{135, 135},
		{150, 150},
		{165, 165},
		{180, 180},
		{195, 195},
		{210, 210},
		{225, 225},
		{240, 240},
		{255, 255},
	};

	u32 lcd_cmap_tbl[2][3][4] = {
	{
		{LCD_CMAP_G0,LCD_CMAP_B1,LCD_CMAP_G2,LCD_CMAP_B3},
		{LCD_CMAP_B0,LCD_CMAP_R1,LCD_CMAP_B2,LCD_CMAP_R3},
		{LCD_CMAP_R0,LCD_CMAP_G1,LCD_CMAP_R2,LCD_CMAP_G3},
		},
		{
		{LCD_CMAP_B3,LCD_CMAP_G2,LCD_CMAP_B1,LCD_CMAP_G0},
		{LCD_CMAP_R3,LCD_CMAP_B2,LCD_CMAP_R1,LCD_CMAP_B0},
		{LCD_CMAP_G3,LCD_CMAP_R2,LCD_CMAP_G1,LCD_CMAP_R0},
		},
	};

	items = sizeof(lcd_gamma_tbl)/2;
	for (i=0; i<items-1; i++) {
		u32 num = lcd_gamma_tbl[i+1][0] - lcd_gamma_tbl[i][0];

		for (j=0; j<num; j++) {
			u32 value = 0;

			value = lcd_gamma_tbl[i][1] + ((lcd_gamma_tbl[i+1][1] - lcd_gamma_tbl[i][1]) * j)/num;
			info->lcd_gamma_tbl[lcd_gamma_tbl[i][0] + j] = (value<<16) + (value<<8) + value;
		}
	}
	info->lcd_gamma_tbl[255] = (lcd_gamma_tbl[items-1][1]<<16) + (lcd_gamma_tbl[items-1][1]<<8) + lcd_gamma_tbl[items-1][1];

	memcpy(info->lcd_cmap_tbl, lcd_cmap_tbl, sizeof(lcd_cmap_tbl));

}

static s32 LCD_open_flow(u32 sel)
{
	LCD_OPEN_FUNC(sel, LCD_power_on, 30);   //open lcd power, and delay 50ms
	LCD_OPEN_FUNC(sel, LCD_panel_init, 50);   //open lcd power, than delay 200ms
	LCD_OPEN_FUNC(sel, sunxi_lcd_tcon_enable, 100);     //open lcd controller, and delay 100ms
	LCD_OPEN_FUNC(sel, LCD_bl_open, 0);     //open lcd backlight, and delay 0ms

	return 0;
}

static s32 LCD_close_flow(u32 sel)
{
	LCD_CLOSE_FUNC(sel, LCD_bl_close, 0);       //close lcd backlight, and delay 0ms
	LCD_CLOSE_FUNC(sel, sunxi_lcd_tcon_disable, 0);         //close lcd controller, and delay 0ms
	LCD_CLOSE_FUNC(sel, LCD_panel_exit,	200);   //open lcd power, than delay 200ms
	LCD_CLOSE_FUNC(sel, LCD_power_off, 500);   //close lcd power, and delay 500ms

	return 0;
}

static void LCD_power_on(u32 sel)
{
	sunxi_lcd_power_enable(sel, 0);//config lcd_power pin to open lcd power0
	sunxi_lcd_pin_cfg(sel, 1);
}

static void LCD_power_off(u32 sel)
{
	sunxi_lcd_pin_cfg(sel, 0);
	sunxi_lcd_power_disable(sel, 0);//config lcd_power pin to close lcd power0
}

static void LCD_bl_open(u32 sel)
{
	sunxi_lcd_pwm_enable(sel);
	sunxi_lcd_backlight_enable(sel);//config lcd_bl_en pin to open lcd backlight
}

static void LCD_bl_close(u32 sel)
{
	sunxi_lcd_backlight_disable(sel);//config lcd_bl_en pin to close lcd backlight
	sunxi_lcd_pwm_disable(sel);
}

static void LCD_panel_init(u32 sel)
{
	lcd_gpio_init();

	lcd_reset_set();
	sunxi_lcd_delay_ms(10);
	lcd_reset_clr();
    sunxi_lcd_delay_ms(100);
    lcd_reset_set();
	sunxi_lcd_delay_ms(100);

	st7701s_write_command(0xFF00); st7701s_write_data(0x77);
	st7701s_write_command(0xFF01); st7701s_write_data(0x01);
	st7701s_write_command(0xFF02); st7701s_write_data(0X00);
	st7701s_write_command(0xFF03); st7701s_write_data(0X00);
	st7701s_write_command(0xFF04); st7701s_write_data(0x13);

	st7701s_write_command(0xEF00); st7701s_write_data(0x08);

	//---------------------------Bank0 Setting---------------------------//
	//----------------------Display Control setting----------------------// 

	st7701s_write_command(0xFF00); st7701s_write_data(0x77);
	st7701s_write_command(0xFF01); st7701s_write_data(0x01);
	st7701s_write_command(0xFF02); st7701s_write_data(0X00);
	st7701s_write_command(0xFF03); st7701s_write_data(0X00);
	st7701s_write_command(0xFF04); st7701s_write_data(0x10);

	//{0xC0,2,{0xE9,0x03}},
	st7701s_write_command(0xC000); st7701s_write_data(0xE9);
	st7701s_write_command(0xC001); st7701s_write_data(0x03);

	//{0xC1,2,{0x0D,0x02}},
	st7701s_write_command(0xC100); st7701s_write_data(0x0C);//11
	st7701s_write_command(0xC101); st7701s_write_data(0x02);//02

	//{0xC2,2,{0x41,0x06}},//40
	st7701s_write_command(0xC200); st7701s_write_data(0x10);//31
	st7701s_write_command(0xC201); st7701s_write_data(0x06);

	//如显示异常，请打开这个寄存器试下
	st7701s_write_command(0xC300); st7701s_write_data(0x00);//02

	st7701s_write_command(0xCC00); st7701s_write_data(0x38);

	st7701s_write_command(0xB000); st7701s_write_data(0X40);
	st7701s_write_command(0xB001); st7701s_write_data(0x0B);
	st7701s_write_command(0xB002); st7701s_write_data(0x58);
	st7701s_write_command(0xB003); st7701s_write_data(0x0C);
	st7701s_write_command(0xB004); st7701s_write_data(0x11);
	st7701s_write_command(0xB005); st7701s_write_data(0x06);
	st7701s_write_command(0xB006); st7701s_write_data(0x0B);
	st7701s_write_command(0xB007); st7701s_write_data(0x08);
	st7701s_write_command(0xB008); st7701s_write_data(0x09);
	st7701s_write_command(0xB009); st7701s_write_data(0x26);
	st7701s_write_command(0xB00A); st7701s_write_data(0x06);
	st7701s_write_command(0xB00B); st7701s_write_data(0x15);
	st7701s_write_command(0xB00C); st7701s_write_data(0x18);
	st7701s_write_command(0xB00D); st7701s_write_data(0x6A);
	st7701s_write_command(0xB00E); st7701s_write_data(0x6E);
	st7701s_write_command(0xB00F); st7701s_write_data(0x4F);

	st7701s_write_command(0xB100); st7701s_write_data(0X40);
	st7701s_write_command(0xB101); st7701s_write_data(0x11);
	st7701s_write_command(0xB102); st7701s_write_data(0x57);
	st7701s_write_command(0xB103); st7701s_write_data(0x0D);
	st7701s_write_command(0xB104); st7701s_write_data(0x11);
	st7701s_write_command(0xB105); st7701s_write_data(0x07);
	st7701s_write_command(0xB106); st7701s_write_data(0x0B);
	st7701s_write_command(0xB107); st7701s_write_data(0x09);
	st7701s_write_command(0xB108); st7701s_write_data(0x08);
	st7701s_write_command(0xB109); st7701s_write_data(0x26);
	st7701s_write_command(0xB10A); st7701s_write_data(0x05);
	st7701s_write_command(0xB10B); st7701s_write_data(0xD3);
	st7701s_write_command(0xB10C); st7701s_write_data(0x0D);
	st7701s_write_command(0xB10D); st7701s_write_data(0x6B);
	st7701s_write_command(0xB10E); st7701s_write_data(0x6E);
	st7701s_write_command(0xB10F); st7701s_write_data(0x4F);

	st7701s_write_command(0xFF00); st7701s_write_data(0x77);
	st7701s_write_command(0xFF01); st7701s_write_data(0x01);
	st7701s_write_command(0xFF02); st7701s_write_data(0X00);
	st7701s_write_command(0xFF03); st7701s_write_data(0X00);
	st7701s_write_command(0xFF04); st7701s_write_data(0x11);
	st7701s_write_command(0xB000); st7701s_write_data(0x56);//6c
	st7701s_write_command(0xB100); st7701s_write_data(0x3A);
	st7701s_write_command(0xB200); st7701s_write_data(0x87);
	st7701s_write_command(0xB300); st7701s_write_data(0x80);
	st7701s_write_command(0xB500); st7701s_write_data(0x45);
	st7701s_write_command(0xB700); st7701s_write_data(0x85);
	st7701s_write_command(0xB800); st7701s_write_data(0x20);
	st7701s_write_command(0xB900); st7701s_write_data(0x10);
	st7701s_write_command(0xBC00); st7701s_write_data(0x03);
	st7701s_write_command(0xBB00); st7701s_write_data(0x03);
	//lcd_spi_write_cmd(0xC000); st7701s_write_data(0x89);
	//lcd_spi_write_cmd(0xEE00); st7701s_write_data(0x42);
	st7701s_write_command(0xC000); st7701s_write_data(0x09);
	st7701s_write_command(0xC100); st7701s_write_data(0x0B);//78
	st7701s_write_command(0xC200); st7701s_write_data(0x78);//78
	st7701s_write_command(0xD000); st7701s_write_data(0x88);
	st7701s_write_command(0xE000); st7701s_write_data(0X00);
	st7701s_write_command(0xE001); st7701s_write_data(0X00);
	st7701s_write_command(0xE002); st7701s_write_data(0x02);
	st7701s_write_command(0xE100); st7701s_write_data(0x04);
	st7701s_write_command(0xE101); st7701s_write_data(0X00);
	st7701s_write_command(0xE102); st7701s_write_data(0X00);
	st7701s_write_command(0xE103); st7701s_write_data(0X00);
	st7701s_write_command(0xE104); st7701s_write_data(0x05);
	st7701s_write_command(0xE105); st7701s_write_data(0X00);
	st7701s_write_command(0xE106); st7701s_write_data(0X00);
	st7701s_write_command(0xE107); st7701s_write_data(0X00);
	st7701s_write_command(0xE108); st7701s_write_data(0X00);
	st7701s_write_command(0xE109); st7701s_write_data(0x20);
	st7701s_write_command(0xE10A); st7701s_write_data(0x20);
	st7701s_write_command(0xE200); st7701s_write_data(0x00);
	st7701s_write_command(0xE201); st7701s_write_data(0x00);
	st7701s_write_command(0xE202); st7701s_write_data(0x00);
	st7701s_write_command(0xE203); st7701s_write_data(0x00);
	st7701s_write_command(0xE204); st7701s_write_data(0x00);
	st7701s_write_command(0xE205); st7701s_write_data(0X00);
	st7701s_write_command(0xE206); st7701s_write_data(0x00);
	st7701s_write_command(0xE207); st7701s_write_data(0X00);
	st7701s_write_command(0xE208); st7701s_write_data(0x00);
	st7701s_write_command(0xE209); st7701s_write_data(0X00);
	st7701s_write_command(0xE20A); st7701s_write_data(0x00);
	st7701s_write_command(0xE20B); st7701s_write_data(0X00);
	st7701s_write_command(0xE20C); st7701s_write_data(0X00);
	st7701s_write_command(0xE300); st7701s_write_data(0X00);
	st7701s_write_command(0xE301); st7701s_write_data(0X00);
	st7701s_write_command(0xE302); st7701s_write_data(0x33);
	st7701s_write_command(0xE303); st7701s_write_data(0x00);//33
	st7701s_write_command(0xE400); st7701s_write_data(0x22);
	st7701s_write_command(0xE401); st7701s_write_data(0x00);
	st7701s_write_command(0xE500); st7701s_write_data(0x04);
	st7701s_write_command(0xE501); st7701s_write_data(0x5C);
	st7701s_write_command(0xE502); st7701s_write_data(0xA0);
	st7701s_write_command(0xE503); st7701s_write_data(0xA0);
	st7701s_write_command(0xE504); st7701s_write_data(0x06);
	st7701s_write_command(0xE505); st7701s_write_data(0x5C);
	st7701s_write_command(0xE506); st7701s_write_data(0xA0);
	st7701s_write_command(0xE507); st7701s_write_data(0xA0);
	st7701s_write_command(0xE508); st7701s_write_data(0x00);
	st7701s_write_command(0xE509); st7701s_write_data(0x00);
	st7701s_write_command(0xE50A); st7701s_write_data(0x00);
	st7701s_write_command(0xE50B); st7701s_write_data(0x00);
	st7701s_write_command(0xE50C); st7701s_write_data(0x00);
	st7701s_write_command(0xE50D); st7701s_write_data(0x00);
	st7701s_write_command(0xE50E); st7701s_write_data(0x00);
	st7701s_write_command(0xE50F); st7701s_write_data(0x00);
	st7701s_write_command(0xE600); st7701s_write_data(0X00);
	st7701s_write_command(0xE601); st7701s_write_data(0X00);
	st7701s_write_command(0xE602); st7701s_write_data(0x33);
	st7701s_write_command(0xE603); st7701s_write_data(0x00);
	st7701s_write_command(0xE700); st7701s_write_data(0x22);
	st7701s_write_command(0xE701); st7701s_write_data(0x00);
	st7701s_write_command(0xE800); st7701s_write_data(0x05);
	st7701s_write_command(0xE801); st7701s_write_data(0x5C);
	st7701s_write_command(0xE802); st7701s_write_data(0xA0);
	st7701s_write_command(0xE803); st7701s_write_data(0xA0);
	st7701s_write_command(0xE804); st7701s_write_data(0x07);
	st7701s_write_command(0xE805); st7701s_write_data(0x5C);
	st7701s_write_command(0xE806); st7701s_write_data(0xA0);
	st7701s_write_command(0xE807); st7701s_write_data(0xA0);
	st7701s_write_command(0xE808); st7701s_write_data(0x00);
	st7701s_write_command(0xE809); st7701s_write_data(0x00);
	st7701s_write_command(0xE80A); st7701s_write_data(0x00);
	st7701s_write_command(0xE80B); st7701s_write_data(0x00);
	st7701s_write_command(0xE80C); st7701s_write_data(0x00);
	st7701s_write_command(0xE80D); st7701s_write_data(0x00);
	st7701s_write_command(0xE80E); st7701s_write_data(0x00);
	st7701s_write_command(0xE80F); st7701s_write_data(0x00);
	st7701s_write_command(0xEB00); st7701s_write_data(0x02);
	st7701s_write_command(0xEB01); st7701s_write_data(0X00);
	st7701s_write_command(0xEB02); st7701s_write_data(0x40);
	st7701s_write_command(0xEB03); st7701s_write_data(0x40);
	st7701s_write_command(0xEB04); st7701s_write_data(0x00);
	st7701s_write_command(0xEB05); st7701s_write_data(0x00);
	st7701s_write_command(0xEB06); st7701s_write_data(0x00);											   
	st7701s_write_command(0xEC00); st7701s_write_data(0x00);
	st7701s_write_command(0xEC01); st7701s_write_data(0X00);
	st7701s_write_command(0xED00); st7701s_write_data(0xFA);
	st7701s_write_command(0xED01); st7701s_write_data(0x45);
	st7701s_write_command(0xED02); st7701s_write_data(0x0B);
	st7701s_write_command(0xED03); st7701s_write_data(0xFF);
	st7701s_write_command(0xED04); st7701s_write_data(0xFF);
	st7701s_write_command(0xED05); st7701s_write_data(0xFF);
	st7701s_write_command(0xED06); st7701s_write_data(0xFF);
	st7701s_write_command(0xED07); st7701s_write_data(0xfF);
	st7701s_write_command(0xED08); st7701s_write_data(0xFf);
	st7701s_write_command(0xED09); st7701s_write_data(0xFF);
	st7701s_write_command(0xED0A); st7701s_write_data(0xfF);
	st7701s_write_command(0xED0B); st7701s_write_data(0xFF);
	st7701s_write_command(0xED0C); st7701s_write_data(0xFF);
	st7701s_write_command(0xED0D); st7701s_write_data(0xB0);
	st7701s_write_command(0xED0E); st7701s_write_data(0x54);
	st7701s_write_command(0xED0F); st7701s_write_data(0xAF);
	st7701s_write_command(0xEF00); st7701s_write_data(0x08);
	st7701s_write_command(0xEF01); st7701s_write_data(0x08);
	st7701s_write_command(0xEF02); st7701s_write_data(0x08);
	st7701s_write_command(0xEF03); st7701s_write_data(0x45);
	st7701s_write_command(0xEF04); st7701s_write_data(0x3F);
	st7701s_write_command(0xEF05); st7701s_write_data(0x54);
	st7701s_write_command(0xFF00); st7701s_write_data(0x77);
	st7701s_write_command(0xFF01); st7701s_write_data(0x01);
	st7701s_write_command(0xFF02); st7701s_write_data(0X00);
	st7701s_write_command(0xFF03); st7701s_write_data(0X00);
	st7701s_write_command(0xFF04); st7701s_write_data(0x13);
	st7701s_write_command(0xE800); st7701s_write_data(0x00);
	st7701s_write_command(0xE801); st7701s_write_data(0x0C);

	st7701s_write_command(0xFF00); st7701s_write_data(0x77);
	st7701s_write_command(0xFF01); st7701s_write_data(0x01);
	st7701s_write_command(0xFF02); st7701s_write_data(0X00);
	st7701s_write_command(0xFF03); st7701s_write_data(0X00);
	st7701s_write_command(0xFF04); st7701s_write_data(0X00);
	st7701s_write_command(0x1100); st7701s_write_data(0x00);

	sunxi_lcd_delay_ms(120); 
	st7701s_write_command(0xFF00); st7701s_write_data(0x77);
	st7701s_write_command(0xFF01); st7701s_write_data(0x01);
	st7701s_write_command(0xFF02); st7701s_write_data(0X00);
	st7701s_write_command(0xFF03); st7701s_write_data(0X00);
	st7701s_write_command(0xFF04); st7701s_write_data(0x13);

	st7701s_write_command(0xE800); st7701s_write_data(0x00);
	st7701s_write_command(0xE801); st7701s_write_data(0x0e);

	sunxi_lcd_delay_ms(10);
	st7701s_write_command(0xE800); st7701s_write_data(0x00);
	st7701s_write_command(0xE801); st7701s_write_data(0x00);
	st7701s_write_command(0x3a00); st7701s_write_data(0x77);
	st7701s_write_command(0x3600); st7701s_write_data(0x00);

	sunxi_lcd_delay_ms(50);  
	st7701s_write_command(0x2900); st7701s_write_data(0x00);
	
	return;
}

static void LCD_panel_exit(u32 sel)
{
	return ;
}

//sel: 0:lcd0; 1:lcd1
static s32 LCD_user_defined_func(u32 sel, u32 para1, u32 para2, u32 para3)
{
	return 0;
}

__lcd_panel_t tft043_st7701s = {
	.name = "tft043_st7701s",
	.func = {
		.cfg_panel_info = LCD_cfg_panel_info,
		.cfg_open_flow = LCD_open_flow,
		.cfg_close_flow = LCD_close_flow,
		.lcd_user_defined_func = LCD_user_defined_func,
	},
};
