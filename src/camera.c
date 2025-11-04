#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/mman.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include "my_pthread.h"

#define FRAMEBUFFER_COUNT 3     //帧缓冲数量

//摄像头像素格式以及描述信息
typedef struct{
    unsigned char description[32];
    unsigned int pixelformat;
}camera_format;

//描述一个帧缓冲信息
typedef struct{
    unsigned short *start;  //帧缓冲起始地址
    unsigned long length;   //帧缓冲长度
}camera_buf_info;

static int camera_fd;   //摄像头文件描述符
static camera_format cam_fmts[10];
static camera_buf_info cam_buf_infos[FRAMEBUFFER_COUNT];

static int frm_width, frm_height;   //视频帧的宽度与高度

int camera_set_format(int width, int height, unsigned int pixelformat, unsigned char fps)//设置宽度高度，像素格式，帧率
{
    struct v4l2_format fmt;
    struct v4l2_streamparm strparm;

    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = width;
    fmt.fmt.pix.height = height;
    fmt.fmt.pix.pixelformat = pixelformat;

    strparm.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    strparm.parm.capture.timeperframe.denominator = fps;
    strparm.parm.capture.timeperframe.numerator = 1;

    if(0 > ioctl(camera_fd, VIDIOC_S_FMT, &fmt)){
        perror("ioctl VIDIOC_S_FMT error");
        close(camera_fd);
        return -1;
    }

    //判断是否设置成功, 若未成功则代表设备不支持RGB565
    if(V4L2_PIX_FMT_RGB565 != fmt.fmt.pix.pixelformat){
        fprintf(stderr, "Error:the device does not support RGB565 format\n");
        close(camera_fd);
        return -1;
    }

    frm_height = fmt.fmt.pix.height;
    frm_width = fmt.fmt.pix.width;
    printf("视频帧大小<%d*%d>\n", frm_width, frm_height);

    strparm.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    ioctl(camera_fd, VIDIOC_G_PARM, &strparm);

    if(V4L2_CAP_TIMEPERFRAME & strparm.parm.capture.capability){
        strparm.parm.capture.timeperframe.denominator = fps;
        strparm.parm.capture.timeperframe.numerator = 1;
        if(0 > ioctl(camera_fd, VIDIOC_S_PARM, &strparm)){
            perror("ioctl VIDIOC_S_PRAM error");
            close(camera_fd);
            return -1;
        }
    }

    printf("设置成功\n");
    camera_get_format();

    return 0;
}

int camera_buffer_init(void)
{
    struct v4l2_requestbuffers reqbuf;
    struct v4l2_buffer buf;

    reqbuf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    reqbuf.count = FRAMEBUFFER_COUNT;
    reqbuf.memory = V4L2_MEMORY_MMAP;

    //申请帧缓冲
    if(0 > ioctl(camera_fd, VIDIOC_REQBUFS, &reqbuf)){
        perror("ioctl VIDIOC_REQBUFS error");
        close(camera_fd);
        return -1;
    }

    //内存映射
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    for(buf.index = 0; buf.index < FRAMEBUFFER_COUNT; buf.index++){
        ioctl(camera_fd, VIDIOC_QUERYBUF, &buf);
        cam_buf_infos[buf.index].length = buf.length;
        cam_buf_infos[buf.index].start = mmap(NULL, buf.length, PROT_READ|PROT_WRITE, MAP_SHARED, camera_fd, buf.m.offset);
        if(MAP_FAILED == (void *)cam_buf_infos[buf.index].start){
            perror("mmap error");
            close(camera_fd);
            return -1;
        }
    }

    //入队
    for(buf.index = 0; buf.index < FRAMEBUFFER_COUNT; buf.index++){
        if(ioctl(camera_fd, VIDIOC_QBUF, &buf)){
            perror("ioctl VIDIOC_QBUF error");
            close(camera_fd);
            return -1;
        }
    }
    
    return 0;
}

int camera_dev_init(camera_config *dev)
{  
    struct v4l2_capability cap;

    //打开摄像头
    if(0 > (camera_fd = open(dev->device, O_RDWR))){
        perror("open camera error");
        return -1;
    }

    if(0 > ioctl(camera_fd, VIDIOC_QUERYCAP, &cap)){
        perror("ioctl QUERYCAP error");
        close(camera_fd);
        return -1;
    }

    //判断是否为视频捕获设备
    if(!(V4L2_CAP_VIDEO_CAPTURE & cap.capabilities)){
        fprintf(stderr, "it's not a capture device\n");
        close(camera_fd);
        return -1;
    }

    //设置摄像头格式
    camera_set_format(dev->width, dev->height, dev->pixelformat, dev->fps);

    //完成帧缓冲初始化，入队等等操作
    camera_buffer_init();

    return 0;
}


void camera_printf_formats(const char *device)
{   
    struct v4l2_frmsizeenum frmsize;
    struct v4l2_frmivalenum frmival;
    struct v4l2_fmtdesc fmtdesc;

    int fd;
    //打开摄像头
    fd = open(device, O_RDWR);

    fmtdesc.index = 0;
    fmtdesc.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    while(0 == ioctl(fd, VIDIOC_ENUM_FMT, &fmtdesc)){
        //cam_fmts[fmtdesc.index].description = fmtdesc.description; description是数组名，是数组指针。
        cam_fmts[fmtdesc.index].pixelformat = fmtdesc.pixelformat;
        strcpy(cam_fmts[fmtdesc.index].description, fmtdesc.description);
        fmtdesc.index++;
    }

    frmsize.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    frmival.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    for(int i = 0; cam_fmts[i].pixelformat; i++){
        printf("format: <0x%x>, description: %s\n", cam_fmts[i].pixelformat, cam_fmts[i].description);
        frmsize.pixel_format = cam_fmts[i].pixelformat;
        frmival.pixel_format = cam_fmts[i].pixelformat;
        frmsize.index = 0;
        while(0 == ioctl(fd, VIDIOC_ENUM_FRAMESIZES, &frmsize)){
            printf("size:<%d*%d>\t", frmsize.discrete.width, frmsize.discrete.height);
            frmsize.index++;


            frmival.width = frmsize.discrete.width;
            frmival.height = frmsize.discrete.height;
            frmival.index = 0;
            while(0 == ioctl(fd, VIDIOC_ENUM_FRAMEINTERVALS, &frmival)){
                printf("<%.2ffps>\t", (double)(frmival.discrete.denominator / frmival.discrete.numerator));
                frmival.index++;
            }
            printf("\n");
        }
        printf("\n");

    } 

    close(fd);
}

void camera_get_format(void)
{
    struct v4l2_format fmt;
    struct v4l2_streamparm strparm;

    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    strparm.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    ioctl(camera_fd, VIDIOC_G_FMT, &fmt);
    ioctl(camera_fd, VIDIOC_G_PARM, &strparm);

    frm_width = fmt.fmt.pix.width;
    frm_height = fmt.fmt.pix.height;

    printf("size: <%d*%d>\t",
            fmt.fmt.pix.width, fmt.fmt.pix.height);

    printf("<%.2ffps>\n", (double)(strparm.parm.capture.timeperframe.denominator / strparm.parm.capture.timeperframe.numerator));

}


int camera_stream_on(void)
{
    //打开摄像头 开始采集数据
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if(0 > ioctl(camera_fd, VIDIOC_STREAMON, &type)){
        perror("ioctl VIDIOC_STREAMON error");
        close(camera_fd);
        return -1;
    }

    return 0;
}

int camera_read_to_buffer(lcd_device *lcd_dev, unsigned short* buffer, int* buffer_width, int* buffer_height)
{
    struct v4l2_buffer buf;
    int min_w;
    int min_h;
    static int index = 0;
    unsigned short* base;
    unsigned short* start;
    int j = 0;


    if(lcd_dev->width > frm_width){
        min_w = frm_width;
    }else{
        min_w = lcd_dev->width;
    }

    if(lcd_dev->height > frm_height){
        min_h = frm_height;
    }else{
        min_h = lcd_dev->height;
    }
    
    *buffer_width = min_w;
    *buffer_height = min_h;

    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;

    buf.index = index;
    if(0 > ioctl(camera_fd, VIDIOC_DQBUF, &buf)){
        perror("ioctl VIDIOC_DQBUF error");
        close(camera_fd);
        return -1;
    }

    for(j = 0, base = buffer, start = cam_buf_infos[buf.index].start; j < min_h; j++){
        memcpy(base, start, min_w * 2);
        base += min_w;
        start += frm_width;
    }

    if(0 > ioctl(camera_fd, VIDIOC_QBUF, &buf)){
        perror("ioctl VIDIOC_QBUF error");
        close(camera_fd);
        return -1;
    }

    index++;
    if(index > FRAMEBUFFER_COUNT){
        index = 0;
    }
    
    return 0;
}

int camera_stream_off(void)
{
    //关闭摄像头 
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if(0 > ioctl(camera_fd, VIDIOC_STREAMOFF, &type)){
        perror("ioctl VIDIOC_STREAMOFF error");
        close(camera_fd);
        return -1;
    }

    return 0;
}

void camera_buffer_destroy(void)
{   
    close(camera_fd);
    for(int j = 0; j < FRAMEBUFFER_COUNT; j++){
        munmap(cam_buf_infos[j].start, cam_buf_infos[j].length);
    }
}
