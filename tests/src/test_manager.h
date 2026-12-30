#pragma once

#include <defines.h>

#include <vector>
#include <string>
using namespace std;

#define BYPASS 2

typedef u8 (*PFN_test)();

void test_manager_init();

void test_manager_register_test(PFN_test, const char* desc);

void test_manager_run_tests();