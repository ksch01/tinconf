#include <stdio.h>

#define TINCONF_IMPLEMENTATION
#include "tinconf.h"

typedef struct {
    int width;
    int height;
    float volume;
    int fullscreen;
} AppConfig;

int main() {
    const AppConfig config = {
        .width = 1920,
        .height = 1080,
        .volume = 0.8f,
        .fullscreen = 1
    };

    if (tcWrite("config.bin", &config, sizeof(config)) < TC_OK) {
        printf("Failed to save config.\n");
        return 1;
    }

    AppConfig loadedConfig;

    if (tcRead("config.bin", &loadedConfig, sizeof(loadedConfig)) < TC_OK) {
        printf("Failed to load config.\n");
        return 1;
    }

    printf("Resolution: %dx%d\n",
        loadedConfig.width,
        loadedConfig.height
    );

    return 0;
}