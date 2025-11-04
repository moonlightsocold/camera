#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <pthread.h>
#include <signal.h>
#include <string.h>
#include <getopt.h>
#include <errno.h>
#include <sys/mman.h>
#include "my_pthread.h"

camera_config cam_config_init = {
    .device = "/dev/video1",
    .width = 1024,
    .height = 600,
    .fps = 30,
    .pixelformat = V4L2_PIX_FMT_RGB565,
};

static app_context_t g_app = {0};

void signal_handler(int sig)
{
    printf("\n收到信号 %d, 正在退出...\n", sig);
    g_app.running = 0;
}


int main(int argc, char *argv[])
{
    printf("=== i.MX6ULL 多线程视频采集系统 ===\n\n");
    
    //初始化互斥锁
    if(pthread_mutex_init(&g_app.mutex, NULL) != 0){
        fprintf(stderr, "互斥锁初始化失败\n");
        return EXIT_FAILURE;
    }

    //设置信号处理函数
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    //解析命令行参数
    if(parse_arguments(argc, argv, &cam_config_init) != 0){
        pthread_mutex_destroy(&g_app.mutex);
        pthread_cond_destroy(&g_app.buffer_cond);
        exit(EXIT_FAILURE);
    }

    //初始化资源
    if(init_resources(&g_app, &cam_config_init) != 0){
        pthread_mutex_destroy(&g_app.mutex);
        pthread_cond_destroy(&g_app.buffer_cond);
        printf("初始化资源失败\n");
        exit(EXIT_FAILURE);
    }
    
    g_app.running = 1;
    g_app.capture_active = 1;
    g_app.show_info = 1;

    printf("启动线程...\n");

    //创建显示线程
    if(pthread_create(&g_app.display_pthread, NULL, display_thread_func, (void*)&g_app) != 0){
        fprintf(stderr, "显示线程创建失败\n");
        cleanup_resources(&g_app);
        return EXIT_FAILURE;
    }

    //创建视频采集线程
    if(pthread_create(&g_app.video_pthread, NULL, video_thread_func, (void*)&g_app) != 0){
        fprintf(stderr, "视频线程创建失败\n");
        g_app.running = 0;
        pthread_join(g_app.display_pthread, NULL);
        cleanup_resources(&g_app);
        return EXIT_FAILURE;
    }

    //创建控制线程
    if(pthread_create(&g_app.control_pthread, NULL, control_thread_func, (void*)&g_app) != 0){
        fprintf(stderr, "控制线程创建失败\n");
        g_app.running = 0;
        pthread_join(g_app.video_pthread, NULL);
        pthread_join(g_app.display_pthread, NULL);
        cleanup_resources(&g_app);
        return EXIT_FAILURE;
    }    

    //创建菜单线程
    if(pthread_create(&g_app.menu_pthread, NULL, menu_thread_func, (void*)&g_app) != 0){
        fprintf(stderr, "菜单线程创建失败\n");
    }

    printf("系统启动完成，按‘q’退出， ‘h’显示帮助\n");

    pthread_join(g_app.control_pthread, NULL);
    pthread_join(g_app.menu_pthread, NULL);
    pthread_join(g_app.video_pthread, NULL);
    pthread_join(g_app.display_pthread, NULL);

    cleanup_resources(&g_app);

    printf("程序正常退出\n");
    exit(EXIT_SUCCESS);
}
