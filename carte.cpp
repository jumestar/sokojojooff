#include "carte.hpp"
#include <fstream>
#include <stdexcept>

const std::vector<std::string> Carte::levelFiles = {
    "res/plateau1.json",
    "res/plateau2.json",
    "res/plateau3.json",
    "res/plateau4.json",
    "res/plateau5.json",
    "res/plateau6.json",
    "res/plateau7.json",
    "res/plateau8.json"
};

Carte::Carte(const std::string& filename) {
    std::ifstream file(filename);
    if (!file)
        throw std::runtime_error("impossible d'ouvrir " + filename);

    json levelData;
    file >> levelData;
    loadLevelFromJson(levelData);
    calculerInterieur();
    loadTextures();
}

void Carte::loadLevelFromJson(const json& levelData) {
    rows = levelData.at("hauteur");
    cols = levelData.at("largeur");
    lvlName = levelData.at("nom");
    if (rows <= 0 || cols <= 0)
        throw std::runtime_error("dimensions du niveau invalides");

    // Lit une position [x, y] en vérifiant qu'elle est dans la grille
    auto lirePosition = [this](const json& p) {
        sf::Vector2i pos(p.at(0), p.at(1));
        if (pos.x < 0 || pos.x >= cols || pos.y < 0 || pos.y >= rows)
            throw std::runtime_error("position hors de la grille");
        return pos;
    };

    level = std::vector<std::string>(rows, std::string(cols, '.'));

    for (const auto& wall : levelData.at("murs")) {
        const sf::Vector2i p = lirePosition(wall);
        level[p.y][p.x] = '#';
    }
    for (const auto& target : levelData.at("objectifs")) {
        const sf::Vector2i p = lirePosition(target);
        if (level[p.y][p.x] != '.')
            throw std::runtime_error("objectif sur une case deja occupee");
        level[p.y][p.x] = 'O';
    }
    for (const auto& box : levelData.at("caisses")) {
        const sf::Vector2i p = lirePosition(box);
        char& c = level[p.y][p.x];
        if (c == '.') c = 'B';
        else if (c == 'O') c = '*';  // caisse déjà posée sur un objectif
        else throw std::runtime_error("caisse sur une case deja occupee");
    }

    depart = lirePosition(levelData.at("personnage"));
    const char c = level[depart.y][depart.x];
    if (c != '.' && c != 'O')
        throw std::runtime_error("le personnage demarre sur une case occupee");

    if (getCaisses().size() != getObjectifs().size())
        throw std::runtime_error("il faut autant de caisses que d'objectifs");
}

// Repère les cases accessibles depuis le départ (sans traverser les murs), pour
// ne pas dessiner de sol à l'extérieur des niveaux non rectangulaires.
void Carte::calculerInterieur() {
    interieur.assign(rows, std::vector<bool>(cols, false));
    std::vector<sf::Vector2i> aVisiter{depart};
    interieur[depart.y][depart.x] = true;

    while (!aVisiter.empty()) {
        const sf::Vector2i p = aVisiter.back();
        aVisiter.pop_back();
        for (const sf::Vector2i d : {sf::Vector2i(1, 0), sf::Vector2i(-1, 0), sf::Vector2i(0, 1), sf::Vector2i(0, -1)}) {
            const sf::Vector2i n = p + d;
            if (n.x < 0 || n.x >= cols || n.y < 0 || n.y >= rows) continue;
            if (interieur[n.y][n.x] || level[n.y][n.x] == '#') continue;
            interieur[n.y][n.x] = true;
            aVisiter.push_back(n);
        }
    }
}

void Carte::loadTextures() {
    const bool ok = wallTex.loadFromFile("res/wall.png") &&
                    floorTex.loadFromFile("res/empty.png") &&
                    boxTex.loadFromFile("res/box.png") &&
                    targetTex.loadFromFile("res/objective.png") &&
                    boxOnTargetTex.loadFromFile("res/active.png");
    if (!ok)
        throw std::runtime_error("texture manquante dans res/");
}

std::vector<sf::Vector2i> Carte::chercher(char a, char b) const {
    std::vector<sf::Vector2i> positions;
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < cols; ++x)
            if (level[y][x] == a || level[y][x] == b)
                positions.emplace_back(x, y);
    return positions;
}

std::vector<sf::Vector2i> Carte::getCaisses() const { return chercher('B', '*'); }
std::vector<sf::Vector2i> Carte::getObjectifs() const { return chercher('O', '*'); }

bool Carte::hasWon() const { return chercher('B', 'O').empty(); }

void Carte::draw(sf::RenderWindow& window) {
    sf::Sprite sprite;
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            const char c = level[y][x];
            if (c == '.' && !interieur[y][x]) continue;

            switch (c) {
                case '#': sprite.setTexture(wallTex); break;
                case 'B': sprite.setTexture(boxTex); break;
                case 'O': sprite.setTexture(targetTex); break;
                case '*': sprite.setTexture(boxOnTargetTex); break;
                default:  sprite.setTexture(floorTex); break;
            }
            sprite.setPosition(static_cast<float>(x * tileSize), static_cast<float>(y * tileSize));
            window.draw(sprite);
        }
    }
}
