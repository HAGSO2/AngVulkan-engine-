#include "test_manager.h"

#include <core/logger.h>
#include <core/Astring.h>
#include <core/clock.h>

typedef struct test_entry{
    PFN_test func;
    char* desc;
} test_entry;

static vector<test_entry*> tests;

void test_manager_init() {
    tests = vector<test_entry*>();
}

void test_manager_register_test(u8 (*PFN_test)(), char* desc){
    test_entry* e = new test_entry{};
    e->func = PFN_test;
    e->desc = desc;
    tests.push_back(e);
    //darray_push(tests, e);
}

void test_manager_run_tests(){
    u32 passed = 0;
    u32 failed = 0;
    u32 skipped = 0;

    u32 count = tests.size();

    Clock total_time = Clock();
    Clock test_time = Clock();
    total_time.clock_start();

    for(u32 i = 0; i < count; ++i){
        test_time.clock_start();
        u8 result = tests[i]->func();
        f64 elapsed = test_time.clock_update();
        test_time.clock_stop();

        if(result == TRUE){
            ++passed;
        } else if (result == BYPASS){
            KWARN("[SKIPPED]: %s", tests[i]->desc);
        }else{
            KERROR("[FAILED]: %s", tests[i]->desc);
            ++failed;
        }
        char status[20];
        string_format(status, failed ? "*** %d FAILED ***" : "SUCCESS", failed);
        f64 telapsed = total_time.clock_update();
        KINFO("Executed %d of %d (skipped %d) %s (%.6f sec / %.6f sec total)", i + 1, count, skipped, status, elapsed, telapsed);
    }

    total_time.clock_stop();
    KINFO("Results: %d passed, %d failed, %d skipped.", passed, failed, skipped);
}