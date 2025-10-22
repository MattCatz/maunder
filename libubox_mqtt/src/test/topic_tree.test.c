#include <string.h>

#include "unity.h"
#include "topic_tree.h"

/* Test fixture */
static struct topic_tree tree;
static void *callback1 = (void*)0x1001;
static void *callback2 = (void*)0x1002;
static void *callback3 = (void*)0x1003;
static void *callback4 = (void*)0x1004;

void setUp(void) {
    mqtt_topic_tree_init(&tree);
}

void tearDown(void) {
    mqtt_topic_tree_cleanup(&tree);
}

/* Basic subscription tests */
void test_mqtt_topic_tree_init(void) {
    struct topic_tree test_tree;
    int result = mqtt_topic_tree_init(&test_tree);
    
    TEST_ASSERT_EQUAL_INT(0, result);
    TEST_ASSERT_NULL(test_tree.root);
}

void test_mqtt_topic_tree_subscribe_simple(void) {
    int result = mqtt_topic_tree_subscribe(&tree, "home/temperature", callback1);
    TEST_ASSERT_EQUAL_INT(0, result);
    TEST_ASSERT_NOT_NULL(tree.root);
}

void test_mqtt_topic_tree_subscribe_null_params(void) {
    int result;
    
    result = mqtt_topic_tree_subscribe(NULL, "home/temperature", callback1);
    TEST_ASSERT_EQUAL_INT(-1, result);
    
    result = mqtt_topic_tree_subscribe(&tree, NULL, callback1);
    TEST_ASSERT_EQUAL_INT(-1, result);
}

/* Single level wildcard tests */
void test_mqtt_topic_tree_subscribe_single_wildcard(void) {
    int result = mqtt_topic_tree_subscribe(&tree, "home/+/temperature", callback1);
    TEST_ASSERT_EQUAL_INT(0, result);
}

void test_mqtt_topic_tree_subscribe_multiple_single_wildcards(void) {
    int result1 = mqtt_topic_tree_subscribe(&tree, "home/+/+", callback1);
    int result2 = mqtt_topic_tree_subscribe(&tree, "+/bedroom/+", callback2);
    
    TEST_ASSERT_EQUAL_INT(0, result1);
    TEST_ASSERT_EQUAL_INT(0, result2);
}

/* Multi-level wildcard tests */
void test_mqtt_topic_tree_subscribe_multi_wildcard(void) {
    int result = mqtt_topic_tree_subscribe(&tree, "home/bedroom/#", callback1);
    TEST_ASSERT_EQUAL_INT(0, result);
}

void test_mqtt_topic_tree_subscribe_root_multi_wildcard(void) {
    int result = mqtt_topic_tree_subscribe(&tree, "#", callback1);
    TEST_ASSERT_EQUAL_INT(0, result);
}

/* Compressed node tests */
void test_mqtt_topic_tree_compressed_paths(void) {
    /* These should create compressed nodes */
    int result1 = mqtt_topic_tree_subscribe(&tree, "home/bedroom/temperature/sensor1", callback1);
    int result2 = mqtt_topic_tree_subscribe(&tree, "home/bedroom/humidity/sensor1", callback2);
    
    TEST_ASSERT_EQUAL_INT(0, result1);
    TEST_ASSERT_EQUAL_INT(0, result2);
    
    /* Verify both subscriptions work */
    void *private_data;
    int match1 = mqtt_topic_tree_match(&tree, "home/bedroom/temperature/sensor1", &private_data);
    TEST_ASSERT_EQUAL_INT(0, match1);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
    
    int match2 = mqtt_topic_tree_match(&tree, "home/bedroom/humidity/sensor1", &private_data);
    TEST_ASSERT_EQUAL_INT(0, match2);
    TEST_ASSERT_EQUAL_PTR(callback2, private_data);
}

/* Basic matching tests */
void test_mqtt_topic_tree_match_exact(void) {
    mqtt_topic_tree_subscribe(&tree, "home/bedroom/temperature", callback1);
    
    void *private_data;
    int result = mqtt_topic_tree_match(&tree, "home/bedroom/temperature", &private_data);
    
    TEST_ASSERT_EQUAL_INT(0, result);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
}

void test_mqtt_topic_tree_match_no_match(void) {
    mqtt_topic_tree_subscribe(&tree, "home/bedroom/temperature", callback1);
    
    void *private_data;
    int result = mqtt_topic_tree_match(&tree, "home/bedroom/humidity", &private_data);
    
    TEST_ASSERT_EQUAL_INT(-2, result);
}

void test_mqtt_topic_tree_match_null_params(void) {
    void *private_data;
    int result;
    
    result = mqtt_topic_tree_match(NULL, "home/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(-1, result);
    
    result = mqtt_topic_tree_match(&tree, NULL, &private_data);
    TEST_ASSERT_EQUAL_INT(-1, result);
    
    result = mqtt_topic_tree_match(&tree, "home/temperature", NULL);
    TEST_ASSERT_EQUAL_INT(-1, result);
}

/* Single wildcard matching tests */
void test_mqtt_topic_tree_match_single_wildcard(void) {
    mqtt_topic_tree_subscribe(&tree, "home/+/temperature", callback1);
    
    void *private_data;
    int result1 = mqtt_topic_tree_match(&tree, "home/bedroom/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result1);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
    
    int result2 = mqtt_topic_tree_match(&tree, "home/kitchen/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result2);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
    
    int result3 = mqtt_topic_tree_match(&tree, "home/bedroom/humidity", &private_data);
    TEST_ASSERT_EQUAL_INT(-2, result3);
}

void test_mqtt_topic_tree_match_multiple_single_wildcards(void) {
    mqtt_topic_tree_subscribe(&tree, "+/+/temperature", callback1);
    
    void *private_data;
    int result1 = mqtt_topic_tree_match(&tree, "home/bedroom/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result1);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
    
    int result2 = mqtt_topic_tree_match(&tree, "office/meeting/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result2);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
}

/* Multi-level wildcard matching tests */
void test_mqtt_topic_tree_match_multi_wildcard(void) {
    mqtt_topic_tree_subscribe(&tree, "home/bedroom/#", callback1);
    
    void *private_data;
    int result1 = mqtt_topic_tree_match(&tree, "home/bedroom/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result1);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
    
    int result2 = mqtt_topic_tree_match(&tree, "home/bedroom/temperature/sensor1", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result2);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
    
    int result3 = mqtt_topic_tree_match(&tree, "home/bedroom/humidity/sensor2/calibration", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result3);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
    
    int result4 = mqtt_topic_tree_match(&tree, "home/kitchen/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(-2, result4);
}

void test_mqtt_topic_tree_match_root_multi_wildcard(void) {
    mqtt_topic_tree_subscribe(&tree, "#", callback1);
    
    void *private_data;
    int result1 = mqtt_topic_tree_match(&tree, "home/bedroom/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result1);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
    
    int result2 = mqtt_topic_tree_match(&tree, "anything/at/all", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result2);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
}

/* Complex matching scenarios */
void test_mqtt_topic_tree_match_priority(void) {
    /* More specific matches should take precedence */
    mqtt_topic_tree_subscribe(&tree, "home/+/temperature", callback1);
    mqtt_topic_tree_subscribe(&tree, "home/bedroom/temperature", callback2);
    mqtt_topic_tree_subscribe(&tree, "home/bedroom/#", callback3);
    
    void *private_data;
    
    /* Exact match should win */
    int result1 = mqtt_topic_tree_match(&tree, "home/bedroom/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result1);
    TEST_ASSERT_EQUAL_PTR(callback2, private_data);
    
    /* Single wildcard should match */
    int result2 = mqtt_topic_tree_match(&tree, "home/kitchen/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result2);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
    
    /* Multi-level wildcard should match other paths */
    int result3 = mqtt_topic_tree_match(&tree, "home/bedroom/humidity", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result3);
    TEST_ASSERT_EQUAL_PTR(callback3, private_data);
}

/* Unsubscribe tests */
void test_mqtt_topic_tree_unsubscribe_simple(void) {
    mqtt_topic_tree_subscribe(&tree, "home/temperature", callback1);
    
    void *private_data;
    int result = mqtt_topic_tree_unsubscribe(&tree, "home/temperature", &private_data);
    
    TEST_ASSERT_EQUAL_INT(0, result);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
    
    /* Should no longer match */
    int match_result = mqtt_topic_tree_match(&tree, "home/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(-2, match_result);
}

void test_mqtt_topic_tree_unsubscribe_not_found(void) {
    void *private_data;
    int result = mqtt_topic_tree_unsubscribe(&tree, "nonexistent/topic", &private_data);
    TEST_ASSERT_EQUAL_INT(-1, result);
}

void test_mqtt_topic_tree_unsubscribe_null_params(void) {
    void *private_data;
    int result;
    
    result = mqtt_topic_tree_unsubscribe(NULL, "home/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(-1, result);
    
    result = mqtt_topic_tree_unsubscribe(&tree, NULL, &private_data);
    TEST_ASSERT_EQUAL_INT(-1, result);
}

void test_mqtt_topic_tree_unsubscribe_wildcard(void) {
    mqtt_topic_tree_subscribe(&tree, "home/+/temperature", callback1);
    mqtt_topic_tree_subscribe(&tree, "home/bedroom/#", callback2);
    
    void *private_data;
    
    /* Unsubscribe single wildcard */
    int result1 = mqtt_topic_tree_unsubscribe(&tree, "home/+/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result1);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
    
    /* Should no longer match */
    int match_result1 = mqtt_topic_tree_match(&tree, "home/bedroom/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(0, match_result1);  /* Still matches multi-level wildcard */
    TEST_ASSERT_EQUAL_PTR(callback2, private_data);
    
    /* Unsubscribe multi-level wildcard */
    int result2 = mqtt_topic_tree_unsubscribe(&tree, "home/bedroom/#", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result2);
    TEST_ASSERT_EQUAL_PTR(callback2, private_data);
    
    /* Should no longer match */
    int match_result2 = mqtt_topic_tree_match(&tree, "home/bedroom/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(-2, match_result2);
}

/* Edge cases */
void test_mqtt_topic_tree_empty_segments(void) {
    /* Topics with empty segments (double slashes) */
    int result = mqtt_topic_tree_subscribe(&tree, "home//temperature", callback1);
    TEST_ASSERT_EQUAL_INT(0, result);
    
    void *private_data;
    int match_result = mqtt_topic_tree_match(&tree, "home//temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(0, match_result);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
}

void test_mqtt_topic_tree_single_segment_topics(void) {
    mqtt_topic_tree_subscribe(&tree, "temperature", callback1);
    mqtt_topic_tree_subscribe(&tree, "+", callback2);
    mqtt_topic_tree_subscribe(&tree, "#", callback3);
    
    void *private_data;
    
    /* Exact match should win */
    int result1 = mqtt_topic_tree_match(&tree, "temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result1);
    TEST_ASSERT_EQUAL_PTR(callback1, private_data);
    
    /* Single wildcard should match other single segments */
    int result2 = mqtt_topic_tree_match(&tree, "humidity", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result2);
    TEST_ASSERT_EQUAL_PTR(callback2, private_data);
}

void test_mqtt_topic_tree_double_subscribe(void) {
    void *private_data;

    mqtt_topic_tree_subscribe(&tree, "home/bedroom/temperature", callback1);
    mqtt_topic_tree_subscribe(&tree, "home/bedroom/temperature", callback2);

    int result = mqtt_topic_tree_match(&tree, "home/bedroom/temperature", &private_data);
    TEST_ASSERT_EQUAL_INT(0, result);
    TEST_ASSERT_EQUAL_PTR(callback2, private_data);
}

void test_mqtt_topic_tree_cleanup(void) {
    mqtt_topic_tree_subscribe(&tree, "home/bedroom/temperature", callback1);
    mqtt_topic_tree_subscribe(&tree, "home/kitchen/humidity", callback2);
    
    mqtt_topic_tree_cleanup(&tree);
    TEST_ASSERT_NULL(tree.root);
    
    /* Should be safe to cleanup again */
    mqtt_topic_tree_cleanup(&tree);
    TEST_ASSERT_NULL(tree.root);
}

/* Stress test with many subscriptions */
void test_mqtt_topic_tree_many_subscriptions(void) {
    const int num_subscriptions = 100;
    
    /* Subscribe to many topics */
    for (int i = 0; i < num_subscriptions; i++) {
        char topic[256];
        snprintf(topic, sizeof(topic), "test/topic/%d/data", i);
        int result = mqtt_topic_tree_subscribe(&tree, topic, (void*)(long)(i + 1000));
        TEST_ASSERT_EQUAL_INT(0, result);
    }
    
    /* Verify all subscriptions work */
    for (int i = 0; i < num_subscriptions; i++) {
        char topic[256];
        snprintf(topic, sizeof(topic), "test/topic/%d/data", i);
        void *private_data;
        int result = mqtt_topic_tree_match(&tree, topic, &private_data);
        TEST_ASSERT_EQUAL_INT(0, result);
        TEST_ASSERT_EQUAL_PTR((void*)(long)(i + 1000), private_data);
    }
}

/* Test runner */
int main(void) {
    UNITY_BEGIN();
    
    /* Basic functionality tests */
    RUN_TEST(test_mqtt_topic_tree_init);
    RUN_TEST(test_mqtt_topic_tree_subscribe_simple);
    RUN_TEST(test_mqtt_topic_tree_subscribe_null_params);
    
    /* Wildcard subscription tests */
    RUN_TEST(test_mqtt_topic_tree_subscribe_single_wildcard);
    RUN_TEST(test_mqtt_topic_tree_subscribe_multiple_single_wildcards);
    RUN_TEST(test_mqtt_topic_tree_subscribe_multi_wildcard);
    RUN_TEST(test_mqtt_topic_tree_subscribe_root_multi_wildcard);
    
    /* Compressed node tests */
    RUN_TEST(test_mqtt_topic_tree_compressed_paths);
    
    /* Basic matching tests */
    RUN_TEST(test_mqtt_topic_tree_match_exact);
    RUN_TEST(test_mqtt_topic_tree_match_no_match);
    RUN_TEST(test_mqtt_topic_tree_match_null_params);
    
    /* Wildcard matching tests */
    RUN_TEST(test_mqtt_topic_tree_match_single_wildcard);
    RUN_TEST(test_mqtt_topic_tree_match_multiple_single_wildcards);
    RUN_TEST(test_mqtt_topic_tree_match_multi_wildcard);
    RUN_TEST(test_mqtt_topic_tree_match_root_multi_wildcard);
    
    /* Complex matching scenarios */
    RUN_TEST(test_mqtt_topic_tree_match_priority);
    RUN_TEST(test_mqtt_topic_tree_double_subscribe);

    /* Unsubscribe tests */
    RUN_TEST(test_mqtt_topic_tree_unsubscribe_simple);
    RUN_TEST(test_mqtt_topic_tree_unsubscribe_not_found);
    RUN_TEST(test_mqtt_topic_tree_unsubscribe_null_params);
    RUN_TEST(test_mqtt_topic_tree_unsubscribe_wildcard);
    
    /* Edge cases */
    RUN_TEST(test_mqtt_topic_tree_empty_segments);
    RUN_TEST(test_mqtt_topic_tree_single_segment_topics);
    RUN_TEST(test_mqtt_topic_tree_cleanup);
    
    /* Stress tests */
    RUN_TEST(test_mqtt_topic_tree_many_subscriptions);
    
    return UNITY_END();
}