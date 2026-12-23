#include "joueur.hpp"
#include <stdexcept>

Joueur::Joueur(sf::Vector2i pos) : m_position(pos) {
    if (!m_texture.loadFromFile("res/jojo.png"))
        throw std::runtime_error("texture manquante : res/jojo.png");
    m_sprite.setTexture(m_texture, true);
}

void Joueur::draw(sf::RenderWindow& window) {
    m_sprite.setPosition(static_cast<float>(m_position.x * Carte::tileSize),
                         static_cast<float>(m_position.y * Carte::tileSize));
    window.draw(m_sprite);
}

bool Joueur::update(Carte& carte, sf::Keyboard::Key key) {
    sf::Vector2i dir(0, 0);
    if (key == sf::Keyboard::Right) dir.x = 1;
    else if (key == sf::Keyboard::Left) dir.x = -1;
    else if (key == sf::Keyboard::Up) dir.y = -1;
    else if (key == sf::Keyboard::Down) dir.y = 1;
    else return false;

    auto dansLaGrille = [&carte](sf::Vector2i p) {
        return p.x >= 0 && p.x < carte.getLargeur() && p.y >= 0 && p.y < carte.getHauteur();
    };

    const sf::Vector2i nextPos = m_position + dir;
    const sf::Vector2i afterPos = nextPos + dir;
    if (!dansLaGrille(nextPos)) return false;

    char& next = carte.getMap()[nextPos.y][nextPos.x];

    if (next == 'B' || next == '*') {
        // Une caisse : on la pousse si la case derrière est libre
        if (!dansLaGrille(afterPos)) return false;
        char& after = carte.getMap()[afterPos.y][afterPos.x];
        if (!estLibre(after)) return false;

        after = (after == 'O') ? '*' : 'B';  // la caisse arrive sur un objectif ou au sol
        next = (next == '*') ? 'O' : '.';    // l'objectif ou le sol réapparaît
    } else if (!estLibre(next)) {
        return false;
    }

    m_position = nextPos;
    return true;
}
