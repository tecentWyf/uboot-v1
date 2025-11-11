#include "c070bws044m01.h"

extern s32 bsp_disp_get_panel_info(u32 screen_id, disp_panel_para *info);
static void LCD_power_on(u32 sel);
static void LCD_power_off(u32 sel);
static void LCD_bl_open(u32 sel);
static void LCD_bl_close(u32 sel);

static void LCD_panel_init(u32 sel);
static void LCD_panel_exit(u32 sel);

#define panel_reset(val) sunxi_lcd_gpio_set_value(sel,0,val)
#define power1_en(val) sunxi_lcd_gpio_set_value(sel,1,val)
#define power2_en(val) sunxi_lcd_gpio_set_value(sel,2,val)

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
	LCD_OPEN_FUNC(sel, LCD_power_on, 5);   //open lcd power, and delay 50ms
	LCD_OPEN_FUNC(sel, LCD_panel_init, 40);   //open lcd power, than delay 200ms
	LCD_OPEN_FUNC(sel, sunxi_lcd_tcon_enable, 250);     //open lcd controller, and delay 100ms
	LCD_OPEN_FUNC(sel, LCD_bl_open, 0);     //open lcd backlight, and delay 0ms

	return 0;
}

static s32 LCD_close_flow(u32 sel)
{
	LCD_CLOSE_FUNC(sel, LCD_bl_close, 250);       //close lcd backlight, and delay 0ms
	LCD_CLOSE_FUNC(sel, sunxi_lcd_tcon_disable, 40);         //close lcd controller, and delay 0ms
	LCD_CLOSE_FUNC(sel, LCD_panel_exit,	5);   //open lcd power, than delay 200ms
	LCD_CLOSE_FUNC(sel, LCD_power_off, 600);   //close lcd power, and delay 500ms

	return 0;
}

static void LCD_power_on(u32 sel)
{
	//printk("C070BWS044M01:power on\n");
	sunxi_lcd_power_enable(sel, 0);//open lcd power
	sunxi_lcd_delay_ms(5);
	//power1_en(1);
	sunxi_lcd_delay_ms(20);
	panel_reset(1);
	sunxi_lcd_delay_ms(50);
	panel_reset(0);
	sunxi_lcd_delay_ms(50);
	panel_reset(1);
	sunxi_lcd_delay_ms(5);
	sunxi_lcd_pin_cfg(sel, 1);
}

static void LCD_power_off(u32 sel)
{
	//printk("C070BWS044M01:power off\n");
	sunxi_lcd_pin_cfg(sel, 0);
	//power1_en(0);
	sunxi_lcd_delay_ms(20);
	panel_reset(0);
	sunxi_lcd_delay_ms(10);
	sunxi_lcd_power_disable(sel, 0);//close lcd power
}

static void LCD_bl_open(u32 sel)
{
	//printk("C070BWS044M01:backlight on\n");
	sunxi_lcd_pwm_enable(sel);
	sunxi_lcd_backlight_enable(sel);//config lcd_bl_en pin to open lcd backlight
}

static void LCD_bl_close(u32 sel)
{
	//printk("C070BWS044M01:backlight off\n");
	sunxi_lcd_backlight_disable(sel);//config lcd_bl_en pin to close lcd backlight
	sunxi_lcd_pwm_disable(sel);
}

#define REGFLAG_DELAY 0XFE
#define REGFLAG_END_OF_TABLE 0xFD // END OF REGISTERS MARKER

struct LCM_setting_table {
    u8 cmd;
    u32 count;
    u8 para_list[64];
};
static struct LCM_setting_table LCM_c070bws044m01_setting[] = {
#if 0
//JD9367 initial code
//Page0
{0xE0,1,{0x00}},
//--- PASSWORD  ----//
{0xE1,1,{0x93}},
{0xE2,1,{0x65}},
{0xE3,1,{0xF8}},
//{0x80,1,{0x03}},//0x03:4-Lane;0x02:3-Lane
//Page0
{0xE0,1,{0x00}},
//--- Sequence Ctrl----//
{0x70,1,{0x02}},//DC0,DC1
{0x71,1,{0x23}},//DC2,DC3
{0x72,1,{0x06}},//DC7
//{0xE6,1,{0x02}},//Watch dog
//{0xE7,1,{0x02}},//Watch dog
//{0x80,1,{0x03}},
//Page4
//{0xE0,1,{0x04}},
//{0x2D,1,{0x03}},//lansel select by internal reg
//--- Page1----//
{0xE0,1,{0x01}},
//Set VCOM
{0x00,1,{0x00}},
{0x01,1,{0xA0}},//0x7F
//Set VCOM_Reverse
{0x03,1,{0x00}},
{0x04,1,{0xA0}},//0x7F
//Set Gamma Power,VGMP,VGMN,VGSP,VGSN
{0x17,1,{0x00}},
{0x18,1,{0xB1}},//VGMP=4.8V
{0x19,1,{0x00}},
{0x1A,1,{0x00}},
{0x1B,1,{0xB1}},//VGMN=-4.8V
{0x1C,1,{0x00}},
//Set Gate Power
{0x1F,1,{0x3E}},//VGH_R= 17V
{0x20,1,{0x2D}},//VGL_R= -10V
{0x21,1,{0x2D}},//VGL_R2 = -10V
{0x22,1,{0x0E}},//PA[6]=0,PA[5]=0,PA[4]=0,PA[0]=0
//{0x23,1,{0x00}},//AP,VGH_NC,VGL_NC
//VDDA_Disable
//{0x24,1,{0x38}},//VGH_EN=0,VGL_EN=0
//{0x26,1,{0xD3}},//VDDD from IOVCC
//SETPANEL
{0x37,1,{0x19}},//SS=1,BGR=1
//SET RGBCYC
{0x38,1,{0x05}},//JDT=100 column inversion
{0x39,1,{0x08}},//RGB_N_EQ1,modify 20140806
{0x3A,1,{0x12}},//RGB_N_EQ2,modify 20140806
{0x3C,1,{0x78}},//SET EQ3 for TE_H
{0x3E,1,{0x80}},//SET CHGEN_OFF,modify 20140806
{0x3F,1,{0x80}},//SET CHGEN_OFF2,modify 20140806
//Set TCON
{0x40,1,{0x06}},//RSO=800 RGB
{0x41,1,{0xA0}},//LN=640->1280 line
//{0x4A,0x35);//BIST
//--- power voltage----//
{0x55,1,{0x01}},//DCDCM=1111,no output
{0x56,1,{0x01}},
{0x57,1,{0x69}},//[7:5]VGH_RT,[4:2]=VGL_RT,[1:0]=VCL_RT
{0x58,1,{0x0A}},//AVDD_S
{0x59,1,{0x0A}},//VCL=-2.7V
{0x5A,1,{0x28}},//VGH=19V
{0x5B,1,{0x19}},//VGL=-12V
//--- Gamma 2.2 ----//
{0x5D,1,{0x7C}},//255
{0x5E,1,{0x5E}},//251
{0x5F,1,{0x4E}},//247
{0x60,1,{0x41}},//243
{0x61,1,{0x3F}},//235
{0x62,1,{0x31}},//227
{0x63,1,{0x37}},//211
{0x64,1,{0x23}},//191
{0x65,1,{0x3E}},//159
{0x66,1,{0x3F}},//128
{0x67,1,{0x40}},//96
{0x68,1,{0x5E}},//64
{0x69,1,{0x4F}},//44
{0x6A,1,{0x57}},//28
{0x6B,1,{0x4B}},//20
{0x6C,1,{0x49}},//12
{0x6D,1,{0x2F}},//8
{0x6E,1,{0x03}},//4
{0x6F,1,{0x00}},//0
{0x70,1,{0x7C}},//255
{0x71,1,{0x5E}},//251
{0x72,1,{0x4E}},//247
{0x73,1,{0x41}},//243
{0x74,1,{0x3F}},//235
{0x75,1,{0x31}},//227
{0x76,1,{0x37}},//211
{0x77,1,{0x23}},//191
{0x78,1,{0x3E}},//159
{0x79,1,{0x3F}},//128
{0x7A,1,{0x40}},//96
{0x7B,1,{0x5E}},//64
{0x7C,1,{0x4F}},//44
{0x7D,1,{0x57}},//28
{0x7E,1,{0x4B}},//20
{0x7F,1,{0x49}},//12
{0x80,1,{0x2F}},//8
{0x81,1,{0x03}},//4
{0x82,1,{0x00}},//0
//Page2,for GIP
{0xE0,1,{0x02}},
//GIP_L Pin mapping
{0x00,1,{0x47}},
{0x01,1,{0x47}},
{0x02,1,{0x45}},
{0x03,1,{0x45}},
{0x04,1,{0x4B}},
{0x05,1,{0x4B}},
{0x06,1,{0x49}},
{0x07,1,{0x49}},
{0x08,1,{0x41}},
{0x09,1,{0x1F}},
{0x0A,1,{0x1F}},
{0x0B,1,{0x1F}},
{0x0C,1,{0x1F}},
{0x0D,1,{0x1F}},
{0x0E,1,{0x1F}},
{0x0F,1,{0x43}},
{0x10,1,{0x1F}},
{0x11,1,{0x1F}},
{0x12,1,{0x1F}},
{0x13,1,{0x1F}},
{0x14,1,{0x1F}},
{0x15,1,{0x1F}},
//GIP_R Pin mapping
{0x16,1,{0x46}},
{0x17,1,{0x46}},
{0x18,1,{0x44}},
{0x19,1,{0x44}},
{0x1A,1,{0x4A}},
{0x1B,1,{0x4A}},
{0x1C,1,{0x48}},
{0x1D,1,{0x48}},
{0x1E,1,{0x40}},
{0x1F,1,{0x1F}},
{0x20,1,{0x1F}},
{0x21,1,{0x1F}},
{0x22,1,{0x1F}},
{0x23,1,{0x1F}},
{0x24,1,{0x1F}},
{0x25,1,{0x42}},
{0x26,1,{0x1F}},
{0x27,1,{0x1F}},
{0x28,1,{0x1F}},
{0x29,1,{0x1F}},
{0x2A,1,{0x1F}},
{0x2B,1,{0x1F}},
//GIP_L_GS Pin mapping
//{0x2C,1,{0x1F}},
//{0x2D,1,{0x1F}},
//{0x2E,1,{0x00}},
//{0x2F,1,{0x02}},
//{0x30,1,{0x08}},
//{0x31,1,{0x08}},
//{0x32,1,{0x0A}},
//{0x33,1,{0x0A}},
//{0x34,1,{0x04}},
//{0x35,1,{0x1F}},
//{0x36,1,{0x1F}},
//{0x37,1,{0x1F}},
//{0x38,1,{0x1F}},
//{0x39,1,{0x1F}},
//{0x3A,1,{0x1F}},
//{0x3B,1,{0x04}},
//{0x3C,1,{0x06}},
//{0x3D,1,{0x06}},
//{0x3E,1,{0x12}},
//{0x3F,1,{0x10}},
//{0x40,1,{0x1F}},
//{0x41,1,{0x1F}},
//GIP_R_GS Pin mapping
//{0x42,1,{0x1F}},
//{0x43,1,{0x1F}},
//{0x44,1,{0x01}},
//{0x45,1,{0x03}},
//{0x46,1,{0x09}},
//{0x47,1,{0x09}},
//{0x48,1,{0x0B}},
//{0x49,1,{0x0B}},
//{0x4A,1,{0x05}},
//{0x4B,1,{0x1F}},
//{0x4C,1,{0x1F}},
//{0x4D,1,{0x1F}},
//{0x4E,1,{0x1F}},
//{0x4F,1,{0x1F}},
//{0x50,1,{0x1F}},
//{0x51,1,{0x05}},
//{0x52,1,{0x07}},
//{0x53,1,{0x07}},
//{0x54,1,{0x13}},
//{0x55,1,{0x11}},
//{0x56,1,{0x1F}},
//{0x57,1,{0x1F}},
//GIP Timing
{0x58,1,{0x40}},
{0x59,1,{0x00}},
{0x5A,1,{0x00}},
{0x5B,1,{0x30}},//STV_Num
{0x5C,1,{0x03}},//STV_S0
{0x5D,1,{0x30}},//STV_W,STV_S1
{0x5E,1,{0x01}},//STV_S2
{0x5F,1,{0x02}},//STV_S3
{0x60,1,{0x00}},//ETV_W,ETV_S1
{0x61,1,{0x01}},//ETV_S2
{0x62,1,{0x02}},//ETV_S3
{0x63,1,{0x03}},//SETV_ON
{0x64,1,{0x6B}},//SETV_OFF
{0x65,1,{0x00}},//ETV_EN,ETV_NUM
{0x66,1,{0x00}},//ETV_S0
{0x67,1,{0x73}},//CKV0_NUM,CKV0_W
{0x68,1,{0x05}},//CKV0_S0
{0x69,1,{0x06}},//CKV0_ON
{0x6A,1,{0x70}},//CKV0_OFF
{0x6B,1,{0x08}},//CKV0_DUM
{0x6C,1,{0x00}},//EOLR,GEQ_LINE,GEQ_W
{0x6D,1,{0x04}},//GEQ_GGND1
{0x6E,1,{0x04}},//GEQ_GGND2
{0x6F,1,{0x88}},//GIPDR,VGHO_SEL,VGLO_SEL,VGLO_SEL2,CKV_GROUP,CKV1_CON,CKV0_CON
{0x70,1,{0x00}},//CKV1_NUM,CKV1_W
{0x71,1,{0x00}},//CKV1_S0
{0x72,1,{0x06}},//CKV1_ON
{0x73,1,{0x7B}},//CKV1_OFF
{0x74,1,{0x00}},//CKV1_DUM
{0x75,1,{0x07}},//FLM_EN,FLM_W
{0x76,1,{0x00}},//FLM_ON
{0x77,1,{0x5D}},//VEN_EN,VEN_W,FLM_NUM
{0x78,1,{0x17}},//FLM_OFF
{0x79,1,{0x1F}},//VEN_W
{0x7A,1,{0x00}},//VEN_S0
{0x7B,1,{0x00}},//VEN_S1
{0x7C,1,{0x00}},//VEN_DUM
{0x7D,1,{0x03}},//VEN_ON
{0x7E,1,{0x7B}},//VEN_OFF

{0xE0,1,{0x01}},
{0x0E,1,{0x01}},

{0xE0,1,{0x03}},
{0x98,1,{0x2F}},
//page4 esd add
//{0xE0,1,{0x04}},
//{0x2B,1,{0x2B}},
//{0x2E,1,{0x44}},
//Page0
{0xE0,1,{0x00}},
//{0xE6,1,{0x02}},//Watch dog
//{0xE7,1,{0x02}},//Watch dog
//SLPOUT
#endif
{0x11,0,{0x00}},
{REGFLAG_DELAY,REGFLAG_DELAY,{120}},
{0x29,0,{0x00}},//DSPON
{REGFLAG_DELAY,REGFLAG_DELAY,{5}},
{0x35,1,{0x00}},
{REGFLAG_END_OF_TABLE,REGFLAG_END_OF_TABLE,{}}
};

static void LCD_panel_init(u32 sel)
{
	int i=0;
	//printk("C070BWS044M01:lcd panel init\n");
	sunxi_lcd_dsi_clk_enable(sel);
	for(i=0;;i++)
	{
		if(LCM_c070bws044m01_setting[i].count == REGFLAG_END_OF_TABLE)
			break;
		else if (LCM_c070bws044m01_setting[i].count == REGFLAG_DELAY)
			sunxi_lcd_delay_ms(LCM_c070bws044m01_setting[i].para_list[0]);
		else
			sunxi_lcd_dsi_dcs_write(sel,LCM_c070bws044m01_setting[i].cmd,LCM_c070bws044m01_setting[i].para_list,LCM_c070bws044m01_setting[i].count);
	}

	return;
}

static void LCD_panel_exit(u32 sel)
{
	//printk("C070BWS044M01:lcd panel exit\n");
	sunxi_lcd_dsi_dcs_write_0para(sel,DSI_DCS_SET_DISPLAY_OFF);
	sunxi_lcd_delay_ms(20);
	sunxi_lcd_dsi_dcs_write_0para(sel,DSI_DCS_ENTER_SLEEP_MODE);
	sunxi_lcd_delay_ms(80);
	return ;
}

//sel: 0:lcd0; 1:lcd1
static s32 LCD_user_defined_func(u32 sel, u32 para1, u32 para2, u32 para3)
{
	return 0;
}

__lcd_panel_t c070bws044m01_panel = {
	/* panel driver name, must mach the name of lcd_drv_name in sys_config.fex */
	.name = "c070bws044m01",
	.func = {
		.cfg_panel_info = LCD_cfg_panel_info,
		.cfg_open_flow = LCD_open_flow,
		.cfg_close_flow = LCD_close_flow,
		.lcd_user_defined_func = LCD_user_defined_func,
	},
};
