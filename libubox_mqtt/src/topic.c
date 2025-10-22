#include <stdio.h>
#include <string.h>
#include <stdbool.h>

bool mqtt_topic_matches(const char *pattern, const char *topic) {
    if (!pattern || !topic) {
        return false;
    }
    
    const char *p = pattern;
    const char *t = topic;
    
    while (*p && *t) {
        if (*p == '#') {
            // Multi-level wildcard - matches everything remaining
            // Must be the last character in pattern
            return *(p + 1) == '\0';
        }
        else if (*p == '+') {
            // Single-level wildcard - skip to next '/' in topic
            while (*t && *t != '/') {
                t++;
            }
            // Skip the '+' in pattern
            p++;
            // Both should be at '/' or end of string
            if (*p != *t) {
                return false;
            }
        }
        else if (*p == *t) {
            // Exact character match
            p++;
            t++;
        }
        else {
            // Characters don't match
            return false;
        }
    }
    
    // Check if we've consumed both strings completely
    // Or if pattern ends with '#' wildcard
    return (*p == '\0' && *t == '\0') || (*p == '#' && *(p + 1) == '\0');
}

int mqtt_split_topic(char* topic, char **slots, int slots_len)
{
    char *start, *current;
    int level_count = 0;
    
    if (!topic || !slots || slots_len <= 0) {
        return -1;
    }
    
    start = topic;
    
    // Handle empty topic
    if (*start == '\0') {
        return 0;
    }
    
    // Skip leading slash if present
    if (*start == '/') {
        start++;
    }
    
    current = start;
    
    while (*current != '\0') {
        // Check if we have room for another slot
        if (level_count >= slots_len) {
            return -1;
        }
        
        // Point to start of this level
        slots[level_count] = current;
        
        // Find end of current level and replace '/' with '\0'
        while (*current != '\0' && *current != '/') {
            current++;
        }
        
        if (*current == '/') {
            *current = '\0';  // Null-terminate this level
            current++;        // Move past the null character
        }
        
        level_count++;
    }
    
    return level_count;
}