#pragma once
#ifndef TEXTURE_MANAGER_H
#define TEXTURE_MANAGER_H

#include <SFML/Graphics.hpp>
#include <string>
#include <map>

// Bao tep thieu hoac hong ra stderr, moi tep mot lan.
void reportMissing(const std::string& path);

struct Harness;
class cgame;

class TextureManager {
public:
    static sf::Texture& getTexture(const std::string& texturePath);
    // false = khong doc duoc: im la anh ca ro hong de cho thieu van nhin thay tren man.
    static bool loadImage(sf::Image& im, const std::string& path);

private:
    friend struct Harness;
    friend class cgame; // cat ca anh tru da doi quang dat vao cung kho
    static std::map<std::string, sf::Texture> s_Textures;
};

#endif // TEXTURE_MANAGER_H