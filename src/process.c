#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <getopt.h>
#include <string.h>
#include "my_pthread.h"


void cleanup_resources(app_context_t *g_app){
    printf("清理资源...\n");

    pthread_mutex_destroy(&g_app->mutex);
    pthread_cond_destroy(&g_app->buffer_cond);

    camera_stream_off();
    camera_buffer_destroy();
    lcd_destroy(&g_app->lcd_dev);

    if(g_app->frame_buffer[0]){
        free(g_app->frame_buffer[0]);
    }
    if(g_app->frame_buffer[1]){
        free(g_app->frame_buffer[1]);
    }

    pthread_mutex_unlock(&g_app->mutex);
}

int init_resources(app_context_t *g_app, camera_config *cam_config_init){
    //初始化默认设置
    g_app->cam_config.device = cam_config_init->device;
    g_app->cam_config.width = cam_config_init->width;
    g_app->cam_config.height = cam_config_init->height;
    g_app->cam_config.fps = cam_config_init->fps;
    g_app->cam_config.pixelformat = cam_config_init->pixelformat;

    //初始化lcd
    if(lcd_dev_init(&g_app->lcd_dev) != 0){
        fprintf(stderr, "lcd初始化失败\n");
        return -1;
    }

    //初始化摄像头
    if(camera_dev_init(&g_app->cam_config) != 0){
        fprintf(stderr, "摄像头初始化失败\n");
        lcd_destroy(&g_app->lcd_dev);
        return -1;
    }

    //开始采集
    if(camera_stream_on() != 0){
        fprintf(stderr, "开始采集失败\n");
        camera_buffer_destroy();
        lcd_destroy(&g_app->lcd_dev);
        return -1;
    } 


    g_app->capture_buffer = 1;
    g_app->current_buffer = 0;
    g_app->frame_ready = 0;

    g_app->frame_buffer[0] = (unsigned short*)malloc(g_app->cam_config.width * g_app->cam_config.height * 2);//rgb565
    g_app->frame_buffer[1] = (unsigned short*)malloc(g_app->cam_config.width * g_app->cam_config.height * 2);

    if(!g_app->frame_buffer[0] || !g_app->frame_buffer[1]){
        fprintf(stderr, "申请双缓冲失败\n");
        return -1;
    }
    pthread_cond_init(&g_app->buffer_cond, NULL);

    return 0;
}

void print_help(const char *program_name){
    printf("用法: %s [选项]\n\n", program_name);
    printf("选项:\n");
    printf("  -h, --help            显示此帮助信息\n");
    printf("  -d, --device DEVICE   视频设备路径 (默认: /dev/video1)\n");
    printf("  -w, --width WIDTH     采集宽度 (默认: 1024)\n");
    printf("  -H, --height HEIGHT   采集高度 (默认: 600)\n");
    printf("  -f, --fps FPS         帧率 (默认: 30)\n");
    printf("  -F, --format FORMAT   像素格式 (rgb565, yuyv) (默认: rgb565)\n");
    printf("  -c, --choice          枚举出所有支持的长宽格式和帧率\n");
    printf("\n运行时控制:\n");
    printf("  q    - 退出程序\n");
    printf("  p    - 暂停/继续采集\n");
    printf("  i    - 显示/隐藏状态信息\n");
    printf("  r    - 重新初始化摄像头\n");
    printf("  1/2/3- 设置不同分辨率\n");
    printf("  h    - 显示帮助\n");
}

int parse_arguments(int argc, char *argv[], camera_config *cam_config_init)
{
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"device", required_argument, 0, 'd'},
        {"width", required_argument, 0, 'w'},
        {"height", required_argument, 0, 'H'},
        {"fps", required_argument, 0, 'f'},
        {"format", required_argument, 0, 'F'},
        {"choice", no_argument, 0, 'c'},
        {0, 0, 0, 0},
    };

    int c;
    int option_index;

    while((c = getopt_long(argc, argv, "hd:w:H:f:F:c", long_options, &option_index)) != -1){
        switch(c){
            case 'h':
                print_help(argv[0]);
                exit(EXIT_SUCCESS);

            case 'd':
                cam_config_init->device = optarg;
                break;

            case 'w':
                cam_config_init->width = atoi(optarg);
                break;

            case 'H':
                cam_config_init->height = atoi(optarg);
                break;

            case 'f':
                cam_config_init->fps = atoi(optarg);
                break;

            case 'F':
                if(strcmp(optarg, "rgb565") == 0){
                    cam_config_init->pixelformat = V4L2_PIX_FMT_RGB565;
                }else if(strcmp(optarg, "yuyv") == 0){
                    cam_config_init->pixelformat = V4L2_PIX_FMT_YUYV;
                }
                break;

            case 'c':
                cam_config_init->device = "/dev/video1";
                camera_printf_formats(cam_config_init->device);
                exit(EXIT_SUCCESS);

            case '?':
                return -1;
        }
    }
    return 0;
}

