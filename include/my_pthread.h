#ifndef __MY_PTHREAD_H
#define __MY_PTHREAD_H

#include <pthread.h>
#include <linux/videodev2.h>
#include "camera.h"
#include "lcd.h"

typedef struct{
    pthread_t video_pthread;
    pthread_t menu_pthread;
    pthread_t control_pthread;
    pthread_t display_pthread;
    volatile int running;
    pthread_mutex_t mutex;

    lcd_device lcd_dev;
    camera_config cam_config;

    //状态标志
    int capture_active;
    int need_reinit;
    int show_info;

    //双缓冲
    unsigned short* frame_buffer[2];
    int frame_width;
    int frame_height;
    int current_buffer;
    int capture_buffer;
    pthread_cond_t buffer_cond;
    int frame_ready;
}app_context_t;

//线程start函数
void* video_thread_func(void *arg);
void* control_thread_func(void *arg);
void* menu_thread_func(void *arg);
void* display_thread_func(void* arg);

//process各项处理函数
int parse_arguments(int argc, char *argv[], camera_config *cam_config_init);
int init_resources(app_context_t *g_app, camera_config *cam_config_init);
void cleanup_resources(app_context_t *g_app);


#endif // !__MY_PTHREAD_H


