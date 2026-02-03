#include "main.h"

#include "MYDEBUG.h"

int main(void) {
  MyInit();
  UartSTDIOInit();
  for (int i = 0; 1; ++i) {
    printf("HelloKaris %d\n", i);
  }
}