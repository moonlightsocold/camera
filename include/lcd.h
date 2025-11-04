#ifndef __LCD_H
#define __LCD_H

typedef struct{
    int width;
    int height;
    unsigned short* screen_base;
    int screen_size;

}lcd_device;

int lcd_dev_init(lcd_device *dev);
void lcd_display_buffer(lcd_device *lcd_dev, unsigned short* frame_buffer, int frame_width, int frame_height);
void lcd_destroy(lcd_device *dev);

#endif // !LCD_H
