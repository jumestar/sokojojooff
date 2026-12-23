#pragma once

#include <SFML/Graphics.hpp>
#include "ext/json.hpp"
#include <string>
#include <vector>

using json = nlohmann::json;

/*
Cases de la grille :
  '.' sol    '#' mur    'O' objectif    'B' caisse    '*' caisse sur un objectif
*/
class Carte {
public:
    // Charge un niveau depuis un fichier JSON (std::runtime_error s'il est invalide)
    explicit Carte(const std::string& filename);

    static const std::vector<std::string> levelFiles;  // fichiers de niveaux disponibles
    static const int tileSize{64};

    void draw(sf::RenderWindow& window);

    sf::Vector2i getDepart() const { return depart; }
    int getHauteur() const { return rows; }
    int getLargeur() const { return cols; }
    const std::string& getNom() const { return lvlName; }

    bool hasWon() const;  // vrai quand toutes les caisses sont sur un objectif

    std::vector<sf::Vector2i> getCaisses() const;
    std::vector<sf::Vector2i> getObjectifs() const;

    const std::vector<std::string>& getMap() const { return level; }  // Lecture uniquement
    std::vector<std::string>& getMap() { return level; }              // Lecture/Écriture

private:
    int rows = 0, cols = 0;
    std::string lvlName;
    sf::Vector2i depart;
    std::vector<std::string> level;           // le plateau de jeu
    std::vector<std::vector<bool>> interieur; // cases à dessiner (hors du décor vide)

    // textures
    sf::Texture wallTex, floorTex, boxTex, targetTex, boxOnTargetTex;

    void loadTextures();
    void loadLevelFromJson(const json& levelData);
    void calculerInterieur();
    std::vector<sf::Vector2i> chercher(char a, char b) const;
};
