#define TINCONF_IMPLEMENTATION
#include "tinconf.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int tests_run = 0;
static int tests_failed = 0;

#define CHECK(expression)                                      \
    do {                                                       \
        tests_run++;                                           \
        if (!(expression)) {                                   \
            fprintf(stderr,                                   \
                "[FAIL] %s:%d: %s\n",                          \
                __FILE__, __LINE__, #expression);              \
            tests_failed++;                                   \
            return;                                            \
        }                                                      \
    } while (0)

#define RUN_TEST(test)                                         \
    do {                                                       \
        printf("[TEST] %s\n", #test);                          \
        test();                                                \
    } while (0)

typedef struct {
    int width;
    int height;
    float volume;
    int fullscreen;
} AppConfig;

static const char* TEST_FILE = "tinconf_test.bin";

/* ---------------------------------------------------------
 * Tests
 * --------------------------------------------------------- */

static void test_write_read() {
    const AppConfig original = {
        .width = 1920,
        .height = 1080,
        .volume = 0.75f,
        .fullscreen = 1
    };

    AppConfig loaded = {0};

    CHECK(tcWrite(TEST_FILE, &original, sizeof(original)) == TC_OK);
    CHECK(tcRead(TEST_FILE, &loaded, sizeof(loaded)) == TC_OK);

    CHECK(loaded.width == original.width);
    CHECK(loaded.height == original.height);
    CHECK(loaded.volume == original.volume);
    CHECK(loaded.fullscreen == original.fullscreen);

    remove(TEST_FILE);
}

static void test_overwrite() {
    const AppConfig first = {
        .width = 1920,
        .height = 1080,
        .volume = 0.75f,
        .fullscreen = 1
    };

    const AppConfig second = {
        .width = 1280,
        .height = 720,
        .volume = 0.5f,
        .fullscreen = 0
    };

    AppConfig loaded = {0};

    CHECK(tcWrite(TEST_FILE, &first, sizeof(first)) == TC_OK);
    CHECK(tcWrite(TEST_FILE, &second, sizeof(second)) == TC_OK);

    CHECK(tcRead(TEST_FILE, &loaded, sizeof(loaded)) == TC_OK);

    CHECK(loaded.width == second.width);
    CHECK(loaded.height == second.height);
    CHECK(loaded.volume == second.volume);
    CHECK(loaded.fullscreen == second.fullscreen);

    remove(TEST_FILE);
}

static void test_missing_file() {
    AppConfig loaded = {0};

    remove(TEST_FILE);

    CHECK(tcRead(TEST_FILE, &loaded, sizeof(loaded)) == TC_OK_NO_FILE);

    remove(TEST_FILE);
}

static void test_small_file() {
    FILE* fp = fopen(TEST_FILE, "wb");
    CHECK(fp != NULL);

    const int smallData = 42;

    CHECK(fwrite(&smallData, sizeof(smallData), 1, fp) == 1);
    CHECK(fclose(fp) == 0);

    AppConfig loaded = {0};

    CHECK(tcRead(TEST_FILE, &loaded, sizeof(loaded)) == TC_ERR);

    remove(TEST_FILE);
}

/* ---------------------------------------------------------
 * Main
 * --------------------------------------------------------- */

int main() {
    RUN_TEST(test_write_read);
    RUN_TEST(test_overwrite);
    RUN_TEST(test_missing_file);
    RUN_TEST(test_small_file);

    printf("\nTests run: %d\n", tests_run);
    printf("Tests failed: %d\n", tests_failed);

    if (tests_failed > 0) {
        printf("Some tests failed.\n");
        return EXIT_FAILURE;
    }

    printf("All tests passed!\n");
    return EXIT_SUCCESS;
}