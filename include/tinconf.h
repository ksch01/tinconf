/**
 * @file tinconf.h
 * @brief A tiny binary configuration persistence library.
 *
 * tinconf provides simple functions for reading and writing binary
 * data, primarily intended for saving and loading C structs.
 *
 * The library stores data as raw bytes without serialization or
 * conversion. The data layout must therefore be compatible between
 * the writer and reader.
 *
 * @license MIT
 */

#ifndef TINCONF_H
#define TINCONF_H

#include <stddef.h>

/**
 * @brief Result codes returned by tinconf functions.
 *
 * A result can be checked using:
 * <code>
 *     if (result < TC_OK) {
 *         // Handle error ...
 *     }
 * </code>
 *
 * Result codes may provide additional information about
 * the operation, such as whether a file was missing or could not
 * be deleted.
 */
typedef enum TcResult {
    /* Error codes */
    TC_ERR_NO_DEL,  /**< Operation failed and a temporary file could not be removed. */
    TC_ERR_NO_FIT,  /**< Operation failed because file did not supply the exact expected amount of bytes. */
    TC_ERR,         /**< Operation failed. */

    /* Success codes */
    TC_OK,          /**< Operation completed successfully. */
    TC_OK_NO_FILE,  /**< Read operation succeeded without a file being present. */
} TcResult;

/**
 * @brief Reads binary data from a file.
 *
 * Reads exactly @p size bytes from @p filename into the memory
 * pointed to by @p data.
 *
 * This function is primarily intended for loading the contents
 * of a previously saved C struct.
 *
 * If the file does not exist, the function returns TC_OK_NO_FILE
 * and leaves the destination buffer unchanged.
 *
 * If the file size is not equal to @p size, the function returns TC_ERR_NO_FIT.
 *
 * Example:
 * <code>
 *     AppConfig config;
 *
 *     TcResult result = tcRead("config.bin", &config, sizeof(config));
 *
 *     if (result < TC_OK) {
 *         // Handle read error ...
 *     }
 * </code>
 *
 * @param filename Path to the file to read. Must not be NULL.
 * @param data Destination buffer. Must not be NULL.
 * @param size Number of bytes to read. Must be greater than zero.
 *
 * @return TC_OK on success,
 *         TC_OK_NO_FILE if the file does not exist,
 *         or an error code if the operation fails.
 *
 * @note The destination buffer must be large enough to hold
 *       at least @p size bytes.
 *
 */
TcResult tcRead(const char* filename, void* data, size_t size);

/**
 * @brief Writes binary data to a file.
 *
 * Writes exactly @p size bytes from the memory pointed to by
 * @p data to @p filename.
 *
 * This function is primarily intended for saving the contents
 * of a C struct.
 *
 * The data is first written to a temporary file and then moved
 * to the destination path. This helps prevent an incomplete
 * write from replacing an existing configuration file.
 *
 * Example:
 * <code>
 *     AppConfig config = { 1920, 1080, 0.8f, true };
 *
 *     TcResult result = tcWrite("config.bin", &config, sizeof(config));
 *
 *     if (result < TC_OK) {
 *         // Handle write error ...
 *     }
 * </code>
 *
 * @param filename Path to the destination file. Must not be NULL.
 * @param data Source buffer. Must not be NULL.
 * @param size Number of bytes to write. Must be greater than zero.
 *
 * @return TC_OK on success,
 *         or an error code if the operation fails.
 *
 * @note The source buffer must contain at least @p size bytes.
 * @note Concurrent writes to the same destination are not supported.
 */
TcResult tcWrite(const char* filename, const void* data, size_t size);

#ifdef TINCONF_IMPLEMENTATION

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#ifdef _WIN32
#include <windows.h>
#elif defined(__unix__) || defined(__APPLE__)
/* POSIX-compatible platform */
#else
#error "tinconf: Unsupported platform"
#endif

TcResult tcRead(const char* filename, void* data, const size_t size) {
    FILE* fp = fopen(filename, "rb");

    if (fp == NULL) {
        if (errno == ENOENT) return TC_OK_NO_FILE;
        return TC_ERR;
    }

    void* temp = malloc(size);

    if (temp == NULL) {
        fclose(fp);
        return TC_ERR;
    }

    const size_t read = fread(temp, 1, size, fp);
    if (read < size) {
        free(temp);
        if (ferror(fp)) {
            fclose(fp);
            return TC_ERR;
        }
        fclose(fp);
        return TC_ERR_NO_FIT;
    }

    if (fgetc(fp) != EOF) {
        free(temp);
        fclose(fp);
        return TC_ERR_NO_FIT;
    }

    if (ferror(fp)) {
        free(temp);
        fclose(fp);
        return TC_ERR;
    }

    if (fclose(fp) != 0) {
        free(temp);
        return TC_ERR;
    }

    memcpy(data, temp, size);
    free(temp);

    return TC_OK;
}

TcResult tcWrite(const char* filename, const void* data, const size_t size) {
    const size_t len = strlen(filename);

    char* filenameTmp = malloc(len + 5);
    if (filenameTmp == NULL) return TC_ERR;

    memcpy(filenameTmp, filename, len);
    memcpy(filenameTmp + len, ".tmp", 5);

    FILE* fp = fopen(filenameTmp, "wb");
    if (fp == NULL) {
        free(filenameTmp);
        return TC_ERR;
    }

    if (fwrite(data, size, 1, fp) != 1) {
        if (fclose(fp) != 0) {
            if (remove(filenameTmp) != 0) {
                free(filenameTmp);
                return TC_ERR_NO_DEL;
            }
            free(filenameTmp);
            return TC_ERR;
        }
        if (remove(filenameTmp) != 0) {
            free(filenameTmp);
            return TC_ERR_NO_DEL;
        }
        free(filenameTmp);
        return TC_ERR;
    }

    if (fclose(fp) != 0) {
        if (remove(filenameTmp) != 0) {
            free(filenameTmp);
            return TC_ERR_NO_DEL;
        }
        free(filenameTmp);
        return TC_ERR;
    }

#ifdef _WIN32
    if (!MoveFileExA(
        filenameTmp,
        filename,
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH
    )) {
        if (remove(filenameTmp) != 0) {
            free(filenameTmp);
            return TC_ERR_NO_DEL;
        }
        free(filenameTmp);
        return TC_ERR;
    }
#else
    if (rename(filenameTmp, filename) != 0) {
        if (remove(filenameTmp) != 0) {
            free(filenameTmp);
            return TC_ERR_NO_DEL;
        }
        free(filenameTmp);
        return TC_ERR;
    }
#endif

    free(filenameTmp);
    return TC_OK;
}

#endif
#endif
