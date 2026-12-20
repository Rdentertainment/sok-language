#include "sok_value.h"

#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

int main(void) {
    SokRuntime *runtime = sok_runtime_new();
    assert(runtime != NULL);

    SokValue null_value = sok_null();
    assert(sok_value_type(null_value) == SOK_VALUE_NULL);

    SokValue boolean = sok_bool(true);
    bool bool_result = false;
    assert(sok_value_as_bool(boolean, &bool_result));
    assert(bool_result);
    assert(!sok_value_as_number(boolean, NULL));

    SokValue number = sok_number(42.5);
    double number_result = 0.0;
    assert(sok_value_as_number(number, &number_result));
    assert(fabs(number_result - 42.5) < 0.000001);
    assert(!sok_value_as_bool(number, &bool_result));

    const char text[] = "SOK";
    SokValue string = sok_string(runtime, text, sizeof(text) - 1U);
    const char *string_bytes = NULL;
    size_t string_length = 0U;
    assert(sok_value_type(string) == SOK_VALUE_OBJECT);
    assert(sok_object_type(string) == SOK_OBJECT_STRING);
    assert(sok_value_as_string(string, &string_bytes, &string_length));
    assert(string_length == 3U);
    assert(memcmp(string_bytes, "SOK", 3U) == 0);
    assert(string_bytes[string_length] == '\0');

    const char binary[] = {'A', '\0', 'B'};
    SokValue binary_string = sok_string(runtime, binary, sizeof(binary));
    assert(sok_value_as_string(binary_string, &string_bytes, &string_length));
    assert(string_length == sizeof(binary));
    assert(memcmp(string_bytes, binary, sizeof(binary)) == 0);

    assert(sok_value_type(sok_string(NULL, text, 3U)) == SOK_VALUE_NULL);
    assert(sok_value_type(sok_string(runtime, NULL, 1U)) == SOK_VALUE_NULL);

    sok_runtime_destroy(runtime);
    return 0;
}
