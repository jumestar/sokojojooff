#pragma once

#include <SFML/Graphics.hpp>
#include "carte.hpp"

class Joueur {
public:
    explicit Joueur(sf::Vector2i position);

    // Applique une touche directionnelle ; renvoie vrai si le joueur a bougé
    bool update(Carte& carte, sf::Keyboard::Key key);
    void draw(sf::RenderWindow& window);
    sf::Vector2i getPosition() const { return m_position; }

    // Le sprite pointe vers la texture : on interdit la copie
    Joueur(const Joueur&) = delete;
    Joueur& operator=(const Joueur&) = delete;

private:
    sf::Texture m_texture;
    sf::Sprite m_sprite;
    sf::Vector2i m_position;

    static bool estLibre(char c) { return c == '.' || c == 'O'; }
};
