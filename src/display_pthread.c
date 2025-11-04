#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include "my_pthread.h"

void* display_thread_func(void* arg){
    printf("显示线程启动\n");

    app_context_t *g_app = (app_context_t *)arg;

    while(g_app->running){
        pthread_mutex_lock(&g_app->mutex);

        while(!g_app->frame_ready && g_app->running){
            pthread_cond_wait(&g_app->buffer_cond, &g_app->mutex);
        }

        //帧已经准备好，显示完后完成标志位复位操作
        if(g_app->frame_ready){
            lcd_display_buffer(&g_app->lcd_dev, g_app->frame_buffer[g_app->current_buffer], 
                                g_app->frame_width, g_app->frame_height);                    
            g_app->frame_ready = 0;
        }
        
        pthread_mutex_unlock(&g_app->mutex);
    }

    printf("显示线程结束\n");
    return NULL;
}
