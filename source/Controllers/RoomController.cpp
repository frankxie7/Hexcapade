#include "RoomController.h"

std::shared_ptr<Room> RoomController::getCurrentRoom(const cugl::Vec2& pos) const {
    for (const auto& room : _rooms) {
        if (room->contains(pos)) return room;
    }
    return nullptr;
}