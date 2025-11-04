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
#include "my_pthread.h"

#define FB_DEV "/dev/fb0"           //lcd设备节点

static int lcd_fd;
static struct fb_var_screeninfo fb_var;
static struct fb_fix_screeninfo fb_fix;


int lcd_dev_init(lcd_device *dev)
{
    if(0 > (lcd_fd = open(FB_DEV, O_RDWR))){
        perror("open fb error");
        return -1;
    }

    ioctl(lcd_fd, FBIOGET_VSCREENINFO, &fb_var);
    ioctl(lcd_fd, FBIOGET_FSCREENINFO, &fb_fix);

    dev->width = fb_var.xres;
    dev->height = fb_var.yres;
    dev->screen_size = fb_fix.line_length * fb_var.yres;

    dev->screen_base = mmap(NULL, dev->screen_size, PROT_READ | PROT_WRITE, MAP_SHARED, lcd_fd, 0);
    if(MAP_FAILED == (void*)dev->screen_base){
        perror("mmap error");
        close(lcd_fd);
        return -1;
    }

    memset(dev->screen_base, 0xFF, dev->screen_size);

    return 0;
}

void lcd_display_buffer(lcd_device *lcd_dev, unsigned short* frame_buffer, int frame_width, int frame_height){
    unsigned short* base = lcd_dev->screen_base;
    unsigned short* start = frame_buffer;

    for(int i = 0; i < frame_height; i++){
        memcpy(base, start, frame_width * 2);
        base += lcd_dev->width;
        start += frame_width;
    }
}

void lcd_destroy(lcd_device *dev)
{
    close(lcd_fd);
    munmap(dev->screen_base, dev->screen_size);
}

