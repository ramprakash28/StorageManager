#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "storage_mgr.h"
#include "dberror.h"
#include "test_helper.h"

char *testName = "";
#define TESTPF "new_pagefile.bin"

void testRepeatedOpenClose(void)
{
    SM_FileHandle fh;
    int i, repetitions = 5;

    printf("Running repeated open/close test...\n");

    TEST_CHECK(createPageFile(TESTPF));

    for (i = 0; i < repetitions; i++) {
        TEST_CHECK(openPageFile(TESTPF, &fh));
        ASSERT_TRUE(fh.mgmtInfo != NULL, "file handle should be valid after open");
        TEST_CHECK(closePageFile(&fh));
        ASSERT_TRUE(fh.mgmtInfo == NULL, "file handle should be NULL after close");
    }

    TEST_CHECK(destroyPageFile(TESTPF));
    printf("Repeated open/close test completed.\n");
}

int main(void)
{
    initStorageManager();
    testRepeatedOpenClose();
    return 0;
}
