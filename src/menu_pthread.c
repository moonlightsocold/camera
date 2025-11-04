#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "my_pthread.h"

// 打印状态信息
void print_status(app_context_t g_app) {
    printf("状态: %s | 分辨率: %dx%d | 帧率: %d | 格式: %s", 
           g_app.capture_active ? "采集中" : "已暂停",
           g_app.cam_config.width, g_app.cam_config.height,
           g_app.cam_config.fps,
           (g_app.cam_config.pixelformat == V4L2_PIX_FMT_RGB565) ? "RGB565" : "YUYV");
    fflush(stdout);
}

void* menu_thread_func(void *arg){
    printf("菜单线程启动\n");

    app_context_t *g_app = (app_context_t *)arg;

    
    while(g_app->running){
        sleep(1);
        pthread_mutex_lock(&g_app->mutex);

        if(g_app->show_info){
            printf("\033[2K\r");
            print_status(*g_app);
        }

        pthread_mutex_unlock(&g_app->mutex);
        
    }
    printf("菜单线程结束\n");
    return NULL;
}


