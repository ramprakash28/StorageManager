#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "storage_mgr.h"
#include "dberror.h"
#include "test_helper.h"

char *testName = "";

#define TESTPF "new_pagefile.bin"

void testErrorHandling(void)
{
    SM_FileHandle fh;
    SM_PageHandle ph = (SM_PageHandle) malloc(PAGE_SIZE);

    printf("Running error handling tests...\n");

    TEST_CHECK(createPageFile(TESTPF));
    TEST_CHECK(openPageFile(TESTPF, &fh));

    // Try to read a negative page number
    ASSERT_TRUE(readBlock(-1, &fh, ph) == RC_READ_NON_EXISTING_PAGE, "reading negative page should fail");

    // Try to read a page beyond totalNumPages
    ASSERT_TRUE(readBlock(fh.totalNumPages, &fh, ph) == RC_READ_NON_EXISTING_PAGE, "reading beyond last page should fail");

    // Try to write to a negative page number
    ASSERT_TRUE(writeBlock(-1, &fh, ph) == RC_WRITE_FAILED, "writing negative page should fail");

    // Try to write to a page beyond totalNumPages
    ASSERT_TRUE(writeBlock(fh.totalNumPages, &fh, ph) == RC_WRITE_FAILED, "writing beyond last page should fail");

    TEST_CHECK(closePageFile(&fh));
    TEST_CHECK(destroyPageFile(TESTPF));
    free(ph);

    printf("Error handling tests completed.\n");
}

int main(void)
{
    initStorageManager();
    testErrorHandling();
    return 0;
}
