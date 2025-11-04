#ifndef __CAMERA_H
#define __CAMERA_H

#include "lcd.h"
#include <linux/fb.h>

typedef struct{
    const char* device;
    int width;
    int height;
    unsigned int pixelformat;
    int fps;
}camera_config;

int camera_dev_init(camera_config *dev);

void camera_printf_formats(const char *device);   //打印摄像头支持的设置
void camera_get_format(void);       //获得目前的摄像头设置

//打开摄像头，开始采集
int camera_stream_on(void);

//关闭摄像头，停止采集
int camera_stream_off(void);

//开始读取数据，转移到buffer上
int camera_read_to_buffer(lcd_device *lcd_dev, unsigned short* buffer, int* buffer_width, int* buffer_height);

//
void camera_buffer_destroy(void);




#endif // !__CAMERA_H
