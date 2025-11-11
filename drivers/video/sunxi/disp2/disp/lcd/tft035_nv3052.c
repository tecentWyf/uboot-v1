#include "tft035_nv3052.h"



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

// static void nv3052_spi_wr(u32 value);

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



   // GPIOA_DATA_REG &= ~GPIOA_PIN4_MASK;

   // sunxi_lcd_delay_ms(100);

   // GPIOA_DATA_REG |= GPIOA_PIN4_MASK;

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



static void nv3052_write_command(uint16_t cmd)

{

    lcd_cs_clr();



    lcd_spi_write_byte(0xFA);

    lcd_spi_write_byte(cmd);



    lcd_cs_set();

}



static void nv3052_write_data(uint8_t data)

{

    lcd_cs_clr();



	lcd_data_clr();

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

	LCD_OPEN_FUNC(sel, LCD_power_on, 10);   //open lcd power, and delay 50ms

	LCD_OPEN_FUNC(sel, LCD_panel_init, 10);   //open lcd power, than delay 200ms

	LCD_OPEN_FUNC(sel, sunxi_lcd_tcon_enable, 0);     //open lcd controller, and delay 100ms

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

    sunxi_lcd_delay_ms(20);

    lcd_reset_set();

	sunxi_lcd_delay_ms(50);



    nv3052_write_command(0xFF);nv3052_write_data(0x30);

    nv3052_write_command(0xFF);nv3052_write_data(0x52);

    nv3052_write_command(0xFF);nv3052_write_data(0x01);

    nv3052_write_command(0xE3);nv3052_write_data(0x00);

    nv3052_write_command(0x40);nv3052_write_data(0x00);

    nv3052_write_command(0x03);nv3052_write_data(0x40);

    nv3052_write_command(0x04);nv3052_write_data(0x00);

    nv3052_write_command(0x05);nv3052_write_data(0x03);

    nv3052_write_command(0x08);nv3052_write_data(0x00);

    nv3052_write_command(0x09);nv3052_write_data(0x07);

    nv3052_write_command(0x0A);nv3052_write_data(0x01);

    nv3052_write_command(0x0B);nv3052_write_data(0x32);

    nv3052_write_command(0x0C);nv3052_write_data(0x32);

    nv3052_write_command(0x0D);nv3052_write_data(0x0B);

    nv3052_write_command(0x0E);nv3052_write_data(0x00);

    nv3052_write_command(0x23);nv3052_write_data(0xA2); 



    nv3052_write_command(0x24);nv3052_write_data(0x0c);

    nv3052_write_command(0x25);nv3052_write_data(0x06);

    nv3052_write_command(0x26);nv3052_write_data(0x14);

    nv3052_write_command(0x27);nv3052_write_data(0x14);



    nv3052_write_command(0x38);nv3052_write_data(0x9C); 

    nv3052_write_command(0x39);nv3052_write_data(0xA7); 

    nv3052_write_command(0x3A);nv3052_write_data(0x47); 



    nv3052_write_command(0x28);nv3052_write_data(0x40);

    nv3052_write_command(0x29);nv3052_write_data(0x01);

    nv3052_write_command(0x2A);nv3052_write_data(0xdf);

    nv3052_write_command(0x49);nv3052_write_data(0x3C);   

    nv3052_write_command(0x91);nv3052_write_data(0x57); 

    nv3052_write_command(0x92);nv3052_write_data(0x57); 

    nv3052_write_command(0xA0);nv3052_write_data(0x55);

    nv3052_write_command(0xA1);nv3052_write_data(0x50);

    nv3052_write_command(0xA4);nv3052_write_data(0x9C);

    nv3052_write_command(0xA7);nv3052_write_data(0x02);  

    nv3052_write_command(0xA8);nv3052_write_data(0x01);  

    nv3052_write_command(0xA9);nv3052_write_data(0x01);  

    nv3052_write_command(0xAA);nv3052_write_data(0xFC);  

    nv3052_write_command(0xAB);nv3052_write_data(0x28);  

    nv3052_write_command(0xAC);nv3052_write_data(0x06);  

    nv3052_write_command(0xAD);nv3052_write_data(0x06);  

    nv3052_write_command(0xAE);nv3052_write_data(0x06);  

    nv3052_write_command(0xAF);nv3052_write_data(0x03);  

    nv3052_write_command(0xB0);nv3052_write_data(0x08);  

    nv3052_write_command(0xB1);nv3052_write_data(0x26);  

    nv3052_write_command(0xB2);nv3052_write_data(0x28);  

    nv3052_write_command(0xB3);nv3052_write_data(0x28);  

    nv3052_write_command(0xB4);nv3052_write_data(0x03);  

    nv3052_write_command(0xB5);nv3052_write_data(0x08);  

    nv3052_write_command(0xB6);nv3052_write_data(0x26);  

    nv3052_write_command(0xB7);nv3052_write_data(0x08);  

    nv3052_write_command(0xB8);nv3052_write_data(0x26); 

    nv3052_write_command(0xF0);nv3052_write_data(0x00); 

    nv3052_write_command(0xF6);nv3052_write_data(0xC0);



    nv3052_write_command(0xFF);nv3052_write_data(0x30);

    nv3052_write_command(0xFF);nv3052_write_data(0x52);

    nv3052_write_command(0xFF);nv3052_write_data(0x02);

    nv3052_write_command(0xB0);nv3052_write_data(0x0B);

    nv3052_write_command(0xB1);nv3052_write_data(0x16);

    nv3052_write_command(0xB2);nv3052_write_data(0x17); 

    nv3052_write_command(0xB3);nv3052_write_data(0x2C); 

    nv3052_write_command(0xB4);nv3052_write_data(0x32);  

    nv3052_write_command(0xB5);nv3052_write_data(0x3B);  

    nv3052_write_command(0xB6);nv3052_write_data(0x29); 

    nv3052_write_command(0xB7);nv3052_write_data(0x40);   

    nv3052_write_command(0xB8);nv3052_write_data(0x0d);

    nv3052_write_command(0xB9);nv3052_write_data(0x05);

    nv3052_write_command(0xBA);nv3052_write_data(0x12);

    nv3052_write_command(0xBB);nv3052_write_data(0x10);

    nv3052_write_command(0xBC);nv3052_write_data(0x12);

    nv3052_write_command(0xBD);nv3052_write_data(0x15);

    nv3052_write_command(0xBE);nv3052_write_data(0x19);              

    nv3052_write_command(0xBF);nv3052_write_data(0x0E);

    nv3052_write_command(0xC0);nv3052_write_data(0x16);  

    nv3052_write_command(0xC1);nv3052_write_data(0x0A);

    nv3052_write_command(0xD0);nv3052_write_data(0x0C);

    nv3052_write_command(0xD1);nv3052_write_data(0x17);

    nv3052_write_command(0xD2);nv3052_write_data(0x14);

    nv3052_write_command(0xD3);nv3052_write_data(0x2E);   

    nv3052_write_command(0xD4);nv3052_write_data(0x32);   

    nv3052_write_command(0xD5);nv3052_write_data(0x3C);  

    nv3052_write_command(0xD6);nv3052_write_data(0x22);

    nv3052_write_command(0xD7);nv3052_write_data(0x3D);

    nv3052_write_command(0xD8);nv3052_write_data(0x0D);

    nv3052_write_command(0xD9);nv3052_write_data(0x07);

    nv3052_write_command(0xDA);nv3052_write_data(0x13);

    nv3052_write_command(0xDB);nv3052_write_data(0x13);

    nv3052_write_command(0xDC);nv3052_write_data(0x11);

    nv3052_write_command(0xDD);nv3052_write_data(0x15);

    nv3052_write_command(0xDE);nv3052_write_data(0x19);                   

    nv3052_write_command(0xDF);nv3052_write_data(0x10);

    nv3052_write_command(0xE0);nv3052_write_data(0x17);    

    nv3052_write_command(0xE1);nv3052_write_data(0x0A);

    nv3052_write_command(0xFF);nv3052_write_data(0x30);

    nv3052_write_command(0xFF);nv3052_write_data(0x52);

    nv3052_write_command(0xFF);nv3052_write_data(0x03);   

    nv3052_write_command(0x00);nv3052_write_data(0x2A);

    nv3052_write_command(0x01);nv3052_write_data(0x2A);

    nv3052_write_command(0x02);nv3052_write_data(0x2A);

    nv3052_write_command(0x03);nv3052_write_data(0x2A);

    nv3052_write_command(0x04);nv3052_write_data(0x61);  

    nv3052_write_command(0x05);nv3052_write_data(0x80);   

    nv3052_write_command(0x06);nv3052_write_data(0xc7);   

    nv3052_write_command(0x07);nv3052_write_data(0x01);  

    nv3052_write_command(0x08);nv3052_write_data(0x03); 

    nv3052_write_command(0x09);nv3052_write_data(0x04);

    nv3052_write_command(0x70);nv3052_write_data(0x22);

    nv3052_write_command(0x71);nv3052_write_data(0x80);

    nv3052_write_command(0x30);nv3052_write_data(0x2A);

    nv3052_write_command(0x31);nv3052_write_data(0x2A);

    nv3052_write_command(0x32);nv3052_write_data(0x2A);

    nv3052_write_command(0x33);nv3052_write_data(0x2A);

    nv3052_write_command(0x34);nv3052_write_data(0x61);

    nv3052_write_command(0x35);nv3052_write_data(0xc5);

    nv3052_write_command(0x36);nv3052_write_data(0x80);

    nv3052_write_command(0x37);nv3052_write_data(0x23);

    nv3052_write_command(0x40);nv3052_write_data(0x03); 

    nv3052_write_command(0x41);nv3052_write_data(0x04); 

    nv3052_write_command(0x42);nv3052_write_data(0x05); 

    nv3052_write_command(0x43);nv3052_write_data(0x06); 

    nv3052_write_command(0x44);nv3052_write_data(0x11); 

    nv3052_write_command(0x45);nv3052_write_data(0xe8); 

    nv3052_write_command(0x46);nv3052_write_data(0xe9); 

    nv3052_write_command(0x47);nv3052_write_data(0x11);

    nv3052_write_command(0x48);nv3052_write_data(0xea); 

    nv3052_write_command(0x49);nv3052_write_data(0xeb);

    nv3052_write_command(0x50);nv3052_write_data(0x07); 

    nv3052_write_command(0x51);nv3052_write_data(0x08); 

    nv3052_write_command(0x52);nv3052_write_data(0x09); 

    nv3052_write_command(0x53);nv3052_write_data(0x0a); 

    nv3052_write_command(0x54);nv3052_write_data(0x11); 

    nv3052_write_command(0x55);nv3052_write_data(0xec); 

    nv3052_write_command(0x56);nv3052_write_data(0xed); 

    nv3052_write_command(0x57);nv3052_write_data(0x11); 

    nv3052_write_command(0x58);nv3052_write_data(0xef); 

    nv3052_write_command(0x59);nv3052_write_data(0xf0); 

    nv3052_write_command(0xB1);nv3052_write_data(0x01); 

    nv3052_write_command(0xB4);nv3052_write_data(0x15); 

    nv3052_write_command(0xB5);nv3052_write_data(0x16); 

    nv3052_write_command(0xB6);nv3052_write_data(0x09); 

    nv3052_write_command(0xB7);nv3052_write_data(0x0f); 

    nv3052_write_command(0xB8);nv3052_write_data(0x0d); 

    nv3052_write_command(0xB9);nv3052_write_data(0x0b); 

    nv3052_write_command(0xBA);nv3052_write_data(0x00); 

    nv3052_write_command(0xC7);nv3052_write_data(0x02); 

    nv3052_write_command(0xCA);nv3052_write_data(0x17); 

    nv3052_write_command(0xCB);nv3052_write_data(0x18); 

    nv3052_write_command(0xCC);nv3052_write_data(0x0a); 

    nv3052_write_command(0xCD);nv3052_write_data(0x10); 

    nv3052_write_command(0xCE);nv3052_write_data(0x0e); 

    nv3052_write_command(0xCF);nv3052_write_data(0x0c); 

    nv3052_write_command(0xD0);nv3052_write_data(0x00); 

    nv3052_write_command(0x81);nv3052_write_data(0x00); 

    nv3052_write_command(0x84);nv3052_write_data(0x15); 

    nv3052_write_command(0x85);nv3052_write_data(0x16); 

    nv3052_write_command(0x86);nv3052_write_data(0x10); 

    nv3052_write_command(0x87);nv3052_write_data(0x0a); 

    nv3052_write_command(0x88);nv3052_write_data(0x0c); 

    nv3052_write_command(0x89);nv3052_write_data(0x0e);

    nv3052_write_command(0x8A);nv3052_write_data(0x02); 

    nv3052_write_command(0x97);nv3052_write_data(0x00); 

    nv3052_write_command(0x9A);nv3052_write_data(0x17); 

    nv3052_write_command(0x9B);nv3052_write_data(0x18);

    nv3052_write_command(0x9C);nv3052_write_data(0x0f);

    nv3052_write_command(0x9D);nv3052_write_data(0x09); 

    nv3052_write_command(0x9E);nv3052_write_data(0x0b); 

    nv3052_write_command(0x9F);nv3052_write_data(0x0d); 

    nv3052_write_command(0xA0);nv3052_write_data(0x01); 

    nv3052_write_command(0xFF);nv3052_write_data(0x30);

    nv3052_write_command(0xFF);nv3052_write_data(0x52);

    nv3052_write_command(0xFF);nv3052_write_data(0x02);  

    nv3052_write_command(0x01);nv3052_write_data(0x01);

    nv3052_write_command(0x02);nv3052_write_data(0xDA);

    nv3052_write_command(0x03);nv3052_write_data(0xBA);

    nv3052_write_command(0x04);nv3052_write_data(0xA8);

    nv3052_write_command(0x05);nv3052_write_data(0x9A);

    nv3052_write_command(0x06);nv3052_write_data(0x70);

    nv3052_write_command(0x07);nv3052_write_data(0xFF);

    nv3052_write_command(0x08);nv3052_write_data(0x91);

    nv3052_write_command(0x09);nv3052_write_data(0x90);

    nv3052_write_command(0x0A);nv3052_write_data(0xFF);

    nv3052_write_command(0x0B);nv3052_write_data(0x8F);

    nv3052_write_command(0x0C);nv3052_write_data(0x60);

    nv3052_write_command(0x0D);nv3052_write_data(0x58);

    nv3052_write_command(0x0E);nv3052_write_data(0x48);

    nv3052_write_command(0x0F);nv3052_write_data(0x38);

    nv3052_write_command(0x10);nv3052_write_data(0x2B);

    nv3052_write_command(0xFF);nv3052_write_data(0x30);

    nv3052_write_command(0xFF);nv3052_write_data(0x52);

    nv3052_write_command(0xFF);nv3052_write_data(0x00);   

    nv3052_write_command(0x36);nv3052_write_data(0x0a);



    nv3052_write_command(0x11);nv3052_write_data(0x00);	 //sleep out

    sunxi_lcd_delay_ms(150);    



    nv3052_write_command(0x29);nv3052_write_data(0x00);	  //display on

    sunxi_lcd_delay_ms(10);  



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



__lcd_panel_t tft035_nv3052 = {

	.name = "tft035_nv3052",

	.func = {

		.cfg_panel_info = LCD_cfg_panel_info,

		.cfg_open_flow = LCD_open_flow,

		.cfg_close_flow = LCD_close_flow,

		.lcd_user_defined_func = LCD_user_defined_func,

	},

};

