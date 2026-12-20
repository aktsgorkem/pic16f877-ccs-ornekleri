// Sadece söz dizimi (syntax) kontrolü için CCS yerleşik fonksiyonlarının boş karşılıkları.
#include "host_stub.h"
#include <stdlib.h>
enum { PIN_B1=1, PIN_B2, PIN_B3, PIN_B4, PIN_C0, PIN_C1, PIN_C3, PIN_C6, PIN_C7, PIN_E0, PIN_E1 };
enum { AN0_AN1_AN2_AN3_AN4=1, ADC_CLOCK_DIV_8, T2_DIV_BY_16, CCP_PWM, T1_INTERNAL=0, T1_DIV_BY_1=0,
       INT_TIMER1, INT_RDA, GLOBAL };
static void output_bit(int p, int v){(void)p;(void)v;}  static void output_toggle(int p){(void)p;}
static void output_low(int p){(void)p;}  static void output_c(int v){(void)v;}
static int input(int p){(void)p;return 1;}
static void set_tris_a(int v){(void)v;} static void set_tris_b(int v){(void)v;}
static void set_tris_c(int v){(void)v;} static void set_tris_e(int v){(void)v;}
static void port_b_pullups(int v){(void)v;} static void setup_adc_ports(int v){(void)v;}
static void setup_adc(int v){(void)v;} static void set_adc_channel(int v){(void)v;}
static short read_adc(void){return 51;} static void delay_us(int v){(void)v;} static void delay_ms(int v){(void)v;}
static void setup_timer_2(int a,int b,int c){(void)a;(void)b;(void)c;} static void setup_ccp1(int v){(void)v;}
static void set_pwm1_duty(short v){(void)v;} static void setup_timer_1(int v){(void)v;}
static void set_timer1(unsigned short v){(void)v;} static unsigned short get_timer1(void){return 0;}
static void enable_interrupts(int v){(void)v;}
static unsigned char eeprom[256];
static void write_eeprom(int a,int v){eeprom[a]=v;} static int read_eeprom(int a){return eeprom[a];}
static void lcd_init(void){} static void lcd_putc(char c){putchar(c);} static void lcd_gotoxy(int x,int y){(void)x;(void)y;putchar('\n');}
static char getc_(void){return 0;}
#define getc() getc_()
