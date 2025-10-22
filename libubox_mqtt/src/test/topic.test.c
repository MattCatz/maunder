#include "unity.h"

void setUp(void) { return; }

void tearDown(void) { return; }

// Test exact matches
void test_exact_matches(void) {
    TEST_ASSERT_TRUE(mqtt_topic_matches("home/kitchen/temperature", "home/kitchen/temperature"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("sensors/data", "sensors/data"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("😃/😛/😜", "😃/😛/😜"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("", ""));
}

// Test single-level wildcard (+)
void test_single_level_wildcard(void) {
    // Basic + wildcard tests
    TEST_ASSERT_TRUE(mqtt_topic_matches("home/+/temperature", "home/bedroom/temperature"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("home/+/temperature", "home/kitchen/humidity"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("home/+/temperature", "home/kitchen/living/temperature"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("home/+/temperature", "home/kitchen/température"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("home/+/kitchen", "home/température/kitchen"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("😃/+/😜", "😃/😛/😜"));

    // + at different positions
    TEST_ASSERT_TRUE(mqtt_topic_matches("+/kitchen/temperature", "home/kitchen/temperature"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("home/kitchen/+", "home/kitchen/temperature"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("+", "home"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("😃/😛/+", "😃/😛/😜"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("+", "home/kitchen"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("home/+", "home"));
}

// Test multi-level wildcard (#)
void test_multi_level_wildcard(void) {
    // Basic # wildcard tests
    TEST_ASSERT_TRUE(mqtt_topic_matches("home/#", "home/kitchen/temperature"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("home/#", "home/kitchen/temperature/sensor1"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("home/#", "home"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("home/#", "apartment/kitchen/temperature"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("sensors/#", "sensors/temperature/kitchen/data"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("#", "any/topic/structure"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("#", ""));
    TEST_ASSERT_TRUE(mqtt_topic_matches("😃/#", "😃/😛/😜"));
}

// Test combined wildcards
void test_combined_wildcards(void) {
    TEST_ASSERT_TRUE(mqtt_topic_matches("home/+/sensors/#", "home/kitchen/sensors/temperature"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("home/+/sensors/#", "home/bedroom/sensors/humidity/data"));
    TEST_ASSERT_TRUE(mqtt_topic_matches("😃/+/😜/#", "😃/😛/😜/🤪"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("home/+/sensors/#", "home/kitchen/lights"));
}

// Test edge cases and mismatches
void test_edge_cases(void) {
    // Mismatched lengths
    TEST_ASSERT_FALSE(mqtt_topic_matches("home", "home/kitchen"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("home/kitchen", "home"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("😃/😜", "😃/😛/😜/🤪"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("😃/😛/😜/🤪", "😃/😜"));

    
    // Empty strings
    TEST_ASSERT_TRUE(mqtt_topic_matches("", ""));
    TEST_ASSERT_FALSE(mqtt_topic_matches("home", ""));
    TEST_ASSERT_FALSE(mqtt_topic_matches("", "home"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("😃", ""));
    TEST_ASSERT_FALSE(mqtt_topic_matches("", "😃"));
}

// Test invalid patterns
void test_invalid_patterns(void) {
    // # not at end (invalid MQTT pattern)
    TEST_ASSERT_FALSE(mqtt_topic_matches("home/#/invalid", "home/kitchen/temperature"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("home/#kitchen/invalid", "home/kitchen/temperature"));
}

// Test null pointer handling
void test_null_pointers(void) {
    TEST_ASSERT_FALSE(mqtt_topic_matches(NULL, "home/kitchen"));
    TEST_ASSERT_FALSE(mqtt_topic_matches("home/kitchen", NULL));
    TEST_ASSERT_FALSE(mqtt_topic_matches(NULL, NULL));
    TEST_ASSERT_FALSE(mqtt_topic_matches("😃", NULL));
    TEST_ASSERT_FALSE(mqtt_topic_matches(NULL, "😃"));
}

void test_mqtt_split_topic_normal_case(void)
{
    char topic[] = "alarms/node1/raise/temperature/alarm123";
    char *slots[10];
    int result;

    result = mqtt_split_topic(topic, slots, 10);
    
    TEST_ASSERT_EQUAL_INT(5, result);
    TEST_ASSERT_EQUAL_STRING("alarms", slots[0]);
    TEST_ASSERT_EQUAL_STRING("node1", slots[1]);
    TEST_ASSERT_EQUAL_STRING("raise", slots[2]);
    TEST_ASSERT_EQUAL_STRING("temperature", slots[3]);
    TEST_ASSERT_EQUAL_STRING("alarm123", slots[4]);
}

void test_mqtt_split_topic_single_level(void)
{
    char topic[] = "alarms";
    char *slots[10];
    int result;

    result = mqtt_split_topic(topic, slots, 10);
    
    TEST_ASSERT_EQUAL_INT(1, result);
    TEST_ASSERT_EQUAL_STRING("alarms", slots[0]);
}

void test_mqtt_split_topic_empty_string(void)
{
    char topic[] = "";
    char *slots[10];
    int result;

    result = mqtt_split_topic(topic, slots, 10);
    
    TEST_ASSERT_EQUAL_INT(0, result);
}

void test_mqtt_split_topic_leading_slash(void)
{
    char topic[] = "/alarms/node1/raise";
    char *slots[10];
    int result;

    result = mqtt_split_topic(topic, slots, 10);
    
    TEST_ASSERT_EQUAL_INT(3, result);
    TEST_ASSERT_EQUAL_STRING("alarms", slots[0]);
    TEST_ASSERT_EQUAL_STRING("node1", slots[1]);
    TEST_ASSERT_EQUAL_STRING("raise", slots[2]);
}

void test_mqtt_split_topic_trailing_slash(void)
{
    char topic[] = "alarms/node1/raise/";
    char *slots[10];
    int result;

    result = mqtt_split_topic(topic, slots, 10);
    
    TEST_ASSERT_EQUAL_INT(3, result);
    TEST_ASSERT_EQUAL_STRING("alarms", slots[0]);
    TEST_ASSERT_EQUAL_STRING("node1", slots[1]);
    TEST_ASSERT_EQUAL_STRING("raise", slots[2]);
}

void test_mqtt_split_topic_both_leading_trailing_slash(void)
{
    char topic[] = "/alarms/node1/raise/";
    char *slots[10];
    int result;

    result = mqtt_split_topic(topic, slots, 10);
    
    TEST_ASSERT_EQUAL_INT(3, result);
    TEST_ASSERT_EQUAL_STRING("alarms", slots[0]);
    TEST_ASSERT_EQUAL_STRING("node1", slots[1]);
    TEST_ASSERT_EQUAL_STRING("raise", slots[2]);
}

void test_mqtt_split_topic_insufficient_slots(void)
{
    char topic[] = "alarms/node1/raise/temperature/alarm123";
    char *slots[3];  // Only room for 3 levels, but topic has 5
    int result;

    result = mqtt_split_topic(topic, slots, 3);
    
    TEST_ASSERT_EQUAL_INT(-1, result);
}

void test_mqtt_split_topic_exact_slots(void)
{
    char topic[] = "alarms/node1/raise";
    char *slots[3];  // Exactly enough slots
    int result;

    result = mqtt_split_topic(topic, slots, 3);
    
    TEST_ASSERT_EQUAL_INT(3, result);
    TEST_ASSERT_EQUAL_STRING("alarms", slots[0]);
    TEST_ASSERT_EQUAL_STRING("node1", slots[1]);
    TEST_ASSERT_EQUAL_STRING("raise", slots[2]);
}

void test_mqtt_split_topic_null_topic(void)
{
    char *slots[10];
    int result;

    result = mqtt_split_topic(NULL, slots, 10);
    
    TEST_ASSERT_EQUAL_INT(-1, result);
}

void test_mqtt_split_topic_null_slots(void)
{
    char topic[] = "alarms/node1";
    int result;

    result = mqtt_split_topic(topic, NULL, 10);
    
    TEST_ASSERT_EQUAL_INT(-1, result);
}

void test_mqtt_split_topic_zero_slots_len(void)
{
    char topic[] = "alarms/node1";
    char *slots[10];
    int result;

    result = mqtt_split_topic(topic, slots, 0);
    
    TEST_ASSERT_EQUAL_INT(-1, result);
}

void test_mqtt_split_topic_negative_slots_len(void)
{
    char topic[] = "alarms/node1";
    char *slots[10];
    int result;

    result = mqtt_split_topic(topic, slots, -1);
    
    TEST_ASSERT_EQUAL_INT(-1, result);
}

void test_mqtt_split_topic_only_slash(void)
{
    char topic[] = "/";
    char *slots[10];
    int result;

    result = mqtt_split_topic(topic, slots, 10);
    
    TEST_ASSERT_EQUAL_INT(0, result);
}

void test_mqtt_split_topic_multiple_slashes(void)
{
    char topic[] = "alarms//node1///raise";
    char *slots[10];
    int result;

    result = mqtt_split_topic(topic, slots, 10);
    
    // This tests behavior with consecutive slashes
    // The exact behavior may depend on your requirements
    // Adjust expected results based on desired behavior
    TEST_ASSERT_GREATER_THAN(0, result);
    TEST_ASSERT_EQUAL_STRING("alarms", slots[0]);
}

void test_mqtt_split_topic_modifies_original_string(void)
{
    char topic[] = "alarms/node1/raise";
    char original[] = "alarms/node1/raise";
    char *slots[10];
    int result;

    result = mqtt_split_topic(topic, slots, 10);
    
    TEST_ASSERT_EQUAL_INT(3, result);
    // Verify original string was modified
    TEST_ASSERT_NOT_EQUAL_STRING(original, topic);
    // But individual parts are still accessible
    TEST_ASSERT_EQUAL_STRING("alarms", slots[0]);
    TEST_ASSERT_EQUAL_STRING("node1", slots[1]);
    TEST_ASSERT_EQUAL_STRING("raise", slots[2]);
}

int main(void) {
    UNITY_BEGIN();
    
    // Run all match functions
    RUN_TEST(test_exact_matches);
    RUN_TEST(test_single_level_wildcard);
    RUN_TEST(test_multi_level_wildcard);
    RUN_TEST(test_combined_wildcards);
    RUN_TEST(test_edge_cases);
    RUN_TEST(test_invalid_patterns);
    RUN_TEST(test_null_pointers);

    // Run all extract functions
    RUN_TEST(test_mqtt_split_topic_normal_case);
    RUN_TEST(test_mqtt_split_topic_single_level);
    RUN_TEST(test_mqtt_split_topic_empty_string);
    RUN_TEST(test_mqtt_split_topic_leading_slash);
    RUN_TEST(test_mqtt_split_topic_trailing_slash);
    RUN_TEST(test_mqtt_split_topic_both_leading_trailing_slash);
    RUN_TEST(test_mqtt_split_topic_insufficient_slots);
    RUN_TEST(test_mqtt_split_topic_exact_slots);
    RUN_TEST(test_mqtt_split_topic_null_topic);
    RUN_TEST(test_mqtt_split_topic_null_slots);
    RUN_TEST(test_mqtt_split_topic_zero_slots_len);
    RUN_TEST(test_mqtt_split_topic_negative_slots_len);
    RUN_TEST(test_mqtt_split_topic_only_slash);
    RUN_TEST(test_mqtt_split_topic_multiple_slashes);
    RUN_TEST(test_mqtt_split_topic_modifies_original_string);
    
    return UNITY_END();
}