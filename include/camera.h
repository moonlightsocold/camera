#ifndef __CAMERA_H
#define __CAMERA_H

int camera_dev_init(char* path);
void camera_enum_formats(void);   //枚举所有像素格式然后存储到结构体中
void camera_printf_formats(void);

#endif // !__CAMERA_H
