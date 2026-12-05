#ifndef COMMAND_HANDLER_H
#define COMMAND_HANDLER_H

#include <stdbool.h>
#include <stdint.h>
#include <pthread.h>

#include "protocol.h"
#include "room.h"

bool handle_command(int connfd, uint64_t session_id, const Command *command, RoomManager *room_manager, pthread_mutex_t *room_mutex);

#endif