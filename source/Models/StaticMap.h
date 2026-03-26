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
#include "RectFactory.h"
#include "LevelLoader.h"

using namespace std;
using namespace cugl;

class StaticMap {
private:
    std::vector<cugl::Vec2> _itemSpawnPoints;
    std::vector<cugl::Vec2> _enemySpawnPoints;
    cugl::Vec2 _playerSpawn;
    Rect _worldBounds;
    
public:
    const std::vector<cugl::Vec2>& getItemSpawnPoints() const { return _itemSpawnPoints; }
    const std::vector<cugl::Vec2>& getEnemySpawnPoints() const { return _enemySpawnPoints; }
    cugl::Vec2 getPlayerSpawn() const { return _playerSpawn; }
    
    void generateMap(const std::shared_ptr<NetworkController> network, std::shared_ptr<RectFactory> rectFact,  Uint32 rectFactId, std::shared_ptr<LevelLoader> tileData, std::shared_ptr<scene2::SceneNode> world);
    
    Rect getWorldBounds() {return _worldBounds;}

};

#endif // !__TD_STATIC_MAP_H__
