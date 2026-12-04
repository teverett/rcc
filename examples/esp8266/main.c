#include "../../src/rt/esp8266/esp8266.h"

int main() {
    esp8266_uart_init(115200);
    esp8266_puts("Hello from an ESP8266!\n");
    esp8266_gpio_set_output(2);
    esp8266_gpio_write(2, 1);
    return 0;
}
