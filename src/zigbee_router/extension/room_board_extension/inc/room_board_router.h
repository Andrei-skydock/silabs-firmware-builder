/*
 * room_board_router.h
 *
 * Standalone Zigbee router behaviour for the room-board custom board
 */

#ifndef ROOM_BOARD_ROUTER_H
#define ROOM_BOARD_ROUTER_H

#include <stdint.h>
#include "sl_status.h"

/**
 * @brief Set up the steering, button and LED events
 * Called by the Zigbee application framework during initialization
 */
void room_board_router_init(uint8_t init_level);

/**
 * @brief Handle stack status changes
 * @param status The new stack status
 */
void room_board_router_stack_status_cb(sl_status_t status);

#endif // ROOM_BOARD_ROUTER_H
