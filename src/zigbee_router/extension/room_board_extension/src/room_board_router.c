/*
 * room_board_router.c
 *
 * Standalone Zigbee router behaviour for the room-board custom board.
 *
 *  - After boot, when the device is not on a network, network steering starts and is
 *    retried until a network that permits joining is found.
 *  - Releasing the join button starts network steering again. It does nothing while the
 *    device is on a network, so a press never opens the network for joining.
 *  - After the device leaves a network, steering starts again.
 *  - The status LED blinks while the device is not on a network and is on once joined.
 *
 * Modelled on the Simplicity SDK `zigbee_z3_light` sample and on
 * `zbt2_router_callbacks.c` in this repository.
 */

#include "room_board_router.h"

#include "app/framework/include/af.h"
#include "network-steering.h"

#include "sl_button.h"
#include "sl_simple_button_instances.h"
#include "sl_led.h"
#include "sl_simple_led_instances.h"

// Lets the stack restore a stored network before the first steering decision
#define STARTUP_DELAY_MS          1000
#define STEERING_RETRY_DELAY_MS   10000
#define LED_BLINK_INTERVAL_MS     500

static sl_zigbee_af_event_t steering_event;
static sl_zigbee_af_event_t button_event;
static sl_zigbee_af_event_t led_event;

// Starts network steering, but only when the device is on no network at all. On a
// joined device `sl_zigbee_af_network_steering_start` would broadcast a permit-join.
static void start_steering_if_no_network(void)
{
  if (sl_zigbee_af_network_state() != SL_ZIGBEE_NO_NETWORK) {
    return;
  }

  sl_status_t status = sl_zigbee_af_network_steering_start();
  sl_zigbee_app_debug_println("%s network %s: 0x%X", "Join", "start", status);
}

static void steering_event_handler(sl_zigbee_af_event_t *event)
{
  (void)event;
  start_steering_if_no_network();
}

static void button_event_handler(sl_zigbee_af_event_t *event)
{
  (void)event;
  start_steering_if_no_network();
}

static void led_event_handler(sl_zigbee_af_event_t *event)
{
  (void)event;

  if (sl_zigbee_af_network_state() == SL_ZIGBEE_JOINED_NETWORK) {
    sl_led_turn_on(&sl_led_status);
  } else {
    sl_led_toggle(&sl_led_status);
  }

  sl_zigbee_af_event_set_delay_ms(&led_event, LED_BLINK_INTERVAL_MS);
}

void room_board_router_init(uint8_t init_level)
{
  (void)init_level;

  sl_zigbee_af_event_init(&steering_event, steering_event_handler);
  sl_zigbee_af_isr_event_init(&button_event, button_event_handler);
  sl_zigbee_af_event_init(&led_event, led_event_handler);

  sl_zigbee_af_event_set_delay_ms(&steering_event, STARTUP_DELAY_MS);
  sl_zigbee_af_event_set_delay_ms(&led_event, LED_BLINK_INTERVAL_MS);
}

void room_board_router_stack_status_cb(sl_status_t status)
{
  if (status == SL_STATUS_NETWORK_UP) {
    sl_led_turn_on(&sl_led_status);
  } else if (status == SL_STATUS_NETWORK_DOWN) {
    // Left the network, or a join attempt ended: look for a network again
    sl_zigbee_af_event_set_delay_ms(&steering_event, STEERING_RETRY_DELAY_MS);
  }
}

void sl_zigbee_af_network_steering_complete_cb(sl_status_t status,
                                               uint8_t totalBeacons,
                                               uint8_t joinAttempts,
                                               uint8_t finalState)
{
  (void)totalBeacons;
  (void)joinAttempts;
  (void)finalState;

  sl_zigbee_app_debug_println("Network steering complete: 0x%X", status);

  if (status != SL_STATUS_OK) {
    sl_zigbee_af_event_set_delay_ms(&steering_event, STEERING_RETRY_DELAY_MS);
  }
}

// Called from the GPIO interrupt: only an ISR event may be scheduled here
void sl_button_on_change(const sl_button_t *handle)
{
  if (handle == &sl_button_join
      && sl_button_get_state(handle) == SL_SIMPLE_BUTTON_RELEASED) {
    sl_zigbee_af_event_set_active(&button_event);
  }
}
