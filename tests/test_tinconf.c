#define TINCONF_IMPLEMENTATION
#include "tinconf.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int tests_run = 0;
static int tests_failed = 0;

#define CHECK(expression)\
    do {\
        tests_run++;\
        if (!(expression)) {\
            fprintf(stderr,\
                "[FAIL] %s:%d: %s\n",\
                __FILE__, __LINE__, #expression);\
            tests_failed++;\
            return;\
        }\
    } while (0)

#define RUN_TEST(test)\
    do {\
        printf("[TEST] %s\n", #test);\
        test_##test();\
    } while (0)

typedef struct {
    int width;
    int height;
    float volume;
    int fullscreen;
} AppConfig;

static const char* TEST_FILE = "tinconf_test.bin";

/* ---------------------------------------------------------
 * Helpers
 * --------------------------------------------------------- */

static int create_test_file(const void* data, size_t size)
{
    FILE* fp = fopen(TEST_FILE, "wb");

    if (!fp)
        return 0;

    int success = fwrite(data, 1, size, fp) == size;

    if (fclose(fp) != 0)
        success = 0;

    return success;
}

/* ---------------------------------------------------------
 * Tests
 * --------------------------------------------------------- */

static void test_write_read()
{
    const AppConfig original = {
        .width = 1920,
        .height = 1080,
        .volume = 0.75f,
        .fullscreen = 1
    };

    AppConfig loaded = {0};

    remove(TEST_FILE);

    CHECK(tcWrite(TEST_FILE, &original, sizeof(original)) == TC_OK);
    CHECK(tcRead(TEST_FILE, &loaded, sizeof(loaded)) == TC_OK);

    CHECK(loaded.width == original.width);
    CHECK(loaded.height == original.height);
    CHECK(loaded.volume == original.volume);
    CHECK(loaded.fullscreen == original.fullscreen);

    remove(TEST_FILE);
}

static void test_overwrite()
{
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

    remove(TEST_FILE);

    CHECK(tcWrite(TEST_FILE, &first, sizeof(first)) == TC_OK);
    CHECK(tcWrite(TEST_FILE, &second, sizeof(second)) == TC_OK);

    CHECK(tcRead(TEST_FILE, &loaded, sizeof(loaded)) == TC_OK);

    CHECK(loaded.width == second.width);
    CHECK(loaded.height == second.height);
    CHECK(loaded.volume == second.volume);
    CHECK(loaded.fullscreen == second.fullscreen);

    remove(TEST_FILE);
}

static void test_missing_file()
{
    const AppConfig original = {
        .width = 1920,
        .height = 1080,
        .volume = 0.75f,
        .fullscreen = 1
    };

    AppConfig loaded = original;

    remove(TEST_FILE);

    CHECK(tcRead(TEST_FILE, &loaded, sizeof(loaded)) == TC_OK_NO_FILE);

    /* Destination must remain unchanged. */
    CHECK(loaded.width == original.width);
    CHECK(loaded.height == original.height);
    CHECK(loaded.volume == original.volume);
    CHECK(loaded.fullscreen == original.fullscreen);
}

static void test_small_file()
{
    const int smallData = 42;

    const AppConfig original = {
        .width = 1920,
        .height = 1080,
        .volume = 0.75f,
        .fullscreen = 1
    };

    AppConfig loaded = original;

    remove(TEST_FILE);

    CHECK(create_test_file(&smallData, sizeof(smallData)));

    CHECK(tcRead(TEST_FILE, &loaded, sizeof(loaded)) == TC_ERR_NO_FIT);

    /* Destination must remain unchanged after failed read. */
    CHECK(loaded.width == original.width);
    CHECK(loaded.height == original.height);
    CHECK(loaded.volume == original.volume);
    CHECK(loaded.fullscreen == original.fullscreen);

    remove(TEST_FILE);
}

static void test_large_file()
{
    const AppConfig original = {
        .width = 1920,
        .height = 1080,
        .volume = 0.75f,
        .fullscreen = 1
    };

    const size_t largeSize = sizeof(original) + 1;
    const void* largeBuffer = calloc(1, largeSize);
    CHECK(largeBuffer != NULL);

    AppConfig loaded = original;

    remove(TEST_FILE);

    CHECK(create_test_file(largeBuffer, largeSize));

    CHECK(tcRead(TEST_FILE, &loaded, sizeof(loaded)) == TC_ERR_NO_FIT);

    /* Destination must remain unchanged after failed read. */
    CHECK(loaded.width == original.width);
    CHECK(loaded.height == original.height);
    CHECK(loaded.volume == original.volume);
    CHECK(loaded.fullscreen == original.fullscreen);

    remove(TEST_FILE);
}

static void test_empty_file()
{
    const unsigned char dummy = 0;

    const AppConfig original = {
        .width = 1920,
        .height = 1080,
        .volume = 0.75f,
        .fullscreen = 1
    };

    AppConfig loaded = original;

    remove(TEST_FILE);

    CHECK(create_test_file(&dummy, 0));

    CHECK(tcRead(TEST_FILE, &loaded, sizeof(loaded)) == TC_ERR_NO_FIT);

    CHECK(loaded.width == original.width);
    CHECK(loaded.height == original.height);
    CHECK(loaded.volume == original.volume);
    CHECK(loaded.fullscreen == original.fullscreen);

    remove(TEST_FILE);
}

static void test_binary_data()
{
    const unsigned char original[] = {
        0x00, 0x01, 0x7F, 0x80,
        0xFE, 0xFF, 0x00, 0x42
    };

    unsigned char loaded[sizeof(original)] = {0};

    remove(TEST_FILE);

    CHECK(tcWrite(TEST_FILE, original, sizeof(original)) == TC_OK);
    CHECK(tcRead(TEST_FILE, loaded, sizeof(loaded)) == TC_OK);

    CHECK(memcmp(original, loaded, sizeof(original)) == 0);

    remove(TEST_FILE);
}

/* ---------------------------------------------------------
 * Main
 * --------------------------------------------------------- */

int main()
{
    RUN_TEST(write_read);
    RUN_TEST(overwrite);
    RUN_TEST(missing_file);
    RUN_TEST(small_file);
    RUN_TEST(large_file);
    RUN_TEST(empty_file);
    RUN_TEST(binary_data);

    printf("\nTests run: %d\n", tests_run);
    printf("Tests failed: %d\n", tests_failed);

    if (tests_failed > 0) {
        printf("Some tests failed.\n");
        return EXIT_FAILURE;
    }

    printf("All tests passed!\n");
    return EXIT_SUCCESS;
}