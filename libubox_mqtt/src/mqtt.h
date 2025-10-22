/* mqtt.h - MQTT client library with uloop integration */

#ifndef _MQTT_ULOOP_H
#define _MQTT_ULOOP_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

struct mqtt_ctx;
struct mqtt_topic_handler;
struct mqtt_message;

/* MQTT message structure */
struct mqtt_message {
    const char *topic;
    const void *payload;
    int payloadlen;
    int qos;
    bool retain;
};

/* Topic handler callback function type */
typedef void (*mqtt_topic_callback_t)(struct mqtt_ctx *ctx, 
                                      struct mqtt_message *msg, 
                                      void *priv);

/* Topic handler structure - similar to ubus_method */
struct mqtt_topic_handler {
    const char *topic;          /* Topic pattern (supports wildcards) */
    mqtt_topic_callback_t cb;   /* Callback function */
    void *priv;                 /* Private data for callback */
};

/* MQTT object structure - similar to ubus_object */
struct mqtt_object {
    const char *name;                           /* Object name for debugging */
    struct mqtt_topic_handler *handlers;       /* Array of topic handlers */
    int n_handlers;                            /* Number of handlers */
    
    /* Optional callbacks */
    void (*on_connect)(struct mqtt_ctx *ctx, void *priv);
    void (*on_disconnect)(struct mqtt_ctx *ctx, void *priv);
    void (*on_error)(struct mqtt_ctx *ctx, const char *error, void *priv);
    
    void *priv;                                /* Private data */
};

/* Connection configuration */
struct mqtt_config {
    const char *host;
    int port;
    const char *client_id;
    const char *username;
    const char *password;
    
    /* Optional settings */
    int keepalive;              /* Keep-alive interval (default: 60) */
    int reconnect_interval;     /* Reconnect interval in seconds (default: 5) */
    bool clean_session;         /* Clean session flag (default: true) */
    
    /* SSL/TLS settings */
    const char *ca_file;
    const char *cert_file;
    const char *key_file;
    bool tls_insecure;          /* Skip certificate verification */
};

/* Library API functions */

/**
 * Initialize the MQTT uloop library
 * Returns 0 on success, -1 on error
 */
int mqtt_init(void);

/**
 * Cleanup the MQTT uloop library
 */
void mqtt_cleanup(void);

/**
 * Create a new MQTT client context
 * @config: Connection configuration
 * @obj: MQTT object with topic handlers
 * Returns context pointer on success, NULL on error
 */
struct mqtt_ctx *mqtt_create(const struct mqtt_config *config,
                                         struct mqtt_object *obj);

/**
 * Connect to MQTT broker
 * @ctx: MQTT context
 * Returns 0 on success, -1 on error
 */
int mqtt_connect(struct mqtt_ctx *ctx);

/**
 * Disconnect from MQTT broker
 * @ctx: MQTT context
 */
void mqtt_disconnect(struct mqtt_ctx *ctx);

/**
 * Destroy MQTT context and cleanup resources
 * @ctx: MQTT context
 */
void mqtt_free(struct mqtt_ctx *ctx);

/**
 * Publish a message
 * @ctx: MQTT context
 * @topic: Topic to publish to
 * @payload: Message payload
 * @payloadlen: Payload length
 * @qos: Quality of service (0, 1, or 2)
 * @retain: Retain flag
 * Returns 0 on success, -1 on error
 */
int mqtt_publish(struct mqtt_ctx *ctx, const char *topic,
                      const void *payload, int payloadlen, int qos, bool retain);

/**
 * Subscribe to topics with handler (adds to radix tree)
 * @ctx: MQTT context
 * @topic: Topic to subscribe to
 * @qos: Quality of service
 * @handler: Handler to disbatch to
 * Returns 0 on success, -1 on error
 */
int mqtt_subscribe(struct mqtt_ctx *ctx, const char *topic, 
                                     int qos, struct mqtt_topic_handler *handler);

/**
 * Unsubscribe from topics
 * @ctx: MQTT context
 * @topic: Topic to unsubscribe from
 * Returns 0 on success, -1 on error
 */
int mqtt_unsubscribe(struct mqtt_ctx *ctx, const char *topic);

/**
 * Check if client is connected
 * @ctx: MQTT context
 * Returns true if connected, false otherwise
 */
bool mqtt_is_connected(struct mqtt_ctx *ctx);

/**
 * Get client ID
 * @ctx: MQTT context
 * Returns client ID string
 */
const char *mqtt_get_client_id(struct mqtt_ctx *ctx);

/* Utility macros for defining topic handlers */
#define MQTT_TOPIC_HANDLER(_topic, _cb) \
    { .topic = _topic, .cb = _cb, .priv = NULL }

#define MQTT_TOPIC_HANDLER_PRIV(_topic, _cb, _priv) \
    { .topic = _topic, .cb = _cb, .priv = _priv }

/* Macro to calculate number of handlers */
#define MQTT_HANDLERS_COUNT(handlers) \
    (sizeof(handlers) / sizeof((handlers)[0]))

/* Helper macro to define an MQTT object */
#define MQTT_OBJECT(_name, _handlers, _connect_cb, _disconnect_cb, _error_cb, _priv) \
    { \
        .name = _name, \
        .handlers = _handlers, \
        .n_handlers = MQTT_HANDLERS_COUNT(_handlers), \
        .on_connect = _connect_cb, \
        .on_disconnect = _disconnect_cb, \
        .on_error = _error_cb, \
        .priv = _priv \
    }

#endif /* _MQTT_ULOOP_H */