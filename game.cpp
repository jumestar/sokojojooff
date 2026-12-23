#include "game.hpp"
#include "ai.hpp"
#include "carte.hpp"
#include "joueur.hpp"
#include "main.hpp"

#include <algorithm>
#include <deque>
#include <string>

namespace {

const sf::Time DELAI_IA = sf::milliseconds(120);  // temps entre deux coups de l'IA

sf::Keyboard::Key versTouche(Direction dir) {
    switch (dir) {
        case Direction::Up:    return sf::Keyboard::Up;
        case Direction::Down:  return sf::Keyboard::Down;
        case Direction::Left:  return sf::Keyboard::Left;
        case Direction::Right: return sf::Keyboard::Right;
    }
    return sf::Keyboard::Unknown;
}

bool estFleche(sf::Keyboard::Key key) {
    return key == sf::Keyboard::Up || key == sf::Keyboard::Down ||
           key == sf::Keyboard::Left || key == sf::Keyboard::Right;
}

// Vue qui centre la carte sous le bandeau et la réduit si elle est trop grande
sf::View vueCarte(const Carte& carte) {
    const float largeur = static_cast<float>(carte.getLargeur() * Carte::tileSize);
    const float hauteur = static_cast<float>(carte.getHauteur() * Carte::tileSize);
    const float zoneL = static_cast<float>(W_WIDTH);
    const float zoneH = static_cast<float>(W_HEIGHT - HUD_HEIGHT);
    const float zoom = std::max({1.f, largeur / zoneL, hauteur / zoneH});

    sf::View vue(sf::Vector2f(largeur / 2, hauteur / 2), sf::Vector2f(zoneL * zoom, zoneH * zoom));
    const float haut = static_cast<float>(HUD_HEIGHT) / W_HEIGHT;
    vue.setViewport(sf::FloatRect(0.f, haut, 1.f, 1.f - haut));
    return vue;
}

void drawGame(sf::RenderWindow& window, Carte& carte, Joueur& joueur, Menu& menu,
              int coups, sf::Time temps, const std::string& message) {
    window.clear();
    window.setView(vueCarte(carte));
    carte.draw(window);
    joueur.draw(window);
    window.setView(window.getDefaultView());
    menu.drawHud(carte.getNom(), coups, temps, message);
    window.display();
}

enum class Fin { Victoire, Recommencer, Quitter };

Fin jouerPartie(sf::RenderWindow& window, Menu& menu, const std::string& fichier) {
    Carte carte(fichier);
    Joueur joueur(carte.getDepart());
    menu.resetInputs();

    int coups = 0;
    std::string message;
    std::deque<Direction> planIA;  // coups que l'IA doit encore jouer
    sf::Clock chrono;
    sf::Clock horlogeIA;

    auto jouer = [&](sf::Keyboard::Key key) {
        if (joueur.update(carte, key)) {
            ++coups;
            menu.addInputs(key);
        }
    };

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return Fin::Quitter;
            }
            if (event.type != sf::Event::KeyPressed) continue;

            const sf::Keyboard::Key key = event.key.code;
            if (key == sf::Keyboard::Escape) return Fin::Quitter;
            if (key == sf::Keyboard::R) return Fin::Recommencer;

            if (key == sf::Keyboard::I) {
                if (!planIA.empty()) {  // un second appui rend la main au joueur
                    planIA.clear();
                    message.clear();
                    continue;
                }
                drawGame(window, carte, joueur, menu, coups, chrono.getElapsedTime(), "IA : reflexion");
                AI ai(carte.getMap(), carte.getObjectifs(), carte.getCaisses(), joueur.getPosition());
                if (const auto solution = ai.resoudre()) {
                    planIA.assign(solution->begin(), solution->end());
                    message = "IA : en jeu";
                    horlogeIA.restart();
                } else {
                    message = ai.limiteAtteinte() ? "IA : trop complexe" : "IA : bloque ! (R)";
                }
            } else if (estFleche(key) && planIA.empty()) {
                message.clear();
                jouer(key);
                if (carte.hasWon()) break;
            }
        }

        if (!planIA.empty() && horlogeIA.getElapsedTime() >= DELAI_IA) {
            jouer(versTouche(planIA.front()));
            planIA.pop_front();
            horlogeIA.restart();
        }

        const sf::Time temps = chrono.getElapsedTime();
        drawGame(window, carte, joueur, menu, coups, temps, message);

        if (carte.hasWon()) {
            sf::sleep(sf::milliseconds(400));  // laisse voir la dernière caisse en place
            menu.showVictory(coups, temps);
            return Fin::Victoire;
        }
    }
    return Fin::Quitter;
}

}  // namespace

void playLevel(sf::RenderWindow& window, Menu& menu, int selectedLevel) {
    const std::string& fichier = Carte::levelFiles.at(selectedLevel - 1);
    while (jouerPartie(window, menu, fichier) == Fin::Recommencer) {
    }
}
