
/*
 * File: storage_mgr_latest.c
 * Description: Custom implementation of a page-based file manager for assignment.
 *
 * Functionality:
 *  - Handles file creation, opening, closing, and deletion.
 *  - Supports reading and writing pages, as well as expanding file capacity.
 *  - Uses binary mode for file operations to ensure cross-platform compatibility.
 *
 */


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "storage_mgr.h"
#include "dberror.h"


#ifndef PAGE_SIZE
#define PAGE_SIZE 4096
#endif


#ifndef RC_FILE_HANDLE_NOT_INIT
#define RC_FILE_HANDLE_NOT_INIT RC_WRITE_FAILED
#endif


// ----------- Utility Functions -----------

static inline long get_page_offset(int page_number) {
    // Each page starts at a fixed offset, no header.
    return (long)page_number * (long)PAGE_SIZE;
}

static inline int divide_up(long numerator, long denominator) {
    // Returns ceiling of numerator/denominator
    return (int)((numerator + denominator - 1) / denominator);
}

static inline int move_to_page(FILE *file_pointer, int page_number) {
    return fseek(file_pointer, get_page_offset(page_number), SEEK_SET);
}

static inline int valid_file_handle(SM_FileHandle *handle) {
    return handle != NULL && handle->mgmtInfo != NULL;
}


// ----------- API Implementation -----------

void initStorageManager(void) {
    // No initialization required for this implementation.
}

RC createPageFile(char *fileName) {
    if (fileName == NULL) {
        return RC_FILE_NOT_FOUND;
    }

    FILE *file_pointer = fopen(fileName, "wb+");
    if (file_pointer == NULL) {
        return RC_FILE_NOT_FOUND;
    }

    char empty_page[PAGE_SIZE];
    memset(empty_page, 0, PAGE_SIZE);

    size_t bytes_written = fwrite(empty_page, 1, PAGE_SIZE, file_pointer);
    if (bytes_written != PAGE_SIZE) {
        fflush(file_pointer);
        fclose(file_pointer);
        remove(fileName);
        return RC_WRITE_FAILED;
    }

    if (fflush(file_pointer) != 0) {
        fclose(file_pointer);
        return RC_WRITE_FAILED;
    }

    if (fclose(file_pointer) != 0) {
        return RC_WRITE_FAILED;
    }

    return RC_OK;
}

RC openPageFile(char *fileName, SM_FileHandle *handle) {
    if (fileName == NULL || handle == NULL) {
        return RC_FILE_HANDLE_NOT_INIT;
    }

    FILE *file_pointer = fopen(fileName, "r+b");
    if (file_pointer == NULL) {
        return RC_FILE_NOT_FOUND;
    }

    if (fseek(file_pointer, 0, SEEK_END) != 0) {
        fclose(file_pointer);
        return RC_FILE_HANDLE_NOT_INIT;
    }

    long file_size = ftell(file_pointer);
    if (file_size < 0) {
        fclose(file_pointer);
        return RC_FILE_HANDLE_NOT_INIT;
    }

    int page_count = divide_up(file_size, PAGE_SIZE);
    if (page_count < 1) page_count = 1;

    if (fseek(file_pointer, 0, SEEK_SET) != 0) {
        fclose(file_pointer);
        return RC_FILE_HANDLE_NOT_INIT;
    }

    handle->fileName = fileName;
    handle->totalNumPages = page_count;
    handle->curPagePos = 0;
    handle->mgmtInfo = file_pointer;

    return RC_OK;
}

RC closePageFile(SM_FileHandle *handle) {
    if (!valid_file_handle(handle)) {
        return RC_FILE_HANDLE_NOT_INIT;
    }

    FILE *file_pointer = (FILE *)handle->mgmtInfo;

    if (fflush(file_pointer) != 0) {
        return RC_WRITE_FAILED;
    }
    if (fclose(file_pointer) != 0) {
        return RC_WRITE_FAILED;
    }

    handle->mgmtInfo = NULL;
    return RC_OK;
}

RC destroyPageFile(char *fileName) {
    if (fileName == NULL) {
        return RC_FILE_NOT_FOUND;
    }
    if (remove(fileName) != 0) {
        return RC_FILE_NOT_FOUND;
    }
    return RC_OK;
}

RC readBlock(int page_number, SM_FileHandle *handle, SM_PageHandle page_data) {
    if (!valid_file_handle(handle)) {
        return RC_FILE_HANDLE_NOT_INIT;
    }
    if (page_data == NULL) {
        return RC_FILE_HANDLE_NOT_INIT;
    }
    if (page_number < 0 || page_number >= handle->totalNumPages) {
        return RC_READ_NON_EXISTING_PAGE;
    }

    FILE *file_pointer = (FILE *)handle->mgmtInfo;
    if (move_to_page(file_pointer, page_number) != 0) {
        return RC_FILE_HANDLE_NOT_INIT;
    }

    size_t bytes_read = fread(page_data, 1, PAGE_SIZE, file_pointer);
    if (bytes_read != PAGE_SIZE) {
        return RC_FILE_HANDLE_NOT_INIT;
    }

    handle->curPagePos = page_number;
    return RC_OK;
}

int getBlockPos(SM_FileHandle *handle) {
    if (handle == NULL) return -1;
    return handle->curPagePos;
}

RC readFirstBlock(SM_FileHandle *handle, SM_PageHandle page_data) {
    return readBlock(0, handle, page_data);
}

RC readPreviousBlock(SM_FileHandle *handle, SM_PageHandle page_data) {
    if (!valid_file_handle(handle)) {
        return RC_FILE_HANDLE_NOT_INIT;
    }
    int previous = handle->curPagePos - 1;
    if (previous < 0) {
        return RC_READ_NON_EXISTING_PAGE;
    }
    return readBlock(previous, handle, page_data);
}

RC readCurrentBlock(SM_FileHandle *handle, SM_PageHandle page_data) {
    if (!valid_file_handle(handle)) {
        return RC_FILE_HANDLE_NOT_INIT;
    }
    return readBlock(handle->curPagePos, handle, page_data);
}

RC readNextBlock(SM_FileHandle *handle, SM_PageHandle page_data) {
    if (!valid_file_handle(handle)) {
        return RC_FILE_HANDLE_NOT_INIT;
    }
    int next = handle->curPagePos + 1;
    if (next >= handle->totalNumPages) {
        return RC_READ_NON_EXISTING_PAGE;
    }
    return readBlock(next, handle, page_data);
}

RC readLastBlock(SM_FileHandle *handle, SM_PageHandle page_data) {
    if (!valid_file_handle(handle)) {
        return RC_FILE_HANDLE_NOT_INIT;
    }
    if (handle->totalNumPages <= 0) {
        return RC_READ_NON_EXISTING_PAGE;
    }
    int last = handle->totalNumPages - 1;
    return readBlock(last, handle, page_data);
}

RC writeBlock(int page_number, SM_FileHandle *handle, SM_PageHandle page_data) {
    if (!valid_file_handle(handle)) {
        return RC_FILE_HANDLE_NOT_INIT;
    }
    if (page_data == NULL) {
        return RC_FILE_HANDLE_NOT_INIT;
    }
    if (page_number < 0 || page_number >= handle->totalNumPages) {
        return RC_WRITE_FAILED;
    }

    FILE *file_pointer = (FILE *)handle->mgmtInfo;
    if (move_to_page(file_pointer, page_number) != 0) {
        return RC_WRITE_FAILED;
    }

    size_t bytes_written = fwrite(page_data, 1, PAGE_SIZE, file_pointer);
    if (bytes_written != PAGE_SIZE) {
        return RC_WRITE_FAILED;
    }

    if (fflush(file_pointer) != 0) {
        return RC_WRITE_FAILED;
    }

    handle->curPagePos = page_number;
    return RC_OK;
}

RC writeCurrentBlock(SM_FileHandle *handle, SM_PageHandle page_data) {
    if (!valid_file_handle(handle)) {
        return RC_FILE_HANDLE_NOT_INIT;
    }
    return writeBlock(handle->curPagePos, handle, page_data);
}

RC appendEmptyBlock(SM_FileHandle *handle) {
    if (!valid_file_handle(handle)) {
        return RC_FILE_HANDLE_NOT_INIT;
    }

    FILE *file_pointer = (FILE *)handle->mgmtInfo;
    if (fseek(file_pointer, 0, SEEK_END) != 0) {
        return RC_WRITE_FAILED;
    }

    char empty_page[PAGE_SIZE];
    memset(empty_page, 0, PAGE_SIZE);

    size_t bytes_written = fwrite(empty_page, 1, PAGE_SIZE, file_pointer);
    if (bytes_written != PAGE_SIZE) {
        return RC_WRITE_FAILED;
    }

    if (fflush(file_pointer) != 0) {
        return RC_WRITE_FAILED;
    }

    handle->totalNumPages += 1;
    return RC_OK;
}

RC ensureCapacity(int min_pages, SM_FileHandle *handle) {
    if (!valid_file_handle(handle)) {
        return RC_FILE_HANDLE_NOT_INIT;
    }
    if (min_pages <= 0) {
        return RC_OK;
    }

    while (handle->totalNumPages < min_pages) {
        RC result = appendEmptyBlock(handle);
        if (result != RC_OK) return result;
    }
    return RC_OK;
}
