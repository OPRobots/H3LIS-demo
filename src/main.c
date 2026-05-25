#include <stdio.h>

#include "delay.h"
#include "h3lis.h"
#include "setup.h"

void sys_tick_handler(void) {
  clock_tick();
  h3lis_update();
}

int main(void) {
  setup();

  printf("=== H3LIS331 Demo ===\n");
  printf("Sensor offset del centro: %.0f mm\n", (double)(MPU_SENSOR_OFFSET_M * 1000.0f));
  printf("Full scale: +/-400 g | ODR: 1000 Hz\n");

  if (h3lis_who_am_i() != H3LIS_DEVICE_ID) {
    printf("ERROR: H3LIS331 no detectado (WHO_AM_I != 0x33: 0x%02X).\n", h3lis_who_am_i());
    while (true) {
      gpio_toggle(GPIOC, GPIO13);
      delay(50);
    }
  } else {
    printf("H3LIS331 detectado correctamente (WHO_AM_I=0x%02X).\n", h3lis_who_am_i());
  }

  while (true) {

    printf("X:%7.2fg  Y:%7.2fg  Z:%7.2fg  a_c:%7.2fg  RPM:%8.1f  Ang:%6.1fdeg\n", (double)h3lis_get_ax(), (double)h3lis_get_ay(), (double)h3lis_get_az(), (double)h3lis_get_a_centripetal(), (double)h3lis_get_rpm(), (double)h3lis_get_angle_deg());

    gpio_toggle(GPIOC, GPIO13);
    delay(200);
  }
}
