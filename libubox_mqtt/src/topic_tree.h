#ifndef TOPIC_TREE_H
#define TOPIC_TREE_H

/* Topic Tree structure */
struct topic_tree { struct topic_node *root; };

/**
 * Initialize topic tree
 * @tree: Topic tree to initialize
 * Returns 0 on success, -1 on error
 */
int mqtt_topic_tree_init(struct topic_tree *tree);

/**
 * Cleanup topic tree and free all memory
 * @tree: Topic tree to cleanup
 */
void mqtt_topic_tree_cleanup(struct topic_tree *tree);

/**
 * Subscribe to a topic pattern
 * @tree: Topic tree
 * @topic: Topic pattern (may contain wildcards)
 * @private: Private data to associate with this topic
 * Returns 0 on success, -1 on error
 */
int mqtt_topic_tree_subscribe(struct topic_tree *tree, const char *topic, void *private);

/**
 * Unsubscribe from a topic pattern
 * @tree: Topic tree
 * @topic: Topic pattern to unsubscribe
 * @private: Pointer to hold any associated private data
 * Returns 0 on success, -1 on error
 */
int mqtt_topic_tree_unsubscribe(struct topic_tree *tree, const char *topic, void **private);

/**
 * Find private data associated with a topic
 * @tree: Topic tree
 * @topic: Actual topic (no wildcards)
 * @private: Pointer to hold any associated private data
 * Returns 0 on success, -1 on error, -2 if nothing matched
 */
int mqtt_topic_tree_match(struct topic_tree *tree, const char *topic, void **private);

#endif /* TOPIC_TREE_H */