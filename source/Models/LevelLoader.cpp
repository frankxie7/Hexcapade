//
//  LevelLoader.cpp
//  tech_final
//
//  Created by Serena Duncan on 3/24/26.
//
#include "LevelLoader.h"

LevelLoader::LevelLoader() :
    _tileWidth(0),
    _tileHeight(0) {
}

LevelLoader::~LevelLoader() {
}

/**
 * Loads individual tiles in tileset and assigns them to proper ID.
 * @param image img to load tileset from
 * @param firstID the first GID in the tileset,
 * @return true if loading tiles was successful
 */
bool LevelLoader::loadTilesFromImage(std::shared_ptr<graphics::Texture> img, int firstID) {
    // iterate over image tile by tile
    int currID = firstID;
    for (int x_start = 0; x_start < img->getWidth(); x_start+=_tileWidth) {
        for (int y_start = img->getHeight() - _tileHeight; y_start >= 0; y_start-=_tileHeight) {
            auto tiletex = img->getSubTexture(x_start, y_start, _tileWidth, _tileHeight);
            _tiles.insert(pair<int, std::shared_ptr<graphics::Texture>>(currID, tiletex));
            currID++;
        }
    }
    return true;
}

/**
 * Loads this game level from the source file
 * @return true if successfully loaded the asset from a file
 */
bool LevelLoader::preload(const std::string& file) {
    std::shared_ptr<JsonReader> reader = JsonReader::allocWithAsset(file);
    return preload(reader->readJson());
}

bool LevelLoader::preload (const std::shared_ptr< JsonValue > &json) {
    // load the textures into _tiles
    _tileWidth = json->getInt("tilewidth");
    _tileHeight = json->getInt("tileheight");
    
    return true;
}


