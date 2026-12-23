#pragma once

#include "menu.hpp"

#include <SFML/Graphics.hpp>

// Joue un niveau (numéroté à partir de 1) jusqu'à la victoire, au retour au menu
// ou à la fermeture de la fenêtre.
void playLevel(sf::RenderWindow& window, Menu& menu, int selectedLevel);
