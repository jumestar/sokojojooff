#include "main.hpp"
#include "menu.hpp"
#include "game.hpp"

#include <SFML/Graphics.hpp>
#include <exception>
#include <filesystem>
#include <iostream>

/*
game.cpp   : boucle d'une partie (entrées du joueur, IA, chrono, affichage)
carte.cpp  : chargement, état et affichage de la carte
joueur.cpp : position et déplacements du joueur
menu.cpp   : menus, bandeau d'informations et écran de victoire
ai.cpp     : résolution automatique des niveaux
*/

// Les ressources sont lues dans "res/". Si le jeu est lancé depuis un autre
// dossier, on se place dans celui de l'exécutable.
static bool trouverRessources(const char* executable) {
    namespace fs = std::filesystem;
    std::error_code erreur;
    if (fs::exists("res/wall.png", erreur)) return true;

    const fs::path dossier = fs::absolute(executable, erreur).parent_path();
    fs::current_path(dossier, erreur);
    return fs::exists("res/wall.png", erreur);
}

int main(int, char* argv[]) {
    if (!trouverRessources(argv[0])) {
        std::cerr << "Dossier 'res' introuvable : il doit etre a cote de l'executable." << std::endl;
        return 1;
    }

    sf::RenderWindow window(sf::VideoMode(W_WIDTH, W_HEIGHT), "SOKOJOJO!");
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);  // un appui = un déplacement

    Menu menu(window);

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();
            menu.handleInput(event);
            if (menu.getRunning()) break;  // un niveau vient d'être choisi
        }

        if (window.isOpen() && menu.getRunning()) {
            try {
                playLevel(window, menu, menu.getSelectedOption() + 1);
            } catch (const std::exception& e) {
                std::cerr << "Impossible de jouer ce niveau : " << e.what() << std::endl;
            }
            menu.setRunning(false);
        }

        if (window.isOpen())
            menu.drawMenu();
    }
    return 0;
}
