//
//  StaticMap.h
//  tech_final
//
//  Created by Serena Duncan on 3/25/26.
//

#ifndef __TD_STATIC_MAP_H__
#define __TD_STATIC_MAP_H__
#include <cugl/cugl.h>
#include "../Controllers/NetworkController.h"
#include "LevelLoader.h"

using namespace std;
using namespace cugl;

class StaticMap {
private:
    std::vector<cugl::Vec2> _itemSpawnPoints;
    std::vector<cugl::Vec2> _enemySpawnPoints;
    cugl::Vec2 _playerSpawn;
    
public:
    const std::vector<cugl::Vec2>& getItemSpawnPoints() const { return _itemSpawnPoints; }
    const std::vector<cugl::Vec2>& getEnemySpawnPoints() const { return _enemySpawnPoints; }
    cugl::Vec2 getPlayerSpawn() const { return _playerSpawn; }
    
    void populateObtacles(const std::shared_ptr<NetworkController> network, std::shared_ptr<RectFactory> rectFact,  Uint32 rectFactId);
    std::shared_ptr<cugl::scene2::SceneNode> draw();
    std::shared_ptr<cugl::scene2::SceneNode> draw2();
    
}
