/* mqtt.c - MQTT client library implementation */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include <libubox/uloop.h>
#include <libubox/ulog.h>
#include <mosquitto.h>

#include "mqtt.h"
#include "topic.h"

/* Internal context structure */
struct mqtt_ctx {
    struct uloop_fd ufd;
    struct uloop_timeout reconnect_timer;
    struct uloop_timeout keepalive_timer;
    
    struct mosquitto *mosq;
    struct mqtt_object *obj;
    struct mqtt_config config;
    
    bool connected;
    bool should_reconnect;
};

/* Per the `mosquitto_loop_misc`, this should be called around 1 a second */
static const int misc_timer = 1000;

/* Global library state */
static bool library_initialized = false;

/* Forward declarations */
static void mqtt_cb(struct uloop_fd *ufd, unsigned int events);
static void mqtt_reconnect_timer_cb(struct uloop_timeout *timeout);
static void mqtt_keepalive_timer_cb(struct uloop_timeout *timeout);
static int mqtt_do_connect(struct mqtt_ctx *ctx);
static void mqtt_do_disconnect(struct mqtt_ctx *ctx);
static void update_uloop_events(struct mqtt_ctx *ctx);

/* Mosquitto callback functions */
static void on_connect(struct mosquitto *mosq, void *userdata, int result) {
    struct mqtt_ctx *ctx = (struct mqtt_ctx *)userdata;
    
    if (result == 0) {
        ULOG_INFO("Connected to MQTT broker successfully\n");
        ctx->connected = true;
        ctx->should_reconnect = true;
        
        /* Cancel reconnect timer if running */
        uloop_timeout_cancel(&ctx->reconnect_timer);
        
        /* Start keepalive timer */
        ctx->keepalive_timer.cb = mqtt_keepalive_timer_cb;
        uloop_timeout_set(&ctx->keepalive_timer, misc_timer);
        
        /* Subscribe to all topics in handlers using radix tree */
        if (ctx->obj && ctx->obj->handlers) {
            for (int i = 0; i < ctx->obj->n_handlers; i++) {               
                /* Subscribe with mosquitto */
                mosquitto_subscribe(mosq, NULL, ctx->obj->handlers[i].topic, 0);
            }
        }
        
        /* Call user connect callback */
        if (ctx->obj && ctx->obj->on_connect) {
            ctx->obj->on_connect(ctx, ctx->obj->priv);
        }
        
    } else {
        ULOG_WARN("Failed to connect to MQTT broker: %s\n", mosquitto_connack_string(result));
        mqtt_do_disconnect(ctx);
        
        /* Call user error callback */
        if (ctx->obj && ctx->obj->on_error) {
            char error_msg[256];
            snprintf(error_msg, sizeof(error_msg), "Connection failed: %s", mosquitto_connack_string(result));
            ctx->obj->on_error(ctx, error_msg, ctx->obj->priv);
        }
    }
}

static void on_disconnect(struct mosquitto *mosq, void *userdata, int result) {
    struct mqtt_ctx *ctx = (struct mqtt_ctx *)userdata;
    
    ULOG_WARN("Disconnected from MQTT broker (code: %d)\n", result);
    ctx->connected = false;
    
    /* Call user disconnect callback */
    if (ctx->obj && ctx->obj->on_disconnect) {
        ctx->obj->on_disconnect(ctx, ctx->obj->priv);
    }
    
    if (result != 0 && ctx->should_reconnect) {
        /* Unexpected disconnection - schedule reconnect */
        mqtt_do_disconnect(ctx);
    }
}

static void on_message(struct mosquitto *mosq, void *userdata, const struct mosquitto_message *message) {
    struct mqtt_ctx *ctx = (struct mqtt_ctx *)userdata;
    struct mqtt_topic_handler *handler = NULL;

    for (int i = 0; i < ctx->obj->n_handlers; i++) {   
        if (mqtt_topic_matches(ctx->obj->handlers[i].topic, message->topic))
            handler = &ctx->obj->handlers[i];
    }

    if (handler == NULL) {
        ULOG_WARN("No handler for topic '%s': %.*s\n", message->topic, message->payloadlen, (char*)message->payload);
        return;
    }

    /* Find matching topic handler */
    if (handler && handler->cb) {
        struct mqtt_message msg = {
            .topic = message->topic,
            .payload = message->payload,
            .payloadlen = message->payloadlen,
            .qos = message->qos,
            .retain = message->retain
        };

        /* Call the topic-specific callback */
        handler->cb(ctx, &msg, handler->priv);
    }
}

static void on_log(struct mosquitto *mosq, void *userdata, int level, const char *str) {
    switch (level) {
        case MOSQ_LOG_ERR:
            ULOG_ERR("Mosquitto ERR: %s\n", str);
            break;
        case MOSQ_LOG_WARNING:
            ULOG_WARN("Mosquitto WARN: %s\n", str);
            break;
        case MOSQ_LOG_INFO:
        case MOSQ_LOG_NOTICE:
            ULOG_INFO("Mosquitto log (%d): %s\n", level, str);
            break;
    }
}

/* Update uloop events based on mosquitto's needs */
static void update_uloop_events(struct mqtt_ctx *ctx) {
    unsigned int events = ULOOP_ERROR_CB;
    
    events |= ULOOP_READ;
    
    if (mosquitto_want_write(ctx->mosq)) {
        events |= ULOOP_WRITE;
    }
    
    if (ctx->ufd.flags != events)
        uloop_fd_add(&ctx->ufd, events);
}

/* uloop file descriptor callback */
static void mqtt_cb(struct uloop_fd *ufd, unsigned int events) {
    struct mqtt_ctx *ctx = container_of(ufd, struct mqtt_ctx, ufd);
    int ret;
    
    if (events & ULOOP_READ) {
        ret = mosquitto_loop_read(ctx->mosq, 1);
        if (ret != MOSQ_ERR_SUCCESS) {
            ULOG_ERR("mosquitto_loop_read failed: %s\n", mosquitto_strerror(ret));
            mqtt_do_disconnect(ctx);
            return;
        }
    }

    if (events & ULOOP_WRITE) {
        ret = mosquitto_loop_write(ctx->mosq, 1);
        if (ret != MOSQ_ERR_SUCCESS) {
            ULOG_ERR("mosquitto_loop_write failed: %s\n", mosquitto_strerror(ret));
            mqtt_do_disconnect(ctx);
            return;
        }
    }
    
    // If anything other than a read or write happened...
    if (events & ~ULOOP_EVENT_MASK) {
        ULOG_ERR("Socket error occurred %d\n", events);
        mqtt_do_disconnect(ctx);
        return;
    }

    /* Check if mosquitto wants to write and update events accordingly */
    update_uloop_events(ctx);
}

/* Reconnection timer callback */
static void mqtt_reconnect_timer_cb(struct uloop_timeout *timeout) {
    struct mqtt_ctx *ctx = container_of(timeout, struct mqtt_ctx, reconnect_timer);
    
    ULOG_INFO("Attempting to reconnect to MQTT broker...\n");
    if (mqtt_do_connect(ctx) == 0) {
        ULOG_INFO("Reconnection initiated\n");
    } else {
        ULOG_ERR("Reconnection failed, will retry in %d seconds\n", ctx->config.reconnect_interval);
        uloop_timeout_set(&ctx->reconnect_timer, ctx->config.reconnect_interval * 1000);
    }
}

/* Keep-alive timer callback */
static void mqtt_keepalive_timer_cb(struct uloop_timeout *timeout) {
    struct mqtt_ctx *ctx = container_of(timeout, struct mqtt_ctx, keepalive_timer);
    
    if (ctx->connected) {
        /* Handle miscellaneous mosquitto processing */
        int ret = mosquitto_loop_misc(ctx->mosq);
        if (ret != MOSQ_ERR_SUCCESS) {
            ULOG_ERR("mosquitto_loop_misc failed: %s\n", mosquitto_strerror(ret));
            mqtt_do_disconnect(ctx);
        } else {
            update_uloop_events(ctx);
            uloop_timeout_set(&ctx->keepalive_timer, misc_timer);
        }
    }
}

/* Internal connect function */
static int mqtt_do_connect(struct mqtt_ctx *ctx) {
    int ret;
    
    /* Create new mosquitto instance if needed */
    if (!ctx->mosq) {
        ctx->mosq = mosquitto_new(ctx->config.client_id, ctx->config.clean_session, ctx);
        if (!ctx->mosq) {
            ULOG_ERR("Failed to create mosquitto instance\n");
            return -1;
        }
        
        /* Set callbacks */
        mosquitto_connect_callback_set(ctx->mosq, on_connect);
        mosquitto_disconnect_callback_set(ctx->mosq, on_disconnect);
        mosquitto_message_callback_set(ctx->mosq, on_message);
        // mosquitto_publish_callback_set(ctx->mosq, on_publish);
        // mosquitto_subscribe_callback_set(ctx->mosq, on_subscribe);
        mosquitto_log_callback_set(ctx->mosq, on_log);
        
        /* Set authentication if provided */
        if (ctx->config.username) {
            mosquitto_username_pw_set(ctx->mosq, ctx->config.username, ctx->config.password);
        }
        
        /* Set TLS if configured */
        if (ctx->config.ca_file || ctx->config.cert_file) {
            ret = mosquitto_tls_set(ctx->mosq, ctx->config.ca_file, NULL,
                                   ctx->config.cert_file, ctx->config.key_file, NULL);
            if (ret != MOSQ_ERR_SUCCESS) {
                ULOG_ERR("Failed to set TLS: %s\n", mosquitto_strerror(ret));
                return -1;
            }
            
            if (ctx->config.tls_insecure) {
                mosquitto_tls_insecure_set(ctx->mosq, true);
            }
        }
    }
    
    /* Connect to broker */
    ret = mosquitto_connect_async(ctx->mosq, ctx->config.host, ctx->config.port, ctx->config.keepalive);
    if (ret != MOSQ_ERR_SUCCESS) {
        ULOG_ERR("mosquitto_connect_async failed: %s\n", mosquitto_strerror(ret));
        return -1;
    }
    
    /* Get socket descriptor and register with uloop */
    int sockfd = mosquitto_socket(ctx->mosq);
    if (sockfd < 0) {
        ULOG_ERR("Failed to get mosquitto socket\n");
        return -1;
    }
    
    ctx->ufd.fd = sockfd;
    ctx->ufd.cb = mqtt_cb;
    update_uloop_events(ctx);
    
    return 0;
}

/* Internal disconnect function */
static void mqtt_do_disconnect(struct mqtt_ctx *ctx) {
    if (ctx->ufd.fd >= 0) {
        uloop_fd_delete(&ctx->ufd);
        ctx->ufd.fd = -1;
    }
    
    uloop_timeout_cancel(&ctx->keepalive_timer);
    ctx->connected = false;
    
    if (ctx->mosq) {
        mosquitto_disconnect(ctx->mosq);
    }
    
    /* Schedule reconnection if enabled */
    if (ctx->should_reconnect) {
        ULOG_INFO("Scheduling reconnection in %d seconds\n", ctx->config.reconnect_interval);
        ctx->reconnect_timer.cb = mqtt_reconnect_timer_cb;
        uloop_timeout_set(&ctx->reconnect_timer, ctx->config.reconnect_interval * 1000);
    }
}

/* Public API implementation */

int mqtt_init(void) {
    if (library_initialized) {
        return 0;
    }
    
    int ret = mosquitto_lib_init();
    if (ret != MOSQ_ERR_SUCCESS) {
        ULOG_ERR("Failed to initialize mosquitto library: %s\n", mosquitto_strerror(ret));
        return -1;
    }
    
    library_initialized = true;
    return 0;
}

void mqtt_cleanup(void) {
    if (library_initialized) {
        mosquitto_lib_cleanup();
        library_initialized = false;
    }
}

struct mqtt_ctx *mqtt_create(const struct mqtt_config *config,
                                        struct mqtt_object *obj) {
    struct mqtt_ctx *ctx;
    
    if (!library_initialized) {
        ULOG_ERR("Library not initialized - call mqtt_init() first\n");
        return NULL;
    }
    
    ctx = calloc(1, sizeof(*ctx));
    if (!ctx) {
        return NULL;
    }
    
    /* Copy configuration */
    ctx->config = *config;
    ctx->config.host = strdup(config->host);
    ctx->config.client_id = strdup(config->client_id);
    if (config->username) ctx->config.username = strdup(config->username);
    if (config->password) ctx->config.password = strdup(config->password);
    if (config->ca_file) ctx->config.ca_file = strdup(config->ca_file);
    if (config->cert_file) ctx->config.cert_file = strdup(config->cert_file);
    if (config->key_file) ctx->config.key_file = strdup(config->key_file);
    
    /* Set defaults */
    if (ctx->config.keepalive <= 0) ctx->config.keepalive = 60;
    if (ctx->config.reconnect_interval <= 0) ctx->config.reconnect_interval = 5;
    
    ctx->obj = obj;
    ctx->ufd.fd = -1;
    ctx->should_reconnect = true;
    
    return ctx;
}

int mqtt_connect(struct mqtt_ctx *ctx) {
    if (!ctx) return -1;
    return mqtt_do_connect(ctx);
}

void mqtt_disconnect(struct mqtt_ctx *ctx) {
    if (!ctx) return;
    
    ctx->should_reconnect = false;
    uloop_timeout_cancel(&ctx->reconnect_timer);
    mqtt_do_disconnect(ctx);
}

void mqtt_free(struct mqtt_ctx *ctx) {
    if (!ctx) return;
    
    mqtt_disconnect(ctx);
    
    if (ctx->mosq) {
        mosquitto_destroy(ctx->mosq);
    }
    
    /* Free configuration strings */
    free((char*)ctx->config.host);
    free((char*)ctx->config.client_id);
    free((char*)ctx->config.username);
    free((char*)ctx->config.password);
    free((char*)ctx->config.ca_file);
    free((char*)ctx->config.cert_file);
    free((char*)ctx->config.key_file);
    
    free(ctx);
}

int mqtt_publish(struct mqtt_ctx *ctx, const char *topic,
                      const void *payload, int payloadlen, int qos, bool retain) {
    if (!ctx || !ctx->connected || !ctx->mosq) {
        return -1;
    }
    
    int ret = mosquitto_publish(ctx->mosq, NULL, topic, payloadlen, payload, qos, retain);
    if (ret != MOSQ_ERR_SUCCESS) {
        ULOG_ERR("mosquitto_publish failed: %s\n", mosquitto_strerror(ret));
        return -1;
    }
    
    /* Update events in case mosquitto wants to write */
    update_uloop_events(ctx);
    
    return 0;
}

int mqtt_unsubscribe(struct mqtt_ctx *ctx, const char *topic) {
    if (!ctx || !ctx->connected || !ctx->mosq) {
        return -1;
    }
    
    /* Unsubscribe from mosquitto */
    int ret = mosquitto_unsubscribe(ctx->mosq, NULL, topic);
    if (ret != MOSQ_ERR_SUCCESS) {
        ULOG_ERR("mosquitto_unsubscribe failed: %s\n", mosquitto_strerror(ret));
        return -1;
    }
    
    return 0;
}

bool mqtt_is_connected(struct mqtt_ctx *ctx) {
    return ctx ? ctx->connected : false;
}

const char *mqtt_get_client_id(struct mqtt_ctx *ctx) {
    return ctx ? ctx->config.client_id : NULL;
}