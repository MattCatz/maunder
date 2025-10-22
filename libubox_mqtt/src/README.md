# MQTT uloop Library

A C library that integrates MQTT messaging with OpenWrt's uloop event system, providing a ubus-like interface for MQTT communication.

## Architecture

The library follows the ubus pattern with these key components:

- **Topic Handlers**: Similar to ubus methods, these define callbacks for specific MQTT topics
- **MQTT Objects**: Similar to ubus objects, these group related topic handlers together
- **Event Integration**: Full integration with uloop's file descriptor and timer events
- **Automatic Management**: Handles connection state, keep-alive, and reconnection automatically

## Quick Start

### 1. Define Topic Handlers

```c
static void handle_sensor_data(struct mqtt_ctx *ctx, 
                              struct mqtt_message *msg, void *priv) {
    printf("Sensor: %s = %.*s\n", msg->topic, 
           msg->payloadlen, (char*)msg->payload);
}

static void handle_commands(struct mqtt_ctx *ctx,
                           struct mqtt_message *msg, void *priv) {
    if (strncmp(msg->payload, "restart", 7) == 0) {
        printf("Restart command received\n");
        // Handle restart logic
    }
}
```

### 2. Create Topic Handler Array

```c
static struct mqtt_topic_handler device_handlers[] = {
    MQTT_TOPIC_HANDLER("sensors/+/data", handle_sensor_data),
    MQTT_TOPIC_HANDLER("device/command", handle_commands),
    MQTT_TOPIC_HANDLER("logs/#", handle_logs),
};
```

### 3. Define MQTT Object

```c
static struct mqtt_object device_object = MQTT_OBJECT(
    "device_controller",          // Object name
    device_handlers,              // Handler array
    on_connect_callback,          // Connect callback (optional)
    on_disconnect_callback,       // Disconnect callback (optional)
    on_error_callback,           // Error callback (optional)
    &my_app_context              // Private data (optional)
);
```

### 4. Initialize and Connect

```c
int main() {
    // Initialize uloop and MQTT library
    uloop_init();
    mqtt_init();
    
    // Configure connection
    struct mqtt_config config = {
        .host = "localhost",
        .port = 1883,
        .client_id = "my_device",
        .keepalive = 60,
        .reconnect_interval = 5,
        .clean_session = true
    };
    
    // Create and connect
    struct mqtt_ctx *ctx = mqtt_create(&config, &device_object);
    mqtt_connect(ctx);
    
    // Run event loop
    uloop_run();
    
    // Cleanup
    mqtt_free(ctx);
    mqtt_cleanup();
    uloop_done();
    
    return 0;
}
```

## Examples

### Basic Sensor Monitor

```c
static void handle_temperature(struct mqtt_ctx *ctx, 
                              struct mqtt_message *msg, void *priv) {
    float temp = atof((char*)msg->payload);
    if (temp > 30.0) {
        const char *alert = "High temperature alert!";
        mqtt_publish(ctx, "alerts/temperature", 
                          alert, strlen(alert), 1, false);
    }
}

static struct mqtt_topic_handler handlers[] = {
    MQTT_TOPIC_HANDLER("sensors/+/temperature", handle_temperature),
};
```

### Command Handler with Acknowledgment

```c
static void handle_system_command(struct mqtt_ctx *ctx,
                                 struct mqtt_message *msg, void *priv) {
    char response[256];
    
    if (strncmp(msg->payload, "status", 6) == 0) {
        snprintf(response, sizeof(response), "System OK - Load: %.2f", get_load_average());
        mqtt_publish(ctx, "system/response", response, strlen(response), 1, false);
    }
}
```

### Periodic Publishing

```c
static void publish_timer_cb(struct uloop_timeout *timeout) {
    // Get sensor reading
    float temp = read_temperature();
    char data[32];
    snprintf(data, sizeof(data), "%.1f", temp);
    
    // Publish data
    mqtt_publish(g_mqtt_ctx, "sensors/cpu/temperature", 
                      data, strlen(data), 0, false);
    
    // Reschedule
    uloop_timeout_set(timeout, 30000);  // Every 30 seconds
}
```
