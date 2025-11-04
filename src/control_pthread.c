#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <linux/input.h>
#include <fcntl.h>
#include "my_pthread.h"


void handle_input_event(app_context_t *g_app, int code){
    switch(code){
        case KEY_ESC:
            printf("退出程序\n");
            g_app->running = 0;
            break;
        case KEY_SPACE:
            g_app->capture_active = !g_app->capture_active;
            printf("\n采集 %s\n", g_app->capture_active ? "继续" : "暂停");
            break;
        case KEY_1:
            g_app->cam_config.width = 640;
            g_app->cam_config.height = 480;
            g_app->need_reinit = 1;
            printf("\n设置分辨率: 640x480\n");
            break;
        case KEY_2:
            g_app->cam_config.width = 800;
            g_app->cam_config.height = 480;
            g_app->need_reinit = 1;
            printf("\n设置分辨率: 800x480\n");
            break;
        case KEY_3:
            g_app->cam_config.width = 1024;
            g_app->cam_config.height = 600;
            g_app->need_reinit = 1;
            printf("\n设置分辨率: 1024x600\n");
            break;
        default:
            break; 
    }
}

//处理标准输入事件
void handle_keyboard_input(app_context_t *g_app, char key){
    pthread_mutex_lock(&g_app->mutex);
    switch(key){
        case 'q':
        case 'Q':
            printf("退出程序\n");
            g_app->running = 0;
            break;

        case 'h':
        case 'H':
            printf("\n=== 帮助信息 ===\n");
            printf("q - 退出程序\n");
            printf("p - 暂停/继续采集\n");
            printf("i - 显示/隐藏状态信息\n");
            printf("r - 重新初始化摄像头\n");
            printf("1 - 设置分辨率 640x480\n");
            printf("2 - 设置分辨率 800x480\n");
            printf("3 - 设置分辨率 1024x600\n");
            printf("================\n");
            break;

        case 'p':
        case 'P':
            g_app->capture_active = !g_app->capture_active;
            printf("\n采集 %s\n", g_app->capture_active ? "继续" : "暂停");
            break;

        case 'i':
        case 'I':
            g_app->show_info = !g_app->show_info;
            printf("\n状态信息显示 %s\n", g_app->show_info ? "开启" : "关闭");
            break;
    
        case 'r':
        case 'R':
            g_app->need_reinit = 1;
            printf("\n标记重新初始化\n");
            break;
        
        case '1':
            g_app->cam_config.width = 640;
            g_app->cam_config.height = 480;
            g_app->need_reinit = 1;
            printf("\n设置分辨率: 640x480\n");
            break;

        case '2':
            g_app->cam_config.width = 800;
            g_app->cam_config.height = 480;
            g_app->need_reinit = 1;
            printf("\n设置分辨率: 800x480\n");
            break;

        case '3':
            g_app->cam_config.width = 1024;
            g_app->cam_config.height = 600;
            g_app->need_reinit = 1;
            printf("\n设置分辨率: 1024x600\n");
            break;

        default:
            break;    
    }

    pthread_mutex_unlock(&g_app->mutex);
}


void* control_thread_func(void *arg){
    printf("控制线程启动\n");

    app_context_t *g_app = (app_context_t *)arg;

    struct input_event in_ev;
    int fd = -1;
    char keyboard_input = -1;

    const char* input_devices[] = {
        "/dev/input/event3",
        NULL,
    };

    for(int i = 0; input_devices[i] != NULL; i++){
        fd = open(input_devices[i], O_RDONLY);
        if(0 <= fd){
            printf("打开输入设备：%s\n", input_devices[i]);
            break;
        }
    }

    if(0 > fd){
        printf("未找到输入设备\n");
        fd = STDIN_FILENO;
    }

    while(g_app->running){
        if(fd == STDIN_FILENO){
            //标准输入处理
            if(read(fd, &keyboard_input, 1) > 0){
                handle_keyboard_input(g_app, keyboard_input);
            }
        }else{
            //输入设备处理
            if(read(fd, &in_ev, sizeof(in_ev)) == sizeof(in_ev)){
                if(in_ev.type == EV_KEY && in_ev.value == 1){
                    handle_input_event(g_app, in_ev.code);
                }
            }else{
                printf("读取失败\n");
            }
        }

    }
    printf("控制线程结束\n");
    return NULL;
}
