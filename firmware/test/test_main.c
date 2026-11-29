#include "test.h"

int test_checks = 0;
int test_failures = 0;

int main(void)
{
    test_buttons();
    test_leds();
    test_hid_parser();
    test_hid_router();
    test_settings();
    test_mode();

    printf("%d checks, %d failures\n", test_checks, test_failures);
    return test_failures == 0 ? 0 : 1;
}
