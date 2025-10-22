/* example.c - Example usage of mqtt library */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <time.h>

#include <libubox/uloop.h>
#include "mqtt.h"

/* Global context for signal handling */
static struct mqtt_ctx *g_mqtt_ctx = NULL;

/* Example application state */
struct app_context {
    int message_count;
    struct uloop_timeout publish_timer;
};

static struct app_context app_ctx = {0};

/* Topic handler callbacks */
static void handle_system_status(struct mqtt_ctx *ctx, struct mqtt_message *msg, void *priv) {
    printf("System status update: %.*s\n", msg->payloadlen, (char*)msg->payload);
    
    /* Example: Parse JSON status and take action */
    if (strncmp(msg->payload, "critical", 8) == 0) {
        printf("Critical system status detected!\n");
        /* Could trigger alerts, logging, etc. */
    }
}

static void handle_sensor_data(struct mqtt_ctx *ctx, struct mqtt_message *msg, void *priv) {
    struct app_context *app = (struct app_context *)priv;
    
    printf("Sensor data from %s: %.*s\n", msg->topic, msg->payloadlen, (char*)msg->payload);
    
    app->message_count++;
    
    /* Example: Parse sensor data and store/forward it */
    if (strstr(msg->topic, "/temperature")) {
        float temp = atof((char*)msg->payload);
        if (temp > 30.0) {
            printf("High temperature alert: %.1f°C\n", temp);
            
            /* Publish alert */
            const char *alert = "Temperature too high!";
            mqtt_publish(ctx, "alerts/temperature", alert, strlen(alert), 1, false);
        }
    }
}

static void handle_commands(struct mqtt_ctx *ctx, struct mqtt_message *msg, void *priv) {
    printf("Received command: %.*s\n", msg->payloadlen, (char*)msg->payload);
    
    /* Example command processing */
    if (strncmp(msg->payload, "restart", 7) == 0) {
        printf("Restart command received - would restart service here\n");
        
        /* Send acknowledgment */
        const char *ack = "Restart command acknowledged";
        mqtt_publish(ctx, "device/ack", ack, strlen(ack), 1, false);
        
    } else if (strncmp(msg->payload, "status", 6) == 0) {
        /* Send status response */
        char status[256];
        snprintf(status, sizeof(status), 
                "Status: Connected, Messages processed: %d", app_ctx.message_count);
        mqtt_publish(ctx, "device/status", status, strlen(status), 0, true);
        
    } else {
        printf("Unknown command: %.*s\n", msg->payloadlen, (char*)msg->payload);
    }
}

static void handle_wildcard_logs(struct mqtt_ctx *ctx, struct mqtt_message *msg, void *priv) {
    printf("Log message from %s: %.*s\n", msg->topic, msg->payloadlen, (char*)msg->payload);
    
    /* Example: Forward logs to syslog or external logging system */
    /* syslog(LOG_INFO, "MQTT Log [%s]: %.*s", msg->topic, msg->payloadlen, (char*)msg->payload); */
}

/* Connection event callbacks */
static void on_mqtt_connect(struct mqtt_ctx *ctx, void *priv) {
    printf("MQTT client connected successfully!\n");
    
    /* Publish initial status */
    const char *status = "Device online";
    mqtt_publish(ctx, "device/status", status, strlen(status), 1, true);
    
    /* Subscribe to additional runtime topics if needed */
    // mqtt_subscribe(ctx, "config/update", 1);
}

static void on_mqtt_disconnect(struct mqtt_ctx *ctx, void *priv) {
    printf("MQTT client disconnected\n");
    
    /* Could pause certain operations, cache messages, etc. */
    struct app_context *app = (struct app_context *)priv;
    uloop_timeout_cancel(&app->publish_timer);
}

static void on_mqtt_error(struct mqtt_ctx *ctx, const char *error, void *priv) {
    printf("MQTT error: %s\n", error);    
}

/* Periodic publish timer */
static void publish_timer_cb(struct uloop_timeout *timeout) {
    struct app_context *app = container_of(timeout, struct app_context, publish_timer);
    
    if (mqtt_is_connected(g_mqtt_ctx)) {
        /* Publish periodic heartbeat */
        char heartbeat[128];
        snprintf(heartbeat, sizeof(heartbeat), 
                "Heartbeat from %s - uptime: %ld seconds", 
                mqtt_get_client_id(g_mqtt_ctx), time(NULL));
        
        mqtt_publish(g_mqtt_ctx, "device/heartbeat", 
                          heartbeat, strlen(heartbeat), 0, false);
        
        /* Publish some fake sensor data */
        char sensor_data[64];
        float temp = 20.0 + (rand() % 200) / 10.0; /* Random temp 20.0-40.0 */
        snprintf(sensor_data, sizeof(sensor_data), "%.1f", temp);
        
        mqtt_publish(g_mqtt_ctx, "sensors/room1/temperature", 
                          sensor_data, strlen(sensor_data), 0, false);
    }
    
    /* Reschedule timer */
    uloop_timeout_set(timeout, 10000); /* Every 10 seconds */
}

/* Signal handler for clean shutdown */
static void signal_handler(int sig) {
    printf("\nReceived signal %d, shutting down...\n", sig);
    uloop_end();
}

/* Define topic handlers - similar to ubus methods */
static struct mqtt_topic_handler device_handlers[] = {
    MQTT_TOPIC_HANDLER("system/status", handle_system_status),
    MQTT_TOPIC_HANDLER_PRIV("sensor/+/+", handle_sensor_data, &app_ctx),
    MQTT_TOPIC_HANDLER_PRIV("device/command", handle_commands, &app_ctx),
    MQTT_TOPIC_HANDLER("#", handle_wildcard_logs),
};

/* Define MQTT object - similar to ubus_object */
static struct mqtt_object device_object = MQTT_OBJECT(
    "device_controller",                    /* Object name */
    device_handlers,                        /* Topic handlers array */
    on_mqtt_connect,                        /* Connect callback */
    on_mqtt_disconnect,                     /* Disconnect callback */
    on_mqtt_error,                          /* Error callback */
    &app_ctx                               /* Private data */
);

int main(int argc, char *argv[]) {
    struct mqtt_config config = {0};
    
    /* Parse command line arguments */
    if (argc < 4) {
        printf("Usage: %s <broker_host> <broker_port> <client_id> [username] [password]\n", argv[0]);
        printf("\nExample:\n");
        printf("  %s localhost 1883 my_device\n", argv[0]);
        printf("  %s broker.example.com 8883 my_device user pass\n", argv[0]);
        return 1;
    }
    
    /* Configure connection */
    config.host = argv[1];
    config.port = atoi(argv[2]);
    config.client_id = argv[3];
    config.keepalive = 60;
    config.reconnect_interval = 5;
    config.clean_session = true;
    
    /* Set authentication if provided */
    if (argc >= 6) {
        config.username = argv[4];
        config.password = argv[5];
    }
    
    /* Example SSL/TLS configuration */
    if (config.port == 8883) {
        config.ca_file = "/etc/ssl/certs/ca-certificates.crt";
        /* config.cert_file = "/path/to/client.crt"; */
        /* config.key_file = "/path/to/client.key"; */
        /* config.tls_insecure = false; */
    }
    
    /* Initialize uloop and MQTT library */
    uloop_init();
    
    if (mqtt_init() != 0) {
        printf("Failed to initialize MQTT library\n");
        return 1;
    }
    
    /* Create MQTT client */
    g_mqtt_ctx = mqtt_create(&config, &device_object);
    if (!g_mqtt_ctx) {
        printf("Failed to create MQTT client\n");
        mqtt_cleanup();
        return 1;
    }
    
    /* Connect to broker */
    if (mqtt_connect(g_mqtt_ctx) != 0) {
        printf("Failed to connect to MQTT broker\n");
        mqtt_free(g_mqtt_ctx);
        mqtt_cleanup();
        return 1;
    }
    
    /* Set up periodic publish timer */
    app_ctx.publish_timer.cb = publish_timer_cb;
    uloop_timeout_set(&app_ctx.publish_timer, 5000); /* Start after 5 seconds */
    
    /* Set up signal handlers for clean shutdown */
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    printf("MQTT client started with ID: %s\n", config.client_id);
    printf("Subscribed topics:\n");
    for (int i = 0; i < device_object.n_handlers; i++) {
        printf("  - %s\n", device_handlers[i].topic);
    }
    printf("\nPress Ctrl+C to exit.\n\n");
    
    /* Run the event loop */
    uloop_run();
    
    /* Cleanup */
    printf("Cleaning up...\n");
    uloop_timeout_cancel(&app_ctx.publish_timer);
    
    /* Publish offline status before disconnecting */
    if (mqtt_is_connected(g_mqtt_ctx)) {
        const char *offline = "Device offline";
        mqtt_publish(g_mqtt_ctx, "device/status", offline, strlen(offline), 1, true);
        usleep(100000); /* Give time for message to be sent */
    }
    
    mqtt_free(g_mqtt_ctx);
    mqtt_cleanup();
    uloop_done();
    
    return 0;
}