#include "Room.h"


Room::Room(cugl::Vec2 tlc, RoomModifier m, float w, float h){
    _topLeftCornerPos = tlc;
    _dimens = cugl::Size(w, h);
    _modifier = m;
}

bool Room::contains(const cugl::Vec2& pos) const {
    float left = _topLeftCornerPos.x;
    float right = _topLeftCornerPos.x + _dimens.width;
    float top = _topLeftCornerPos.y;
    float bottom = _topLeftCornerPos.y - _dimens.height;
    return pos.x >= left && pos.x <= right &&pos.y >= bottom && pos.y <= top;
}
