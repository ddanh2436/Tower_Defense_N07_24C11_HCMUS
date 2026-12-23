#include "TextureManager.h"
#include <filesystem>
#include <iostream>
#include <set>

std::map<std::string, sf::Texture> TextureManager::s_Textures;

void reportMissing(const std::string& path) {
    static std::set<std::string> said;
    if (said.insert(path).second) {
        std::cerr << "Thieu hoac hong tep: " << path << std::endl;
    }
}

bool TextureManager::loadImage(sf::Image& im, const std::string& path) {
    if (std::filesystem::exists(path) && im.loadFromFile(path)) {
        return true;
    }
    reportMissing(path);
    const bool bg = path.find("/bg_") != std::string::npos; // nen map duoc ve gap doi, khong cat khung
    im.create(bg ? 960 : 48, bg ? 540 : 48, sf::Color(255, 0, 200));
    for (unsigned y = 0; y < im.getSize().y; ++y) {
        for (unsigned x = 0; x < im.getSize().x; ++x) {
            if ((x / 8 + y / 8) % 2) {
                im.setPixel(x, y, sf::Color(30, 0, 40));
            }
        }
    }
    return false;
}

sf::Texture& TextureManager::getTexture(const std::string& texturePath) {
    auto it = s_Textures.find(texturePath);
    if (it != s_Textures.end()) {
        return it->second;
    }
    sf::Texture& t = s_Textures[texturePath];
    sf::Image im;
    const bool ok = loadImage(im, texturePath);
    t.loadFromImage(im);
    t.setRepeated(!ok); // khung cat vuot ra ngoai anh thay the van co hinh
    return t;
}
