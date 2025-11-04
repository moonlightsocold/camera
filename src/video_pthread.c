#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "my_pthread.h"

void* video_thread_func(void *arg){
    printf("视频采集线程启动\n");

    app_context_t *g_app = (app_context_t *)arg;

    while(g_app->running){   
        pthread_mutex_lock(&g_app->mutex);
        

        if(g_app->capture_active){
            //检查是否需要重新初始化
            if(g_app->need_reinit){
                printf("重新初始化摄像头...\n");

                camera_stream_off();
                camera_buffer_destroy();

                if(camera_dev_init(&g_app->cam_config) == 0){
                    camera_stream_on();
                    g_app->need_reinit = 0;
                    printf("摄像头重新初始化完成\n");
                }else{
                    fprintf(stderr, "摄像头重新初始化失败\n");
                    g_app->capture_active = 0;
                }
                
            }
            if(g_app->capture_active){
                if(camera_read_to_buffer(&g_app->lcd_dev, g_app->frame_buffer[g_app->capture_buffer],
                                            &g_app->frame_width, &g_app->frame_height) == 0){
                    int temp;
                    temp = g_app->capture_buffer;
                    g_app->capture_buffer = g_app->current_buffer;
                    g_app->current_buffer = temp;
                    g_app->frame_ready = 1;    

                    pthread_cond_signal(&g_app->buffer_cond);
                }
            }
        }else { 
            pthread_mutex_unlock(&g_app->mutex);
            continue;
        }

        pthread_mutex_unlock(&g_app->mutex);
    }

    printf("视频采集线程结束\n");
    return NULL;
}