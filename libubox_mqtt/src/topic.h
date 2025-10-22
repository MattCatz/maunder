#include <stdbool.h>

/**
 * Check if an MQTT topic matches a wildcard pattern
 * 
 * MQTT wildcard rules:
 * - '+' matches exactly one topic level
 * - '#' matches zero or more topic levels (must be last character)
 * - Topic levels are separated by '/'
 * 
 * @param pattern The wildcard pattern (e.g., "home/+/temperature", "sensors/#")
 * @param topic The topic to match against (e.g., "home/kitchen/temperature")
 * @return true if topic matches pattern, false otherwise
 */
bool mqtt_topic_matches(const char *pattern, const char *topic) __attribute__((nonnull));

/**
 * Split an MQTT topic into individual levels by replacing '/' with null terminators.
 * 
 * This function parses an MQTT topic string and splits it into individual topic levels.
 * The original topic string is modified in-place by replacing '/' characters with null
 * terminators ('\0'). The slots array is populated with pointers to each level within
 * the modified topic string.
 *
 * @param topic     Mutable topic string to be split (will be modified)
 * @param slots     Array of char* to store pointers to each topic level
 * @param slots_len Maximum number of slots available in the slots array
 *
 * @return Number of topic levels found on success, -1 on error
 *
 */
int mqtt_split_topic(char* topic, char **slots, int slots_len) __attribute__((nonnull));