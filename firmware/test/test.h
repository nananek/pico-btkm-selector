#ifndef BTKM_TEST_H
#define BTKM_TEST_H

#include <stdint.h>
#include <stdio.h>

extern int test_checks;
extern int test_failures;

#define CHECK(condition)                                                      \
    do {                                                                      \
        test_checks++;                                                        \
        if (!(condition)) {                                                   \
            test_failures++;                                                  \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__,  \
                    #condition);                                              \
        }                                                                     \
    } while (0)

#define CHECK_EQ_INT(expected, actual)                                        \
    do {                                                                      \
        long long expected_value = (long long)(expected);                     \
        long long actual_value = (long long)(actual);                         \
        test_checks++;                                                        \
        if (expected_value != actual_value) {                                 \
            test_failures++;                                                  \
            fprintf(stderr,                                                   \
                    "%s:%d: CHECK_EQ_INT failed: expected %lld, got %lld\n",  \
                    __FILE__, __LINE__, expected_value, actual_value);        \
        }                                                                     \
    } while (0)

void test_buttons(void);
void test_leds(void);
void test_hid_parser(void);
void test_hid_router(void);
void test_settings(void);
void test_mode(void);

#endif
