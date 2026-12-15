/*
 * nl_tmag.c - TMAG5273C demo
 * 08-05-2025 E. Brombaugh
 */
 
/*
 * Pin assignments for 20-pin package
 * Pin # | GPIO     | Signal   | Function
 *  1      PD4        USB_DP     USB Data +
 *  2      PD5        USB_DPU    USB pullup
 *  3      PD6    	  JS_NW      Joystick NW switch
 *  4      PD7    	  NRST       Low-true reset
 *  5      PA1        JS_NE		 Joystick NE switch
 *  6      PA2   	  JS_CTR	 Joystick Center switch
 *  7      VSS        GND		 Power
 *  8      PD0        JS_SE      Joystick SE switch
 *  9      VDD        +3.3V      Power
 *  10     PC0        JS_SW      Joystick SW switch
 *  11     PC1        SDA        I2C data / piezo
 *  12     PC2        SCL        I2C clock / piezo 
 *  13     PC3        LCD_NRST   Display low-rtue reset
 *  14     PC4        LCD_D/C    Display cmd/data 
 *  15     PC5        LCD_SCLK   Display serial clock
 *  16     PC6        LCD_MOSI   Display serial data
 *  17     PC7        LCD_CS     Display select 
 *  18     PD1        SWIO       Programmer 
 *  19     PD2        LCD_BKL    Display backlight 
 *  20     PD3        USB_DM     USB Data - 
 */

#include "ch32fun.h"
#include <stdio.h>
#include <string.h>
#include "systick.h"
#include "gfx.h"
#include "lcd.h"
#include "i2c_master.h"

// I2C DUT
#define I2C_ADDR 0x47

/* build version in simple format */
const char *fwVersionStr = "V1.0";

/* build time */
const char *bdate = __DATE__;
const char *btime = __TIME__;

/* menu stuff */
const char *step_names[4] = 
{
	"Full",
	"Half",
	"Qrtr",
	"----",
};


const char *dir_names[2] = 
{
	"CW ",
	"CCW",
};

/*s
 * Convert HSV triple to RGB triple
 * use algorithm from
 * http://en.wikipedia.org/wiki/HSL_and_HSV#Converting_to_RGB
 */
void ws281x_hsv2rgb(uint8_t rgb[], uint8_t hsv[])
{
	uint16_t C;
	int16_t Hprime, Cscl;
	uint8_t hs, X, m;
	
	/* default */
	rgb[0] = 0;
	rgb[1] = 0;
	rgb[2] = 0;
	
	/* calcs are easy if v = 0 */
	if(hsv[2] == 0)
		return;
	
	/* C is the chroma component */
	C = ((uint16_t)hsv[1] * (uint16_t)hsv[2])>>8;
	
	/* Hprime is fixed point with range 0-5.99 representing hue sector */
	Hprime = (int16_t)hsv[0] * 6;
	
	/* get intermediate value X */
	Cscl = (Hprime%512)-256;
	Cscl = Cscl < 0 ? -Cscl : Cscl;
	Cscl = 256 - Cscl;
	X = ((uint16_t)C * Cscl)>>8;
	
	/* m is value offset */
	m = hsv[2] - C;
	
	/* get the hue sector (1 of 6) */
	hs = (Hprime)>>8;
	
	/* map by sector */
	switch(hs)
	{
		case 0:
			/* Red -> Yellow sector */
			rgb[0] = C + m;
			rgb[1] = X + m;
			rgb[2] = m;
			break;
		
		case 1:
			/* Yellow -> Green sector */
			rgb[0] = X + m;
			rgb[1] = C + m;
			rgb[2] = m;
			break;
		
		case 2:
			/* Green -> Cyan sector */
			rgb[0] = m;
			rgb[1] = C + m;
			rgb[2] = X + m;
			break;
		
		case 3:
			/* Cyan -> Blue sector */
			rgb[0] = m;
			rgb[1] = X + m;
			rgb[2] = C + m;
			break;
		
		case 4:
			/* Blue -> Magenta sector */
			rgb[0] = X + m;
			rgb[1] = m;
			rgb[2] = C + m;
			break;
		
		case 5:
			/* Magenta -> Red sector */
			rgb[0] = C + m;
			rgb[1] = m;
			rgb[2] = X + m;
			break;
	}
}

/*
 * Start here
 */
int main()
{
	// setup basic stuff - clocks, serial, etc
	SystemInit();

	// start serial @ default 115200bps
	Delay_Ms( 100 );
	printf("\r\r\n\nI2C Test\n\r");
	printf("Version: %s\n\r", fwVersionStr);
	printf("Build Date: %s\n\r", bdate);
	printf("Build Time: %s\n\r", btime);
	printf("System Clock: %d\n\r", FUNCONF_SYSTEM_CORE_CLOCK);
	printf("\n\n");
	
	/* init systick */
	systick_init();
	printf("initialized systick IRQ\n\r");
	
	/* init lcd */
	char textbuf[10];
	gfx_init(&ST7735_drvr);
	gfx_drawstr(0, 0, "I2C Test");
	lcd_bkl(1);
	printf("initialized graphics & LCD\n\r");
	
	/* init I2C */
	i2c_master_init();
	printf("initialized I2C\n\r");
	
	/* probe for active addresses */
	uint8_t slv_addr[8] = {0}, nslv = 0, dummy;
	for(uint8_t probe_addr=0x40;probe_addr<0x48;probe_addr++)
	{
		uint8_t result = i2c_master_i2c_reg_get(probe_addr, 0, &dummy);
		printf("0x%02X %s\n\r", probe_addr, result ? "no" : "yes");
		if(!result)
			slv_addr[nslv++] = probe_addr;
	}
	sprintf(textbuf, "%d found", nslv);
	gfx_drawstr(0, 8, textbuf);
	
	/* display results */
	printf("Looping...\n");
	uint8_t read_buff[4] = {0};
	uint8_t led_data[3], hsv[3];
	uint8_t enc_accum[8] = {0}, slvcnt = 0;
	hsv[1] = hsv[2] = 255;
	uint8_t item = 0;
	uint8_t types[8] = {0};
	while(1)
	{
		// base location
		int16_t baseloc = 40 + 40 * slvcnt;
		
		sprintf(textbuf, "0x%02X", slv_addr[slvcnt]);
		gfx_drawstr(0, baseloc, textbuf);
		
		// Receive encoder and button
		i2c_master_i2c_reg_get_multi(slv_addr[slvcnt], 3, read_buff, 2);
		
		// handle button edges
		if(read_buff[0] & 0x01)
			gfx_fillcircle(43, baseloc + 3, 3);
		else
		{
			gfx_set_forecolor(GFX_BLACK);
			gfx_fillcircle(43, baseloc + 3, 3);
			gfx_set_forecolor(GFX_WHITE);
		}
		
		// integrate encoder deltas for arc draw
		enc_accum[slvcnt] += (int8_t)read_buff[1];
		gfx_draw_arc_segment(60, baseloc + 20, 12, 18, 0, enc_accum[slvcnt]*100);
		sprintf(textbuf, "%3d", enc_accum[slvcnt]);
		gfx_drawstr(0, baseloc+8, textbuf);
		
		/* convert accum to color */
		hsv[0] = enc_accum[slvcnt];
		ws281x_hsv2rgb(led_data, hsv);
		gfx_set_forecolor(gfx_hsv2rgb(hsv));
		gfx_fillcircle(60, baseloc +  20, 10);
		gfx_set_forecolor(GFX_WHITE);
		
		// Send LED color
		i2c_master_reg_set_multi(slv_addr[slvcnt], 0, led_data, 3);
		
		// Render type 
		sprintf(textbuf, "%s", step_names[types[slvcnt]&3]);
		gfx_set_txtmode(item == slvcnt*2);
		gfx_drawstr(0, baseloc+16, textbuf);
		sprintf(textbuf, "%s", dir_names[(types[slvcnt]&4)>>2]);
		gfx_set_txtmode(item == slvcnt*2+1);
		gfx_drawstr(0, baseloc+24, textbuf);
		gfx_set_txtmode(0);
		
		// update menuing
		if(SysTick_button_fe(BTN_DOWN))
		{
			if(item < nslv*2 - 1)
				item++;
		}
		else if(SysTick_button_fe(BTN_UP))
		{
			if(item > 0)
				item--;
		}
		
		// Update types
		if(SysTick_button_fe(BTN_LEFT))
		{
			if(item & 1)
			{
				types[item/2] ^= 0x04;
			}
			else
			{
				uint8_t temp = types[item/2];
				temp = temp + 1;
				temp = temp > 2 ? 2 : temp;
				types[item/2] = temp;
			}
			i2c_master_reg_set(slv_addr[item/2], 5, types[item/2]);
		}
		else if(SysTick_button_fe(BTN_RIGHT))
		{
			if(item & 1)
			{
				types[item/2] ^= 0x04;
			}
			else
			{
				uint8_t temp = types[item/2];
				temp = temp - 1;
				temp = temp > 2 ? 0 : temp;
				types[item/2] = temp;
			}
			i2c_master_reg_set(slv_addr[item/2], 5, types[item/2]);
		}
		
		// next encoder
		slvcnt++;
		if(slvcnt >= nslv)
			slvcnt = 0;
		
		Delay_Ms(10);
	}
}
