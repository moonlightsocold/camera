#ifndef __LCD_H
#define __LCD_H

int lcd_dev_init(void);
void lcd_show_line(unsigned short* start, size_t length, int image_length);
void lcd_destroy(void);

#endif // !LCD_H
