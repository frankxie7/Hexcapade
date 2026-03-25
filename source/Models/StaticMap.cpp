//
//  StaticMap.cpp
//  tech_final
//
//  Created by Serena Duncan on 3/25/26.
//
#include "StaticMap.h"
#define PHYSICS_SCALE 100

std::shared_ptr<cugl::scene2::SceneNode> StaticMap::generateMap(std::shared_ptr<NetworkController> network, std::shared_ptr<RectFactory> rectFact, Uint32 rectFactId, std::shared_ptr<LevelLoader> tileData) {
    auto world = scene2::SceneNode::alloc();
    
    _worldBounds = Rect(0, 0, tileData->getTileW() * tileData->getFlatMap().at(0).size(), tileData->getTileH() * tileData->getFlatMap().size());
    
    // ORDER: floor (nodes), floor deco (nodes), walls 1 (obstacles), walls 2 (obstacles), deco (nodes)
    auto _origin = Vec2::ZERO;
    for (int col = 0; col < tileData->getFlatMap().at(0).size(); col++){
        for (int row=tileData->getFlatMap().size()-1; row>=0; row--) {
            auto q =tileData->getFlatMap().at(row).at(col);
            float px = (_origin.x + col * tileData->getTileW());
            float py = (_origin.y + (tileData->getFlatMap().size()-1 - row) * tileData->getTileH());
            // floor
            int fid = q.front();
            q.pop();
            if (fid !=0) {
                Rect cell(0, 0, tileData->getTileW(), tileData->getTileH());
                std::shared_ptr<cugl::graphics::Texture> texf = tileData->getTiles().at(fid);
                auto sprite = std::make_shared<cugl::scene2::PolygonNode>();
                sprite->initWithTexturePoly(texf, cell);
                sprite->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
                sprite->setPosition(Vec2(px, py));
                world -> addChild(sprite);
            }
            
            
            // floor deco
            int fdid = q.front();
            q.pop();
            if (fdid!=0) {
                Rect cellfd(0, 0, tileData->getTileW(), tileData->getTileH());
                std::shared_ptr<cugl::graphics::Texture> texfd = tileData->getTiles().at(fdid);
                auto spritefd = std::make_shared<cugl::scene2::PolygonNode>();
                spritefd->initWithTexturePoly(texfd, cellfd);
                spritefd->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
                spritefd->setPosition(Vec2(px, py));
                world -> addChild(spritefd);
            }
            
            
            // walls 1
            int wid = q.front();
            q.pop();
            if (wid != 0 && network->isHost()) {
                //std::shared_ptr<cugl::graphics::Texture> texw = tileData.getTiles().at(wid);
                auto params = rectFact->serializeParams(cugl::Vec2(px, py) / PHYSICS_SCALE, tileData->getTileW(), tileData->getTileH(), wid);
                auto pair = network->getPhysController()->addSharedObstacle(rectFactId, params);
                //world->addChild(pair.second);

            }
            
            // walls 2
            int w2id = q.front();
            q.pop();
            if (w2id != 0 && network->isHost()) {
                //std::shared_ptr<cugl::graphics::Texture> texw = tileData.getTiles().at(wid);
                auto params = rectFact->serializeParams(cugl::Vec2(px, py) / PHYSICS_SCALE, tileData->getTileW(), tileData->getTileH(), w2id);
                auto pair = network->getPhysController()->addSharedObstacle(rectFactId, params);
                //world->addChild(pair.second);
            }
            
            // deco
            int did = q.front();
            q.pop();
            if (did !=0) {
                Rect celld(0, 0, tileData->getTileW(), tileData->getTileH());
                std::shared_ptr<cugl::graphics::Texture> texd = tileData->getTiles().at(did);
                auto sprited = std::make_shared<cugl::scene2::PolygonNode>();
                sprited->initWithTexturePoly(texd, celld);
                sprited->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
                sprited->setPosition(Vec2(px, py));
                world -> addChild(sprited);
            }
            
        }
        
        // populate spawns
        for (SpawnPoint sp : tileData->getSpawnPoints()) {
            switch (sp._type) {
                case SpawnPoint::SpawnType::PLAYER:
                    _playerSpawn = Vec2(sp._spawnPoint.x, tileData->getTileH() * tileData->getFlatMap().size() - sp._spawnPoint.y);
                    break;
                case SpawnPoint::SpawnType::ENEMY:
                    _enemySpawnPoints.push_back(Vec2(sp._spawnPoint.x, tileData->getTileH() * tileData->getFlatMap().size() - sp._spawnPoint.y));
                    break;
                case SpawnPoint::SpawnType::ITEM:
                    _itemSpawnPoints.push_back(Vec2(sp._spawnPoint.x, tileData->getTileH() * tileData->getFlatMap().size() - sp._spawnPoint.y));
                    break;
            }
        }

    }
    
    return world;
    
}
//std::shared_ptr<cugl::scene2::SceneNode> StaticMap::draw2(){
//    auto world = scene2::SceneNode::alloc();
//    //    Rect backdrop(_worldBounds.origin.x, _worldBounds.origin.y,
//    //                  _worldBounds.size.width, _worldBounds.size.height);
//    //    batch->setColor(_config.backdropColor);
//    //    batch->fill(backdrop);
//
//    if (_tiledRoomPrefab && _tiledRoomPrefab->getTileset().texture) {
//        // this is the new tiled-backed draw path. repeated room tiles come from
//        // the real tileset art, while hallways still use a borrowed floor tile.
//        for (int yy = 0; yy < _gridHeight; ++yy) {
//            for (int xx = 0; xx < _gridWidth; ++xx) {
//                TileType tile = _tileGrid.at(xx).at(yy);
//                if (tile == TileType::EMPTY) {
//                    continue;
//                }
//                
//                float px = (_origin.x + xx * _tileSize);
//                float py = (_origin.y + yy * _tileSize);
//                Rect cell(0, 0, _tileSize, _tileSize);
//                size_t index = (size_t)toIndex(xx, yy);
//                std::shared_ptr<Texture> tex = _tiledRoomPrefab->getTextureForGid(_hallFloorGid); //default for now
//                tex = _tiledRoomPrefab -> getTextureForGid(_floorRenderGids[index]);
//                if(!tex){
//                    continue;
//                }
//                auto sprite = std::make_shared<cugl::scene2::PolygonNode>();
//                sprite->initWithTexturePoly(tex, cell);
//                sprite->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
//                sprite->setPosition(Vec2(px, py));
//                world -> addChild(sprite);
//                }
//            }
//        }
//       
//    return world;
//    }
//    
//    
//
//
//std::shared_ptr<cugl::scene2::SceneNode> StaticMap::draw() {
//    auto world = scene2::SceneNode::alloc();
//    //    Rect backdrop(_worldBounds.origin.x, _worldBounds.origin.y,
//    //                  _worldBounds.size.width, _worldBounds.size.height);
//    //    batch->setColor(_config.backdropColor);
//    //    batch->fill(backdrop);
//
//    if (_tiledRoomPrefab && _tiledRoomPrefab->getTileset().texture) {
//        // this is the new tiled-backed draw path. repeated room tiles come from
//        // the real tileset art, while hallways still use a borrowed floor tile.
//        std::vector<std::shared_ptr<cugl::scene2::PolygonNode>> floors;
//        std::vector<std::shared_ptr<cugl::scene2::PolygonNode>> decor;
//        for (int yy = 0; yy < _gridHeight; ++yy) {
//            for (int xx = 0; xx < _gridWidth; ++xx) {
//                TileType tile = _tileGrid.at(xx).at(yy);
//                if (tile == TileType::EMPTY) {
//                    continue;
//                }
//                
//                float px = (_origin.x + xx * _tileSize);
//                float py = (_origin.y + yy * _tileSize);
//                Rect cell(0, 0, _tileSize, _tileSize);
//                size_t index = (size_t)toIndex(xx, yy);
//                std::shared_ptr<Texture> tex = _tiledRoomPrefab->getTextureForGid(_hallFloorGid); //default for now
//                if (tile == TileType::HALL_FLOOR) {
//                    tex = _tiledRoomPrefab->getTextureForGid(_hallFloorGid);
//                    auto sprite = std::make_shared<cugl::scene2::PolygonNode>();
//                    sprite->initWithTexturePoly(tex, cell);
//                    sprite->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
//                    sprite->setPosition(Vec2(px, py));
//                    floors.push_back(sprite);
//                    continue;
//                }
//                else if (tile==TileType::ROOM_FLOOR) {
//                    tex = _tiledRoomPrefab->getTextureForGid(_floorRenderGids[index]);
//                    auto sprite = std::make_shared<cugl::scene2::PolygonNode>();
//                    sprite->initWithTexturePoly(tex, cell);
//                    sprite->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
//                    sprite->setPosition(Vec2(px, py));
//                    floors.push_back(sprite);
//                }else{
//                    tex = _tiledRoomPrefab -> getTextureForGid(_decoRenderGids[index]);
//                    if(!tex){
//                        tex = _tiledRoomPrefab -> getTextureForGid(_visFixRenderGids[index]);
//                        if(!tex){
//                            //tex = _tiledRoomPrefab -> getTextureForGid(_floorRenderGids[index]);
//                            if (!tex){
//                                tex = _tiledRoomPrefab -> getTextureForGid(_wallRenderGids[index]);
//                                if(!tex){
//                                    continue;
//                                }
//                            }
//                        }
//                    }
//                    auto sprite = std::make_shared<cugl::scene2::PolygonNode>();
//                    sprite->initWithTexturePoly(tex, cell);
//                    sprite->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
//                    sprite->setPosition(Vec2(px, py));
//                    decor.push_back(sprite);
//                }
//                
//                
//            }
//        }
//        for (const auto& node : decor) {
//            if (node) { world->addChild(node); }
//        }
//        for (const auto& node : floors) {
//            if (node) { world->addChild(node); }
//        }
//        
//    }
//    
//    return world;
//}
