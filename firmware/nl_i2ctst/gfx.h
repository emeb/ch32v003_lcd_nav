/*
 * gfx.h - single-file header for high-level graphics library
 * 03-12-20 E. Brombaugh
 * 04-30-25 E. Brombaugh - revised for single-file
 */

#ifndef __gfx__
#define __gfx__

#include <string.h>
#include "font_8x8.h"

// Color definitions
#define GFX_BLACK   0x00000000
#define GFX_BLUE    0x000000FF
#define GFX_GREEN   0x0000FF00
#define GFX_CYAN    0x0000FFFF
#define GFX_RED     0x00FF0000
#define GFX_MAGENTA 0x00FF00FF
#define GFX_YELLOW  0x00FFFF00
#define GFX_DGRAY   0x00505050
#define GFX_LGRAY   0x00A0A0A0
#define GFX_PINK    0x00F8A0F8
#define GFX_LORANGE 0x00F8A000
#define GFX_LYELLOW 0x00F8FCA0
#define GFX_LGREEN  0x0000FCA0
#define GFX_LBLUE   0x0000A0F8
#define GFX_LPURPLE 0x00F850F8
#define GFX_WHITE   0x00FFFFFF
#define GFX_CREAM	0x00DAFFFF
#define GFX_LSLATE	0x006D6D48

enum gfx_txtmodes
{
	GFX_TXTNORM,
	GFX_TXTREV = 0x80,
};

typedef uint32_t GFX_COLOR;

/*
 * this structure holds function pointers to the
 * specific LCD driver routines
 */
typedef struct
{
	int16_t xmax, ymax;
	void (*init)(void);
	void (*setRotation)(uint8_t m);
	uint16_t (*Color565)(GFX_COLOR rgb24);
	GFX_COLOR (*ColorRGB)(uint16_t color565);
	void (*fillRect)(int16_t x, int16_t y, int16_t w, int16_t h,
		uint16_t color);
	void (*drawPixel)(int16_t x, int16_t y, uint16_t color);
	void (*bitblt)(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t *buf);
} GFX_DRIVER;

typedef struct
{
	int16_t x;
	int16_t y;
} GFX_POINT;

typedef struct
{
	int16_t x0;
	int16_t y0;
	int16_t x1;
	int16_t y1;
} GFX_RECT;

const GFX_COLOR gfx_colortab[16] =
{
	GFX_BLACK,
	GFX_BLUE,
	GFX_GREEN,
	GFX_CYAN,
	GFX_RED,
	GFX_MAGENTA,
	GFX_YELLOW,
	GFX_DGRAY,
	GFX_LGRAY,
	GFX_PINK,
	GFX_LYELLOW,
	GFX_LGREEN,
	GFX_LBLUE,
	GFX_LPURPLE,
	GFX_WHITE,
};

GFX_DRIVER *gfxdrv;
GFX_COLOR forecolor, backcolor;
uint8_t txtsz, txtmode;
uint16_t gfx_chrbuff[2][64];	// double buffered in case of DMA
uint8_t gfx_chrbuffidx;

/*
 * abs() helper function for line drawing
 */
int16_t gfx_abs(int16_t x)
{
	return (x<0) ? -x : x;
}

/*
 * swap() helper function for line drawing
 */
void gfx_swap(int16_t *z0, int16_t *z1)
{
	int16_t temp = *z0;
	*z0 = *z1;
	*z1 = temp;
}

/*
 * convert 24-bit RGB to 16-bit for display
 */
int16_t gfx_getcolor(GFX_COLOR color)
{
	return gfxdrv->Color565(color);
}

/*
 * set foreground color
 */
void gfx_set_forecolor(GFX_COLOR color)
{
	forecolor = gfxdrv->Color565(color);
}

/*
 * get 24-bit version of foreground
 */
GFX_COLOR gfx_get_forecolor(void)
{
	return gfxdrv->ColorRGB(forecolor);
}

/*
 * set background color
 */
void gfx_set_backcolor(GFX_COLOR color)
{
	backcolor = gfxdrv->Color565(color);
}

/*
 * get 24-bit version of background
 */
GFX_COLOR gfx_get_backcolor(void)
{
	return gfxdrv->ColorRGB(backcolor);
}

/*
 * fill whole screen with background
 */
void gfx_clrscreen(void)
{
	gfxdrv->fillRect(0, 0, gfxdrv->xmax, gfxdrv->ymax, backcolor);
}

/*
 * draw a pixel with foreground
 */
void gfx_setpixel(GFX_POINT pixel)
{
	gfxdrv->drawPixel(pixel.x, pixel.y, forecolor);
}

/*
 * draw a pixel with background
 */
void gfx_clrpixel(GFX_POINT pixel)
{
	gfxdrv->drawPixel(pixel.x, pixel.y, backcolor);
}

/*
 * fill a rectangle with color
 */
void gfx_colorrect(GFX_RECT *rect, GFX_COLOR color)
{
	/* check for inversion */
	if(rect->x0 > rect->x1)
		gfx_swap(&rect->x0, &rect->x1);
	if(rect->y0 > rect->y1)
		gfx_swap(&rect->y0, &rect->y1);
	
	uint16_t rawcolor = gfxdrv->Color565(color);

	gfxdrv->fillRect(rect->x0, rect->y0, rect->x1-rect->x0+1, rect->y1-rect->y0+1,
		rawcolor);
}

/*
 * fill a rectangle with foreground
 */
void gfx_fillrect(GFX_RECT *rect)
{
	gfx_colorrect(rect, forecolor);
}

/*
 * fill a rectangle with background
 */
void gfx_clrrect(GFX_RECT *rect)
{
	gfx_colorrect(rect, backcolor);
}

// 

/*
 * draw a horizontal line
 */
void gfx_drawhline(int16_t y, int16_t x0, int16_t x1)
{
	gfxdrv->fillRect(x0, y, x1-x0+1, 1, forecolor);
}

/*
 * draw a vertical line
 */
void gfx_drawvline(int16_t x, int16_t y0, int16_t y1)
{
	gfxdrv->fillRect(x, y0, 1, y1-y0+1, forecolor);
}

/*
 * draw a rectangle outline
 */
void gfx_drawrect(GFX_RECT *rect)
{
	/* check for inversion */
	if(rect->x0 > rect->x1)
		gfx_swap(&rect->x0, &rect->x1);
	if(rect->y0 > rect->y1)
		gfx_swap(&rect->y0, &rect->y1);

	gfxdrv->fillRect(rect->x0, rect->y0, rect->x1-rect->x0+1, 1, forecolor);
	gfxdrv->fillRect(rect->x0, rect->y1, rect->x1-rect->x0+1, 1, forecolor);
	gfxdrv->fillRect(rect->x0, rect->y0, 1, rect->y1-rect->y0+1, forecolor);
	gfxdrv->fillRect(rect->x1, rect->y0, 1, rect->y1-rect->y0+1, forecolor);
}

/*
 * draw arbitrary line
 */
void gfx_drawline(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
	int16_t steep;
	int16_t deltax, deltay, error, ystep, x, y;

	/* flip sense 45deg to keep error calc in range */
	steep = (gfx_abs(y1 - y0) > gfx_abs(x1 - x0));

	if(steep)
	{
		gfx_swap(&x0, &y0);
		gfx_swap(&x1, &y1);
	}

	/* run low->high */
	if(x0 > x1)
	{
		gfx_swap(&x0, &x1);
		gfx_swap(&y0, &y1);
	}

	/* set up loop initial conditions */
	deltax = x1 - x0;
	deltay = gfx_abs(y1 - y0);
	error = deltax/2;
	y = y0;
	if(y0 < y1)
		ystep = 1;
	else
		ystep = -1;

	/* loop x */
	for(x=x0;x<=x1;x++)
	{
		/* plot point */
		if(steep)
			/* flip point & plot */
			gfxdrv->drawPixel(y, x, forecolor);
		else
			/* just plot */
			gfxdrv->drawPixel(x, y, forecolor);

		/* update error */
		error = error - deltay;

		/* update y */
		if(error < 0)
		{
			y = y + ystep;
			error = error + deltax;
		}
	}
}

/*
 * draw an empty circle
 * note - mode 2 doesn't work well due to redrawing some points
 */
void gfx_drawcircle(int16_t x, int16_t y, int16_t radius)
{
    /* Bresenham algorithm */
    int16_t x_pos = -radius;
    int16_t y_pos = 0;
    int16_t err = 2 - 2 * radius;
    int16_t e2;

    do
    {
        gfxdrv->drawPixel(x - x_pos, y + y_pos, forecolor);
        gfxdrv->drawPixel(x + x_pos, y + y_pos, forecolor);
        gfxdrv->drawPixel(x + x_pos, y - y_pos, forecolor);
        gfxdrv->drawPixel(x - x_pos, y - y_pos, forecolor);
        e2 = err;
        if(e2 <= y_pos)
        {
            err += ++y_pos * 2 + 1;
            if(-x_pos == y_pos && e2 <= x_pos)
            {
                e2 = 0;
            }
        }
        if(e2 > x_pos)
        {
            err += ++x_pos * 2 + 1;
        }
    }
    while(x_pos <= 0);
}

/*
 * compute arc max for given radius
 */
int16_t arc_max(int16_t radius)
{
	static int16_t prev_radius = 0;
	static int16_t prev_max = 0;
	
	if(radius == prev_radius)
		return prev_max;
	
	prev_radius = radius;
	
    int16_t x_pos = -radius;
    int16_t y_pos = 0;
    int16_t err = 2 - 2 * radius;
    int16_t e2;
	int16_t max = 0;
	
    do
    {
		e2 = err;
		max++;
		
        if(e2 <= y_pos)
        {
            err += ++y_pos * 2 + 1;
            if(-x_pos == y_pos && e2 <= x_pos)
            {
                e2 = 0;
            }
        }
        if(e2 > x_pos)
        {
            err += ++x_pos * 2 + 1;
        }
    }
    while(x_pos <= 0);
	
	prev_max = max;
	
	return max;
}

/*
 * parse angles - useer angle range is 0-1023
 */
void arc_angle(int16_t max, int16_t *pcnt, int16_t ang)
{
	uint8_t quad = (ang>>10)&3;
	int16_t scl = (((int32_t)ang & 0x3FF) * (int32_t)max)>>10;
	
	switch(quad)
	{
		case 0:
			pcnt[0] = max-scl;
			pcnt[1] = 0;
			pcnt[2] = max;
			pcnt[3] = 0;
			break;
		
		case 1:
			pcnt[0] = 0;
			pcnt[1] = scl;
			pcnt[2] = max;
			pcnt[3] = 0;
			break;
		
		case 2:
			pcnt[0] = 0;
			pcnt[1] = max;
			pcnt[2] = max-scl;
			pcnt[3] = 0;
			break;
			
		case 3:
			pcnt[0] = 0;
			pcnt[1] = max;
			pcnt[2] = 0;
			pcnt[3] = scl;
			break;
	}
}

/*
 * draw an arc of center, radius, begin/end angles 
 */
void gfx_drawarc(int16_t x, int16_t y, int16_t radius,
	int16_t ang_b, int16_t ang_e)
{
	/* bail early if angles cross */
	if(ang_e <= ang_b)
		return;
	
    /* Bresenham algorithm */
    int16_t x_pos = -radius;
    int16_t y_pos = 0;
    int16_t err = 2 - 2 * radius;
    int16_t e2;
	int16_t cnt=0;
	int16_t pcnt_b[4], pcnt_e[4];
	int16_t max = arc_max(radius);
	arc_angle(max, pcnt_b, ang_b);
	arc_angle(max, pcnt_e, ang_e);
	
    do
    {
        gfxdrv->drawPixel(x + x_pos, y + y_pos, (cnt<pcnt_b[0])&(cnt>=pcnt_e[0]) ? forecolor:backcolor);
        gfxdrv->drawPixel(x + x_pos, y - y_pos, (cnt>=pcnt_b[1])&(cnt<pcnt_e[1]) ? forecolor:backcolor);
        gfxdrv->drawPixel(x - x_pos, y - y_pos, (cnt<pcnt_b[2])&(cnt>=pcnt_e[2]) ? forecolor:backcolor);
        gfxdrv->drawPixel(x - x_pos, y + y_pos, (cnt>=pcnt_b[3])&(cnt<pcnt_e[3]) ? forecolor:backcolor);
		
		e2 = err;
		cnt++;
		\
        if(e2 <= y_pos)
        {
            err += ++y_pos * 2 + 1;
            if(-x_pos == y_pos && e2 <= x_pos)
            {
                e2 = 0;
            }
        }
        if(e2 > x_pos)
        {
            err += ++x_pos * 2 + 1;
        }
    }
    while(x_pos <= 0);
}

/*
 * draw a filled circle
 * note - mode 2 doesn't work well due to redrawing some lines
 */
void gfx_fillcircle(int16_t x, int16_t y, int16_t radius)
{
    /* Bresenham algorithm */
    int16_t x_pos = -radius;
    int16_t y_pos = 0;
    int16_t err = 2 - 2 * radius;
    int16_t e2;

    do
    {
        gfxdrv->drawPixel(x - x_pos, y + y_pos, forecolor);
        gfxdrv->drawPixel(x + x_pos, y + y_pos, forecolor);
        gfxdrv->drawPixel(x + x_pos, y - y_pos, forecolor);
        gfxdrv->drawPixel(x - x_pos, y - y_pos, forecolor);
        gfxdrv->fillRect(x + x_pos, y + y_pos, 2 * (-x_pos) + 1, 1, forecolor);
        gfxdrv->fillRect(x + x_pos, y - y_pos, 2 * (-x_pos) + 1, 1, forecolor);
        e2 = err;
        if(e2 <= y_pos)
        {
            err += ++y_pos * 2 + 1;
            if(-x_pos == y_pos && e2 <= x_pos)
            {
                e2 = 0;
            }
        }
        if(e2 > x_pos)
        {
            err += ++x_pos * 2 + 1;
        }
    }
    while(x_pos <= 0);
}

/*
 * integer sqrt for annulus drawing
 */
int int_sqrt(int x)
{
	uint32_t op = x, res = 0, one = 1;
	
	/* one is largest power of 4 less than input */
	while(one <= op)
		one <<= 2;
	one >>= 2;
	
	/* iterate */
	while(one != 0)
	{
		uint32_t dltasqr = res + one;
		if(op >= dltasqr)
		{
			op -= dltasqr;
			res += one << 1;
		}
		res >>= 1;
		one >>= 2;
	}
	
	return res;
}

/*
 * draw a ring / annulus - swiped from Adam's LLM generated tulip app
 */
void gfx_draw_annulus(int cx, int cy, int r_inner, int r_outer)
{
	if (r_outer <= 0)
		return;

	const int ri2 = r_inner > 0 ? r_inner * r_inner : 0;
	const int ro2 = r_outer * r_outer;

	int y0 = cy - r_outer, y1 = cy + r_outer;

	if (y0 < 0) y0 = 0;
	if (y1 >= gfxdrv->ymax) y1 = gfxdrv->ymax - 1;

	for (int y = y0; y <= y1; y++) {
		int dy  = y - cy;
		int dy2 = dy * dy;
		int outer_dx, inner_dx;

		if (dy2 > ro2)
			continue;

		outer_dx = int_sqrt(ro2 - dy2);
		inner_dx = (dy2 < ri2) ? int_sqrt(ri2 - dy2) : -1;

		if (inner_dx < 0) {
			gfxdrv->fillRect(cx - outer_dx, y, 2 * outer_dx + 1, 1, forecolor);
		} else {
			/* Two spans, one either side of the hole. */
			gfxdrv->fillRect(cx - outer_dx, y, outer_dx - inner_dx, 1, forecolor);
			gfxdrv->fillRect(cx + inner_dx + 1, y, outer_dx - inner_dx, 1, forecolor);
		}
	}
}

/*
 * integer atan2 for arc segment drawing
 * output scaled to fit into int16_t with INT_2PI = 0x648 = 25736 as full circle
 */
#define half_pi 0x6487ED51
#define INT_2PI (half_pi>>16)
#define CORDIC_NTAB 12
int cordic_ctab [] = {0x3243F6A8, 0x1DAC6705, 0x0FADBAFC, 0x07F56EA6,
						0x03FEAB76, 0x01FFD55B, 0x00FFFAAA, 0x007FFF55,
						0x003FFFEA, 0x001FFFFD, 0x000FFFFF, 0x0007FFFF};
int int_atan2(int y, int x)
{
	/* detect which quadrant - 0,3 need no correction */
	int quad = 0;
	if((x < 0))
	{
		x = -x;
		if(y<0)
			quad = 2;
		else
			quad = 1;
	}

	/* CORDIC iteration driving y towards zero, accumulating angle */
	int k, d, tx, ty, tz;
	int z=0, n=CORDIC_NTAB;
	for (k=0; k<n; ++k)
	{
		d = y<=0 ? 0 : -1;
		tx = x - (((y>>k) ^ d) - d);
		ty = y + (((x>>k) ^ d) - d);
		tz = z - ((cordic_ctab[k] ^ d) - d);
		x = tx; y = ty; z = tz;
	}
	
	/* scale angle down so half-pi = pi */
	z>>=1;
	
	/* apply correction for quadrants 1,2 */
	if(quad == 1)
		z = half_pi - z;
	else if(quad == 2)
		z = -half_pi - z;
	
	/* scale angle so full circle fits into 16-bits */
	return z>>17;
}

/*
 * draw an arc segment of annulus - swiped from Adam's LLM generated tulip app
 * user angle range is -INT_2PI/2 to INT_2PI/2
 */
#if 0
/* original pixel-by-pixel */
void gfx_draw_arc_segment(int cx, int cy, int r_inner, int r_outer,
                         int a0, int a1)
{
	if (r_outer <= 0)
		return;

	const int ri2 = r_inner > 0 ? r_inner * r_inner : 0;
	const int ro2 = r_outer * r_outer;

	/* Normalise the sweep to [0, 2pi) so a1 < a0 wraps rather than drawing
	* nothing -- arc scripts routinely draw across the top of the ring. */
	int sweep = a1 - a0;

	while (sweep < 0)
		sweep += INT_2PI;
	
	while (sweep > INT_2PI)
		sweep -= INT_2PI;

	/* compute y outer extent */
	int y0 = cy - r_outer, y1 = cy + r_outer;

	if (y0 < 0) y0 = 0;
	if (y1 >= gfxdrv->ymax) y1 = gfxdrv->ymax - 1;

	/* sweep y top to bottom */
	for (int y = y0; y <= y1; y++) {
		int dy = y - cy;
		int dy2 = dy * dy;
		int outer_dx, inner_dx;

		if (dy2 > ro2)
			continue;

		/* compute x outer & inner extents */
		outer_dx = int_sqrt(ro2 - dy2);
		inner_dx = (dy2 < ri2) ? int_sqrt(ri2 - dy2) : -1;

		/* sweep x skipping area outside outer radius */
		for (int x = cx - outer_dx; x <= cx + outer_dx; x++) {
			int dx, rel;
			
			/* clip to world */
			if (x < 0 || x >= gfxdrv->xmax)
				continue;
			
			/* also skip area inside inner radius  */
			if ((inner_dx > 0) && (x == cx - inner_dx))
			{
				x = cx + inner_dx;
				continue;
			}
			
			dx = x - cx;

			/* int arctan2() with scale up x256 for guard bits */
			/* flipped x/y so -pi/pi boundary at bottom */
			rel = int_atan2(dx << 8, -dy << 8) - a0;
			while (rel < 0)
				rel += INT_2PI;

			/* color pixel according to arc start / end */
			if (rel <= sweep)
				gfxdrv->drawPixel(x, y, forecolor);
			else
				gfxdrv->drawPixel(x, y, backcolor);
		}
	}
}
#else
/* line at a time - runs about 2x faster! */
uint16_t gfx_arcbuf[128];
void gfx_draw_arc_segment(int cx, int cy, int r_inner, int r_outer,
                         int a0, int a1)
{
	int16_t blt_x, blt_w;
	
	if (r_outer <= 0)
		return;

	const int ri2 = r_inner > 0 ? r_inner * r_inner : 0;
	const int ro2 = r_outer * r_outer;

	/* Normalise the sweep to [0, 2pi) so a1 < a0 wraps rather than drawing
	* nothing -- arc scripts routinely draw across the top of the ring. */
	int sweep = a1 - a0;
	while (sweep < 0)
		sweep += INT_2PI;
	while (sweep > INT_2PI)
		sweep -= INT_2PI;

	/* compute y outer extent */
	int y0 = cy - r_outer, y1 = cy + r_outer;

	if (y0 < 0) y0 = 0;
	if (y1 >= gfxdrv->ymax) y1 = gfxdrv->ymax - 1;

	/* sweep y top to bottom */
	for (int y = y0; y <= y1; y++) {
		int dy = y - cy;
		int dy2 = dy * dy;
		int outer_dx, inner_dx;

		if (dy2 > ro2)
			continue;

		/* compute x outer & inner extents */
		outer_dx = int_sqrt(ro2 - dy2);
		inner_dx = (dy2 < ri2) ? int_sqrt(ri2 - dy2) : -1;

		/* sweep x skipping area outside outer radius */
		blt_x = cx - outer_dx;
		blt_w = 0;
		for (int x = cx - outer_dx; x <= cx + outer_dx; x++) {
			int dx, rel;
			
			/* clip to world (NEEDS WORK FOR BUFFERING) */
			if (x < 0 || x >= gfxdrv->xmax)
				continue;
			
			/* also skip area inside inner radius  */
			if ((inner_dx > 0) && (x == cx - inner_dx))
			{
				/* flush the line buffer */
				gfxdrv->bitblt(blt_x, y, blt_w, 1, gfx_arcbuf);
				
				/* skip to other side */
				x = cx + inner_dx;
				
				/* reset tracking */
				blt_x = x;
				blt_w = 0;
				continue;
			}
			
			dx = x - cx;

			/* int arctan2() with scale up x256 for guard bits */
			/* flipped x/y so -pi/pi boundary at bottom */
			rel = int_atan2(dx << 8, dy << 8);
			rel = rel - a0;
			while (rel < 0)
				rel += INT_2PI;

			/* color pixel according to arc start / end */
			if (rel <= sweep)
				gfx_arcbuf[blt_w] = forecolor;
			else
				gfx_arcbuf[blt_w] = backcolor;
			blt_w++;
			
			/* flush at end of loop too */
			if(x == cx + outer_dx)
				gfxdrv->bitblt(blt_x, y, blt_w, 1, gfx_arcbuf);
		}
	}
}
#endif

/*
 * set size of text
 */
void gfx_set_txtscale(uint8_t scale)
{
	txtsz = scale;
}

/*
 * set text mode
 */
void gfx_set_txtmode(uint8_t mode)
{
	txtmode = mode;
}

/*
 * Draw character direct to the display at 1x scale
 */
void gfx_drawchar_1x(int16_t x, int16_t y, uint8_t chr)
{
    int16_t xt, yt;
	uint16_t i, j;
	uint8_t d;
	uint16_t *gptr = gfx_chrbuff[gfx_chrbuffidx];

    yt = y;

	/* convert font bitmap to colored glyph */
	for(i=0;i<8;i++)
	{
		d = fontdata[(chr<<3)+i];
        xt = x;
		for(j=0;j<8;j++)
		{
			/* clip top & left */
			if((xt >= 0) && (yt >= 0))
			{
				// set pixel
				if(txtmode)
					*gptr++ = (d&0x80) ? backcolor : forecolor;
				else
					*gptr++ = (d&0x80) ? forecolor : backcolor;
			}
			
			/* next font bit */
			d <<= 1;

            /* update x counter and clip x to right */
            xt++;
            if(xt>(gfxdrv->xmax-1))
                break;
		}

        /* update y counter and clip y to bottom */
        yt++;
        if(yt>(gfxdrv->ymax-1))
            break;
	}

    /* compute actual dimensions */
    xt -= x;
    yt -= y;
	
	/* clip to left & adjust width */
	if(x<0)
	{
		xt += x;
		x = 0;
	}
	
	/* clip to top & adjust height */
	if(y<0)
	{
		yt += y;
		y = 0;
	}
	
    /* render to LCD */
	gfxdrv->bitblt(x, y, xt, yt, gfx_chrbuff[gfx_chrbuffidx]);
	gfx_chrbuffidx ^= 1;
}

/*
 * Draw character direct to the display at higher scales
 */
void gfx_drawchar_xx(int16_t x, int16_t y, uint8_t chr)
{
    int16_t xt, yt;
	uint16_t i, j;
	uint8_t d;

    yt = y;

	/* convert font bitmap to colored glyph */
	for(i=0;i<8;i++)
	{
		d = fontdata[(chr<<3)+i];
        xt = x;
		for(j=0;j<8;j++)
		{
			if(txtmode)
				gfxdrv->fillRect(xt, yt, txtsz, txtsz, (d&0x80) ? backcolor : forecolor);
			else
				gfxdrv->fillRect(xt, yt, txtsz, txtsz, (d&0x80) ? forecolor : backcolor);

			// next bit
			d <<= 1;

            /* update x counter and clip x */
            xt+=txtsz;
            if(xt>(gfxdrv->xmax-1))
                break;
		}

        /* update y counter and clip y */
        yt+=txtsz;
        if(yt>(gfxdrv->ymax-1))
            break;
	}
}

/*
 * Draw character direct to the display at 1x scale
 */
void gfx_drawchar(int16_t x, int16_t y, uint8_t chr)
{
	if(txtsz == 1)
		gfx_drawchar_1x(x, y, chr);
	else
		gfx_drawchar_xx(x, y, chr);
}

/*
 * draw a string to the display
 */
void gfx_drawstr(int16_t x, int16_t y, char *str)
{
	uint8_t c;

	/* loop over string */
	while((c=*str++))
	{
		gfx_drawchar(x, y, c);
		x+=8*txtsz;
	}
}

/*
 * draw a string centered on the x coordinate
 */
void gfx_drawstrctr(int16_t x, int16_t y, char *str)
{
	int16_t width;

	width = strlen(str)*8*txtsz;
	x = x - width/2;
	gfx_drawstr(x, y, str);
}

/*
 * draw a string to the display in a rect - clear rect but no clipping
 */
void gfx_drawstrrect(GFX_RECT *rect, char *str)
{
	uint8_t c;
	int16_t x = rect->x0, y = rect->y0;
	
	/* loop over string */
	while((c=*str++))
	{
		gfx_drawchar(x, y, c);
		x+=8*txtsz;
	}
	
	/* clear to end of rect in x */
	if(x < rect->x1)
	{
		GFX_RECT clrrect;
		memcpy(&clrrect, rect, sizeof(GFX_RECT));
		clrrect.x0 = x;
		gfx_clrrect(&clrrect);
	}
	
	/* clear to end of rect in y */
	if(y+8 < rect->y1)
	{
		GFX_RECT clrrect;
		memcpy(&clrrect, rect, sizeof(GFX_RECT));
		clrrect.y0 = y+8;
		clrrect.x1 = x-1;
		gfx_clrrect(&clrrect);
	}
}

/*
 * block transfer
 */
void gfx_bitblt(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t *buf)
{
	gfxdrv->bitblt(x, y, w, h, buf);
}

/*
 * Convert HSV triple to RGB triple
 * use algorithm from
 * http://en.wikipedia.org/wiki/HSL_and_HSV#Converting_to_RGB
 */
GFX_COLOR gfx_hsv2rgb(uint8_t hsv[])
{
	uint16_t C;
	int16_t Hprime, Cscl;
	uint8_t hs, X, m;
	uint8_t rgb[3] = {0,0,0};

	/* calcs are easy if v = 0 */
	if(hsv[2] == 0)
		return 0;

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

	/* pack the color */
	return (rgb[0]<<16) | (rgb[1]<<8) | rgb[2];
}

/*
 * initialize display
 */
void gfx_init(GFX_DRIVER *drvr)
{
	gfxdrv = drvr;

	gfxdrv->init();
	gfxdrv->setRotation(2);	// for portrait orientation w/ joy on bottom
	gfx_swap(&gfxdrv->xmax, &gfxdrv->ymax);	// swap for portrait orientation
	forecolor = gfxdrv->Color565(GFX_WHITE);
	backcolor = gfxdrv->Color565(GFX_BLACK);
	txtsz = 1;
	txtmode = GFX_TXTNORM;
	gfx_chrbuffidx = 0;
	gfx_clrscreen();
}
#endif