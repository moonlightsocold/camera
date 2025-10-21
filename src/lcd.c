#include <stdio.h>
#include <stdlib.h>
#include <linux/input.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <linux/fb.h>
#include "lcd.h"

#define FB_DEV "/dev/fb0"           //lcd设备节点

static int lcd_width;
static int lcd_height;
static unsigned short *lcd_screen_base = NULL;
static int lcd_screen_size;

static int lcd_fd;
static struct fb_var_screeninfo fb_var;
static struct fb_fix_screeninfo fb_fix;


int lcd_dev_init(void)
{
    if(0 > (lcd_fd = open(FB_DEV, O_RDWR))){
        perror("open fb error");
        return -1;
    }

    ioctl(lcd_fd, FBIOGET_VSCREENINFO, &fb_var);
    ioctl(lcd_fd, FBIOGET_FSCREENINFO, &fb_fix);

    lcd_width = fb_var.xres;
    lcd_height = fb_var.yres;
    lcd_screen_size = fb_fix.line_length * fb_var.yres;
    

    lcd_screen_base = mmap(NULL, lcd_screen_size, PROT_READ | PROT_WRITE, MAP_SHARED, lcd_fd, 0);
    if(MAP_FAILED == (void*)lcd_screen_base){
        perror("mmap error");
        close(lcd_fd);
        return -1;
    }

    memset(lcd_screen_base, 0xFF, lcd_screen_size);

    return 0;
}

void lcd_show_line(unsigned short* start, size_t length, int image_length)
{   
    memcpy(lcd_screen_base, start, length);
    lcd_screen_base += lcd_width;
    start += image_length;
}

void lcd_destroy(void)
{
    free(lcd_screen_base);
}

