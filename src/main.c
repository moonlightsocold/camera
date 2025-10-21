#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <string.h>
#include <errno.h>
#include <linux/videodev2.h>
#include <sys/mman.h>
#include <linux/fb.h>
#include "lcd.h"
#include "camera.h"


int main(int argc, char *argv[])
{

    camera_dev_init("/dev/video1");
    camera_printf_formats();
    
    exit(EXIT_SUCCESS);
}