#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <libubox/avl.h>

#include "topic_tree.h"

/* Node types */
#define NODE_TYPE_SEGMENT 0
#define NODE_TYPE_SINGLE_WILDCARD 1  /* + */
#define NODE_TYPE_MULTI_WILDCARD 2   /* # */
#define NODE_TYPE_COMPRESSED 3       /* Multiple segments compressed */

struct topic_node {
    struct avl_node avl;
    char **segment;       /* Array of segment strings */
    int segment_count;    /* Number of segments in the array */
    void *private;
    struct avl_tree children;
    int node_type;
};

/* Topic node comparison function for AVL tree */
static int topic_node_compare(const void *k1, const void *k2, void *ptr) {
    const char *key1 = (const char *)k1;
    const char *key2 = (const char *)k2;

    // `strcmp` will prioritize shorter strings first (i.e. wildcards)
    // We want to prioritize specific matches over wildcards so just sort
    // backwards
    return strcmp(key2, key1);
}

/* Create a new topic node */
static struct topic_node *create_topic_node(char **segments, int segment_count, int node_type) {
    struct topic_node *node = malloc(sizeof(struct topic_node));
    if (!node) return NULL;

    /* Allocate and copy segments */
    if (segment_count > 0) {
        node->segment = malloc(segment_count * sizeof(char *));
        if (!node->segment) {
            free(node);
            return NULL;
        }
        
        for (int i = 0; i < segment_count; i++) {
            node->segment[i] = segments[i];
            if (!node->segment[i]) {
                /* Free previously allocated segments */
                for (int j = 0; j < i; j++) {
                    free(node->segment[j]);
                }
                free(node->segment);
                free(node);
                return NULL;
            }
        }
    } else {
        node->segment = NULL;
    }
    
    node->segment_count = segment_count;
    node->private = NULL;
    node->node_type = node_type;
    
    /* Initialize AVL tree for children */
    avl_init(&node->children, topic_node_compare, false, NULL);
    
    /* Set AVL key to first segment for lookups */
    if (segment_count > 0) {
        node->avl.key = strdup(node->segment[0]);
    } else {
        node->avl.key = strdup("");
    }
    
    if (!node->avl.key) {
        if (node->segment) {
            for (int i = 0; i < segment_count; i++) {
                free(node->segment[i]);
            }
            free(node->segment);
        }
        free(node);
        return NULL;
    }
    
    return node;
}

/* Free a topic node recursively */
static void free_topic_node(struct topic_node *node) {
    if (!node) return;
    
    if (!avl_is_empty(&node->children)) {
        struct topic_node *child, *tmp;
        avl_for_each_element_safe(&node->children, child, avl, tmp) {
            avl_delete(&node->children, &child->avl);
            free_topic_node(child);
        }
    }
    
    /* Free segments */
    if (node->segment) {
        for (int i = 0; i < node->segment_count; i++) {
            free(node->segment[i]);
        }
        free(node->segment);
    }
    
    free((void*)node->avl.key);
    free(node);
}

/* Split topic into segments */
static char **split_topic(const char *topic, int *count) {
    if (!topic || !count) return NULL;
    
    *count = 0;
    int len = strlen(topic);
    if (len == 0) return NULL;
    
    /* Count segments */
    int segments = 1;
    for (int i = 0; i < len; i++) {
        if (topic[i] == '/') segments++;
    }
    
    char **result = malloc(segments * sizeof(char *));
    if (!result) return NULL;
    
    char *topic_copy = strdup(topic);
    if (!topic_copy) {
        free(result);
        return NULL;
    }
    
    char *token = strtok(topic_copy, "/");
    int i = 0;
    while (token && i < segments) {
        result[i] = strdup(token);
        if (!result[i]) {
            /* Free allocated memory on error */
            for (int j = 0; j < i; j++) {
                free(result[j]);
            }
            free(result);
            free(topic_copy);
            return NULL;
        }
        token = strtok(NULL, "/");
        i++;
    }
    
    *count = i;
    free(topic_copy);
    return result;
}

/* Free split topic array */
static void free_split_topic(char **segments, int count) {
    if (segments) {
        for (int i = 0; i < count; i++) {
            free(segments[i]);
        }
        free(segments);
    }
}

/* Get node type from segment */
static int get_node_type(const char *segment) {
    if (strcmp(segment, "+") == 0) return NODE_TYPE_SINGLE_WILDCARD;
    if (strcmp(segment, "#") == 0) return NODE_TYPE_MULTI_WILDCARD;
    return NODE_TYPE_SEGMENT;
}

/* Create a subset of segments from start to end (inclusive) */
static char **extract_segments(char **segments, int start, int end, int *out_count) {
    if (start > end || start < 0) {
        *out_count = 0;
        return NULL;
    }
    
    int count = end - start + 1;
    char **result = malloc(count * sizeof(char *));
    if (!result) {
        *out_count = 0;
        return NULL;
    }
    
    for (int i = 0; i < count; i++) {
        result[i] = strdup(segments[start + i]);
        if (!result[i]) {
            for (int j = 0; j < i; j++) {
                free(result[j]);
            }
            free(result);
            *out_count = 0;
            return NULL;
        }
    }
    
    *out_count = count;
    return result;
}

/* Check if node segments match topic segments starting at segment_start */
static int segments_prefix_match(struct topic_node *node, char **segments, int segment_start, int total_segments, int *matched_segments) {
    *matched_segments = 0;
    
    if (!node->segment || node->segment_count == 0) return 0;
    
    int i;
    for (i = 0; i < node->segment_count && (segment_start + i) < total_segments; i++) {
        if (strcmp(node->segment[i], segments[segment_start + i]) != 0) {
            break;
        }
        (*matched_segments)++;
    }
    
    return (*matched_segments == node->segment_count) ? 1 : 0; /* Full match */
}

/* Split a compressed node if needed */
static struct topic_node *split_compressed_node(struct topic_node *node, int split_point) {
    if (node->node_type != NODE_TYPE_COMPRESSED || split_point >= node->segment_count) {
        return node;
    }
    
    /* Create new node for the remaining segments */
    int remaining_count;
    char **remaining_segments = extract_segments(node->segment, split_point, node->segment_count - 1, &remaining_count);
    if (!remaining_segments) return node;
    
    struct topic_node *new_node = create_topic_node(remaining_segments, remaining_count,
                                                     remaining_count > 1 ? NODE_TYPE_COMPRESSED : NODE_TYPE_SEGMENT);
    
    /* Free temporary segments array (contents are now owned by new_node) */
    free(remaining_segments);
    
    if (!new_node) return node;
    
    /* Move private data and children to new node */
    new_node->private = node->private;
    new_node->children = node->children;
    node->private = NULL;
    avl_init(&node->children, topic_node_compare, false, NULL);
    
    /* Insert new node as child */
    avl_insert(&node->children, &new_node->avl);
    
    /* Update current node to contain only the prefix segments */
    char **new_segments = extract_segments(node->segment, 0, split_point - 1, &split_point);
    if (new_segments) {
        /* Free old segments */
        for (int i = 0; i < node->segment_count; i++) {
            free(node->segment[i]);
        }
        free(node->segment);
        
        node->segment = new_segments;
        node->segment_count = split_point;
        node->node_type = split_point > 1 ? NODE_TYPE_COMPRESSED : NODE_TYPE_SEGMENT;
        
        /* Update AVL key */
        free((void*)node->avl.key);
        node->avl.key = strdup(node->segment[0]);
    }
    
    return node;
}

/* Initialize topic tree */
int mqtt_topic_tree_init(struct topic_tree *tree) {
    if (!tree) return -1;
    tree->root = NULL;
    return 0;
}

/* Subscribe to a topic pattern */
int mqtt_topic_tree_subscribe(struct topic_tree *tree, const char *topic, void *private) {
    if (!tree || !topic) return -1;
    
    int segment_count;
    char **segments = split_topic(topic, &segment_count);
    if (!segments) return -1;
    
    /* Initialize root if needed */
    if (!tree->root) {
        char *empty_segment = strdup("");
        if (!empty_segment) {
            free_split_topic(segments, segment_count);
            return -1;
        }
        char **root_segments = malloc(sizeof(char *));
        if (!root_segments) {
            free(empty_segment);
            free_split_topic(segments, segment_count);
            return -1;
        }
        root_segments[0] = empty_segment;
        
        tree->root = create_topic_node(root_segments, 1, NODE_TYPE_SEGMENT);
        free(root_segments); /* Contents now owned by node */
        
        if (!tree->root) {
            free_split_topic(segments, segment_count);
            return -1;
        }
    }
    
    struct topic_node *current = tree->root;
    int segment_idx = 0;
    
    /* Traverse/create path */
    while (segment_idx < segment_count) {
        /* Check if current segment is a wildcard */
        int current_type = get_node_type(segments[segment_idx]);
        if (current_type != NODE_TYPE_SEGMENT) {
            /* Handle wildcard - create single node */
            struct avl_node *avl_node = avl_find(&current->children, segments[segment_idx]);
            struct topic_node *child;
            
            if (avl_node) {
                child = container_of(avl_node, struct topic_node, avl);
            } else {
                char *wildcard_segment = strdup(segments[segment_idx]);
                if (!wildcard_segment) {
                    free_split_topic(segments, segment_count);
                    return -1;
                }
                char **wildcard_segments = malloc(sizeof(char *));
                if (!wildcard_segments) {
                    free(wildcard_segment);
                    free_split_topic(segments, segment_count);
                    return -1;
                }
                wildcard_segments[0] = wildcard_segment;
                
                child = create_topic_node(wildcard_segments, 1, current_type);
                free(wildcard_segments); /* Contents now owned by node */
                
                if (!child) {
                    free_split_topic(segments, segment_count);
                    return -1;
                }
                avl_insert(&current->children, &child->avl);
            }
            
            current = child;
            segment_idx++;
            
            if (current_type == NODE_TYPE_MULTI_WILDCARD) {
                break; /* # consumes all remaining segments */
            }
        } else {
            /* Look for existing node that might match */
            struct avl_node *avl_node = avl_find(&current->children, segments[segment_idx]);
            struct topic_node *child = NULL;
            
            if (avl_node) {
                child = container_of(avl_node, struct topic_node, avl);
                
                if (child->node_type == NODE_TYPE_COMPRESSED) {
                    /* Check if we need to split the compressed node */
                    int matched_segments;
                    if (segments_prefix_match(child, segments, segment_idx, segment_count, &matched_segments)) {
                        /* Full match - continue with this node */
                        segment_idx += child->segment_count;
                        current = child;
                        continue;
                    } else if (matched_segments > 0) {
                        /* Partial match - split the node */
                        child = split_compressed_node(child, matched_segments);
                        segment_idx += matched_segments;
                        current = child;
                        continue;
                    }
                    /* No match - fall through to create new node */
                } else if (child->node_type == NODE_TYPE_SEGMENT) {
                    /* Exact segment match */
                    if (child->segment_count == 1 && strcmp(child->segment[0], segments[segment_idx]) == 0) {
                        current = child;
                        segment_idx++;
                        continue;
                    }
                }
            }
            
            /* No matching child found - create compressed node for remaining segments */
            int start_idx = segment_idx;
            int end_idx = segment_idx;
            
            /* Find how many consecutive non-wildcard segments we can compress */
            while (end_idx < segment_count && get_node_type(segments[end_idx]) == NODE_TYPE_SEGMENT) {
                end_idx++;
            }
            end_idx--; /* Last valid segment */
            
            int compressed_count;
            char **compressed_segments = extract_segments(segments, start_idx, end_idx, &compressed_count);
            if (!compressed_segments) {
                free_split_topic(segments, segment_count);
                return -1;
            }
            
            int node_type = (compressed_count > 1) ? NODE_TYPE_COMPRESSED : NODE_TYPE_SEGMENT;
            child = create_topic_node(compressed_segments, compressed_count, node_type);
            free(compressed_segments); /* Contents now owned by node */
            
            if (!child) {
                free_split_topic(segments, segment_count);
                return -1;
            }
            
            avl_insert(&current->children, &child->avl);
            current = child;
            segment_idx = end_idx + 1;
        }
    }
    
    /* Set private data */
    current->private = private;
    
    free_split_topic(segments, segment_count);
    return 0;
}

/* Check if a node has any children or private data */
static bool node_is_empty(struct topic_node *node) {
    return !node->private && avl_is_empty(&node->children);
}

/* Remove empty nodes recursively */
static bool cleanup_empty_nodes(struct topic_node *node, struct topic_node *parent) {
    if (node_is_empty(node) && parent) {
        avl_delete(&parent->children, &node->avl);
        free_topic_node(node);
        return true;
    }
    return false;
}

/* Unsubscribe from a topic pattern */
int mqtt_topic_tree_unsubscribe(struct topic_tree *tree, const char *topic, void **private) {
    if (!tree || !topic || !tree->root) return -1;
    
    int segment_count;
    char **segments = split_topic(topic, &segment_count);
    if (!segments) return -1;
    
    struct topic_node *path[segment_count + 1];
    struct topic_node *current = tree->root;
    path[0] = current;
    int path_len = 1;
    int segment_idx = 0;
    
    /* Find the node */
    while (segment_idx < segment_count) {
        struct avl_node *avl_node = avl_find(&current->children, segments[segment_idx]);
        if (!avl_node) {
            free_split_topic(segments, segment_count);
            return -1; /* Path not found */
        }
        
        current = container_of(avl_node, struct topic_node, avl);
        path[path_len++] = current;
        
        if (current->node_type == NODE_TYPE_COMPRESSED) {
            int matched_segments;
            if (!segments_prefix_match(current, segments, segment_idx, segment_count, &matched_segments)) {
                free_split_topic(segments, segment_count);
                return -1; /* Path doesn't match */
            }
            segment_idx += current->segment_count;
        } else {
            segment_idx++;
            if (current->node_type == NODE_TYPE_MULTI_WILDCARD) {
                break;
            }
        }
    }
    
    /* Return private data if requested */
    if (private) {
        *private = current->private;
    }
    
    /* Clear private data */
    current->private = NULL;
    
    /* Clean up empty nodes from leaf to root */
    for (int i = path_len - 1; i > 0; i--) {
        if (cleanup_empty_nodes(path[i], path[i-1])) {
            continue;
        } else {
            break;
        }
    }
    
    free_split_topic(segments, segment_count);
    return 0;
}

/* Recursive matching function */
static int match_recursive(struct topic_node *node, char **topic_segments, int segment_idx, 
                          int total_segments, void **private) {
    if (!node) return -2;
    
    /* If we've consumed all topic segments */
    if (segment_idx >= total_segments) {
        if (node->private) {
            *private = node->private;
            return 0;
        }
        return -2;
    }
    
    /* Try each child */
    struct topic_node *child;
    avl_for_each_element(&node->children, child, avl) {
        if (child->node_type == NODE_TYPE_SINGLE_WILDCARD) {
            /* + matches exactly one segment */
            int result = match_recursive(child, topic_segments, segment_idx + 1, total_segments, private);
            if (result == 0) return 0;
        } else if (child->node_type == NODE_TYPE_MULTI_WILDCARD) {
            /* # matches all remaining segments */
            if (child->private) {
                *private = child->private;
                return 0;
            }
        } else if (child->node_type == NODE_TYPE_COMPRESSED) {
            /* Check if compressed segments match */
            int matched_segments;
            if (segments_prefix_match(child, topic_segments, segment_idx, total_segments, &matched_segments)) {
                int result = match_recursive(child, topic_segments, segment_idx + child->segment_count, total_segments, private);
                if (result == 0) return 0;
            }
        } else if (child->node_type == NODE_TYPE_SEGMENT) {
            /* Exact segment match */
            if (child->segment_count == 1 && strcmp(child->segment[0], topic_segments[segment_idx]) == 0) {
                int result = match_recursive(child, topic_segments, segment_idx + 1, total_segments, private);
                if (result == 0) return 0;
            }
        }
    }
    
    return -2;
}

/* Find private data associated with a topic */
int mqtt_topic_tree_match(struct topic_tree *tree, const char *topic, void **private) {
    if (!tree || !topic || !private || !tree->root) return -1;
    
    *private = NULL;
    
    int segment_count;
    char **segments = split_topic(topic, &segment_count);
    if (!segments) return -1;
    
    int result = match_recursive(tree->root, segments, 0, segment_count, private);
    
    free_split_topic(segments, segment_count);
    return result;
}

/* Cleanup topic tree */
void mqtt_topic_tree_cleanup(struct topic_tree *tree) {
    if (tree && tree->root) {
        free_topic_node(tree->root);
        tree->root = NULL;
    }
}