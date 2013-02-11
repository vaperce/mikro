#ifndef LOGGER_H_
# define LOGGER_H_

# define VGA_MEM 0xb8000
# define DEFAULT_ATTR 0x07
# define BLUE_ATTR 0x17
# define LINE_NUMBER 25
# define COLUMN_NUMBER 800

/* Initialize the console manager */
void csl_init();

/* Clear the screen */
void csl_clear_screen();

/* Change console attributes, background and foreground color */
void csl_set_attr(unsigned char attr);

/* Display a character */
void csl_display_char(char c);

/* Display a string on screen */
void csl_display_string(char* s);

#endif /* !LOGGER_H_ */
